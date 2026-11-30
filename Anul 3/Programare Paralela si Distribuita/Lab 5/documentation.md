## 1. Algorithm Descriptions

We represent a polynomial of degree $n - 1$ as a vector of coefficients $A = [a_0, a_1, \dots, a_{n-1}]$. Multiplying two polynomials of size $n$ yields a resulting polynomial $C$ of size $2n - 1$.

### A. Classic Algorithm — $O(n^2)$
* **Sequential Variant:** Iterates through all pairs of coefficients $(a_i, b_j)$ and accumulates their product at the index corresponding to the resulting degree:
  $$C[i + j] \mathrel{+}= A[i] \cdot B[j]$$
* **Parallel Variant (Output-driven):** Instead of partitioning the input polynomials, we partition the **output vector $C$** into equal, disjoint slices across the $T$ threads. Each thread exclusively computes its own slice of coefficients $C[k]$ by summing all valid pairs $A[i] \cdot B[k - i]$.

### B. Karatsuba Algorithm — $O(n^{\log_2 3}) \approx O(n^{1.585})$
* **Sequential Variant:** Uses a *Divide and Conquer* strategy. The polynomials are zero-padded to the nearest power of two and split into two halves of size $m = n/2$: $A = A_0 + A_1 x^m$ and $B = B_0 + B_1 x^m$. Instead of 4 recursive multiplications, only **3 products** are computed:
  1. $P_1 = A_0 \cdot B_0$
  2. $P_2 = A_1 \cdot B_1$
  3. $P_3 = (A_0 + A_1) \cdot (B_0 + B_1)$
  
  The final result is assembled linearly: $C = P_1 + (P_3 - P_1 - P_2)x^m + P_2 x^{2m}$. Below a threshold of $n \le 64$ coefficients, the algorithm falls back to standard $O(n^2)$ multiplication to avoid recursion overhead.
* **Parallel Variant:** Since the 3 sub-problems ($P_1, P_2, P_3$) are completely independent, they are executed concurrently on separate threads during the top levels of recursion until the configured maximum thread budget is reached.

---

## 2. Synchronization in the Parallel Variants

* **Classic Parallel Algorithm:** No synchronization is required during computation (zero `mutex` locks or atomic operations), because each thread writes exclusively to its own disjoint slice of the output vector $C$, while input vectors $A$ and $B$ are strictly read-only. The only synchronization is `thread::join()` in the main thread to wait for all worker threads to finish.
* **Karatsuba Parallel Algorithm:**
  * **Thread Budget Control:** An atomic counter (`std::atomic<int> available_threads`) updated via lock-free operations (`compare_exchange_weak`) limits the total number of spawned threads, preventing CPU oversubscription at deeper recursion levels. Once the thread budget is exhausted, execution continues sequentially.
  * **Memory Isolation and Joining:** Each recursive call operates on its own local vectors ($P_1, P_2, P_3$), completely eliminating race conditions. Synchronization occurs solely through `join()` calls on child threads before combining the intermediate results ($P_3 - P_1 - P_2$).

---

## 3. Performance Measurements

Each configuration was executed approximately 10 times on polynomials of size $N \in \{2000, 10000, 20000\}$ with $T \in \{2, 4, 8\}$ threads. The table below reports the **average execution time (in milliseconds)** and the **speedup** relative to the Classic Sequential baseline.

| Variant | Threads | $N = 2,000$ (ms) | Speedup ($N=2k$) | $N = 10,000$ (ms) | Speedup ($N=10k$) | $N = 20,000$ (ms) | Speedup ($N=20k$) |
| :--- | :---: | :---: | :---: | :---: | :---: | :---: | :---: |
| **Classic Sequential** | 1 | 40.93 | 1.00x | 1004.84 | 1.00x | 4045.02 | 1.00x |
| **Classic Parallel** | 2 | 20.09 | 2.04x | 447.49 | 2.25x | 1905.78 | 2.12x |
| **Classic Parallel** | 4 | 23.68 | 1.73x | 356.54 | 2.82x | 1444.75 | 2.80x |
| **Classic Parallel** | 8 | 19.93 | 2.05x | 262.38 | 3.83x | 1031.31 | 3.92x |
| **Karatsuba Sequential** | 1 | 17.89 | 2.29x | 379.69 | 2.65x | 1150.26 | 3.52x |
| **Karatsuba Parallel** | 2 | 16.17 | 2.53x | 262.17 | 3.83x | 813.28 | 4.97x |
| **Karatsuba Parallel** | 4 | 9.12 | 4.49x | 167.97 | 5.98x | 471.08 | 8.59x |
| **Karatsuba Parallel** | 8 | 9.82 | 4.17x | 160.06 | 6.28x | 470.45 | 8.60x |

---

## 4. Conclusions

1. **Asymptotic Complexity Dominates at Scale:** Even on a single thread, **Karatsuba Sequential** ($O(n^{1.585})$) is **3.52x faster** than Classic Sequential ($O(n^2)$) at $N = 20,000$ (1150.26 ms vs. 4045.02 ms), matching the performance of Classic Parallel running on 8 threads (1031.31 ms).
2. **Thread Overhead on Small Workloads:** For $N = 2,000$, increasing the thread count beyond 2 in Classic Parallel or beyond 4 in Karatsuba Parallel yields negligible gains (or slight slowdowns, e.g., 23.68 ms at 4 threads vs. 20.09 ms at 2 threads) because thread creation and OS scheduling overhead outweigh the small computational workload.
3. **Scaling and Diminishing Returns (4 vs. 8 Threads):**
   * In **Classic Parallel**, scaling from 2 to 8 threads steadily improves execution time for large inputs ($1905.78\text{ ms} \rightarrow 1444.75\text{ ms} \rightarrow 1031.31\text{ ms}$ at $N = 20,000$) due to balanced, lock-free output partitioning.
   * In **Karatsuba Parallel**, performance peaks at **4 threads** (471.08 ms at $N = 20,000$, an **8.59x overall speedup** over Classic Sequential) and plateaus at **8 threads** (470.45 ms). Because Karatsuba splits each level into 3 branches and performs frequent dynamic vector allocations (`std::vector`), memory bandwidth saturation and allocation overhead limit further scaling beyond 4 threads.