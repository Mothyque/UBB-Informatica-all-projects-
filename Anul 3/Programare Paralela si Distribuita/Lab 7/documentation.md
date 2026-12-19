# Lab 7: Distributed Polynomial Multiplication using MPI

## 1. The Algorithms

The goal of this laboratory is to compute the product $C(x) = A(x) \cdot B(x)$ of two polynomials of degree $D$ (represented as coefficient vectors of size $N = D + 1$) across multiple distributed processes using **Message Passing Interface (MPI)**, and compare the results against the sequential CPU reference implementations from Lab 5.

### 1.1 Classic Multiplication — $O(N^2)$
Each coefficient $c_k$ of the resulting polynomial $C$ (of size $2N - 1$) is computed as the convolution of the input coefficient vectors $A$ and $B$:

$$c_k = \sum_{i + j = k} a_i \cdot b_j, \quad k \in \{0, 1, \dots, 2N - 2\}$$

* **Time Complexity:** $\Theta(N^2)$ scalar multiplications and additions.
* **Space Complexity:** $O(N)$ per process for local slices and partial accumulation buffers.

### 1.2 Karatsuba Algorithm — $O(N^{\log_2 3}) \approx O(N^{1.585})$
Karatsuba's divide-and-conquer algorithm splits each polynomial at midpoint $m = \lfloor N / 2 \rfloor$ into lower and upper halves:

$$A(x) = A_0(x) + A_1(x) \cdot x^m, \quad B(x) = B_0(x) + B_1(x) \cdot x^m$$

Instead of 4 recursive multiplications, it computes only **3 independent sub-products**:
1. $P_1 = A_0 \cdot B_0$
2. $P_2 = A_1 \cdot B_1$
3. $P_3 = (A_0 + A_1) \cdot (B_0 + B_1)$

The final product is reconstructed via polynomial additions and shifts:

$$C(x) = P_1(x) + \left(P_3(x) - P_1(x) - P_2(x)\right) \cdot x^m + P_2(x) \cdot x^{2m}$$

* **Sequential Cutoff Threshold:** When subproblem size reaches $N \le 64$, recursion switches to the cache-friendly $O(N^2)$ classic loop to avoid recursive allocation overhead.

---

## 2. Distribution and Communication Architecture

Unlike shared-memory multithreading (Lab 5), MPI processes operate in isolated address spaces with zero shared state. All data partitioning, broadcast, task dispatch, and result aggregation are performed via explicit message passing over `MPI_COMM_WORLD`.

### 2.1 Distributed Classic $O(N^2)$ — Collective Communication
Implemented using a **1D Data Partitioning** strategy across all $P$ ranks:

1. **Dimension & Operand Broadcast (`MPI_Bcast`):**
   * `Rank 0` generates polynomials $A$ and $B$ and broadcasts their dimensions (`n`, `m`) followed by the full coefficient array of polynomial $B$ to all worker ranks.
2. **Uneven Slice Distribution (`MPI_Scatterv`):**
   * Polynomial $A$ is partitioned into $P$ contiguous slices of size $\lfloor N / P \rfloor$ or $\lceil N / P \rceil$ (handling arbitrary $N$ not divisible by $P$). `MPI_Scatterv` distributes each slice `local_A` along with its starting displacement `displs[rank]`.
3. **Local Convolution:**
   * Each process computes the partial products between its slice `local_A` and the full `local_B`, accumulating into a zero-initialized local buffer `local_C` of size $2N - 1$ shifted by `displs[rank]`.
4. **Global Aggregation (`MPI_Reduce`):**
   * All processes call `MPI_Reduce(..., MPI_SUM, 0, MPI_COMM_WORLD)` to sum their partial vectors element-wise directly into `Rank 0`'s final result vector `global_C`.

### 2.2 Distributed Karatsuba — Master-Worker Multi-Level Tree Splitting
Because MPI launches a fixed number of processes $P$ at startup, deep dynamic task spawning is impractical due to network/IPC serialization costs. Instead, we flatten the top levels of the Karatsuba recursion tree into independent subproblems:

1. **Adaptive Tree Decomposition on `Rank 0`:**
   * **Depth 1 ($P \le 3$):** Splits the root multiplication into **3 independent sub-multiplications** ($P_1, P_2, P_3$).
   * **Depth 2 ($P > 3$):** Splits each of the 3 branches one level further, producing **$3 \times 3 = 9$ independent sub-multiplications** so all processes in 4-rank and 8-rank runs receive work.
2. **Point-to-Point Task Dispatch (`MPI_Send` / `MPI_Recv`):**
   * Subtasks are assigned round-robin (`task_id % world_size`). `Rank 0` sends remote polynomial pairs `(sub_a, sub_b)` using tagged messages (`MPI_Send`) to worker ranks `1 .. P-1`, then executes its own assigned tasks locally (`task_id % world_size == 0`) while workers compute concurrently.
3. **Local Sequential Kernel & Result Collection:**
   * Each worker runs the optimized `multiply_karatsuba_seq` kernel on its assigned pair(s) and sends the resulting coefficient vector back to `Rank 0`.
   * `Rank 0` gathers all partial products and performs the lightweight $O(N)$ Karatsuba additions/subtractions to assemble the final polynomial.

---

## 3. Performance Measurements

### 3.1 Experimental Setup
* **Hardware / OS:** Windows x86_64, MSYS2 UCRT64 GCC (`g++ -std=c++17 -O3`), Microsoft MPI (`mpiexec`).
* **Workload:** Dense random polynomials with coefficients in $[-10, 10]$ (fixed deterministic seeds `42` and `1337`), tested at two scales:
  * **Medium Workload:** $\text{Degree} = 20,000$ ($N = 20,001$ coefficients, output size $40,001$).
  * **Large Workload:** $\text{Degree} = 50,000$ ($N = 50,001$ coefficients, output size $100,001$).
* **Verification:** Every configuration was verified against the sequential CPU reference (`Valid = PASSED`). Reported times represent the mean across multiple runs (`10–15` iterations per configuration).

### 3.2 Benchmark Results — Degree = 20,000 ($N = 20,001$)

| Implementation | Processes ($P$) | Avg. Time (ms) | Speedup vs. CPU Seq | Notes |
| :--- | :---: | :---: | :---: | :--- |
| **CPU Seq Classic $O(N^2)$** | 1 (Seq) | **219.99 ms** | 1.00x | Lab 5 single-thread baseline |
| **MPI Classic $O(N^2)$** | 1 | 285.64 ms | 0.77x | Includes `MPI_Bcast` + `MPI_Reduce` buffer copy |
| **MPI Classic $O(N^2)$** | 2 | 149.84 ms | 1.47x | Linear work split across 2 ranks |
| **MPI Classic $O(N^2)$** | 4 | 111.79 ms | 1.97x | Diminishing returns due to `MPI_Reduce` size |
| **MPI Classic $O(N^2)$** | 8 | **99.45 ms** | **2.21x** | Communication & IPC overhead limits scaling |
| **CPU Seq Karatsuba** | 1 (Seq) | **50.52 ms** | 1.00x | **4.35x faster** than CPU Classic |
| **MPI Karatsuba** | 1 | 50.44 ms | 1.00x | Direct local fallback when $P = 1$ |
| **MPI Karatsuba** | 2 | 34.09 ms | 1.48x | 3 tasks split across 2 ranks (2 vs. 1 tasks) |
| **MPI Karatsuba** | 4 | 29.07 ms | 1.74x | 9 tasks split across 4 ranks (3, 2, 2, 2 tasks) |
| **MPI Karatsuba** | 8 | **21.48 ms** | **2.35x** | **10.24x faster** than CPU Classic baseline |

### 3.3 Benchmark Results — Degree = 50,000 ($N = 50,001$)

| Implementation | Processes ($P$) | Avg. Time (ms) | Speedup vs. CPU Seq | Notes |
| :--- | :---: | :---: | :---: | :--- |
| **CPU Seq Classic $O(N^2)$** | 1 (Seq) | **1386.65 ms** | 1.00x | Lab 5 single-thread baseline |
| **MPI Classic $O(N^2)$** | 1 | 1653.53 ms | 0.84x | Buffer allocation & collective copy overhead |
| **MPI Classic $O(N^2)$** | 2 | 1006.57 ms | 1.38x | $O(N^2)$ compute dominates transfer cost |
| **MPI Classic $O(N^2)$** | 4 | **619.29 ms** | **2.24x** | Strong reduction in convolution time |
| **MPI Classic $O(N^2)$** | 8 | 624.10 ms | 2.22x | Saturates physical cores + `MPI_Reduce` bandwidth |
| **CPU Seq Karatsuba** | 1 (Seq) | **184.06 ms** | 1.00x | **7.53x faster** than CPU Classic |
| **MPI Karatsuba** | 1 | 177.22 ms | 1.04x | Direct local fallback when $P = 1$ |
| **MPI Karatsuba** | 2 | 130.48 ms | 1.41x | Load imbalance: 3 tasks on 2 ranks |
| **MPI Karatsuba** | 4 | 120.32 ms | 1.53x | 9 tasks distributed across 4 ranks |
| **MPI Karatsuba** | 8 | **77.75 ms** | **2.37x** | **17.83x faster** than CPU Classic baseline |

### 3.4 Analysis & Conclusions

1. **Algorithmic Complexity vs. Parallelism:**
   * Even on a single core, switching from $O(N^2)$ Classic to $O(N^{1.585})$ Karatsuba yields a **4.35x** speedup at $D = 20,000$ and **7.53x** at $D = 50,000$. Combining Karatsuba with 8 MPI processes brings total speedup over the sequential classic baseline to **10.24x** ($D = 20,000$) and **17.83x** ($D = 50,000$).
2. **Communication Overhead in Distributed Memory:**
   * At $P = 1$, `MPI Classic` is ~19–30% slower than `CPU Seq Classic` (`285.64 ms` vs. `219.99 ms` at $D=20\text{k}$) because `MPI_Bcast` and `MPI_Reduce` copy full coefficient buffers of size $2N - 1$ (`int64_t`) across the MPI runtime layer even with a single rank.
   * For `MPI Classic` at $D = 50,000$, scaling plateaus between $P = 4$ (`619.29 ms`) and $P = 8$ (`624.10 ms`) because every rank must transmit and sum a full $100,001$-element `int64_t` vector (`~800 KB` per rank) during `MPI_Reduce`, and 8 processes contend for physical CPU cores and memory bandwidth.
3. **Granularity & Load Balance in Distributed Karatsuba:**
   * Because Karatsuba branches in powers of $3$ ($3$ subtasks at depth 1, $9$ subtasks at depth 2), load balance is governed by how evenly $3^d$ divides by $P$:
     * At $P = 2$, $3$ tasks distribute as $2 + 1$ (one rank does twice the work, capping theoretical speedup at $1.5\text{x}$ — closely matching our measured **1.48x** and **1.41x**).
     * At $P = 8$, $9$ tasks distribute as $2 + 1 + 1 + 1 + 1 + 1 + 1 + 1$, allowing 8 workers to run simultaneously and pushing speedup up to **2.35x–2.37x** over sequential Karatsuba.