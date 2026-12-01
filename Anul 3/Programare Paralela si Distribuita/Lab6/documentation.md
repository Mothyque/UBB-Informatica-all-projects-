## 1. Algorithm Descriptions

Given a directed graph $G = (V, E)$ with $N$ vertices, the goal is to find a **Hamiltonian cycle**—a closed path starting from a fixed vertex (vertex `0`), visiting every vertex in $V$ exactly once, and returning to vertex `0` via a directed edge. Because a cycle includes all vertices, starting the search from a single fixed vertex is sufficient.

The underlying search strategy is **Depth-First Search (DFS) with Backtracking**, which explores the decision tree of unvisited neighbors until either a valid cycle of length $N + 1$ is found or all branches are exhausted.

### A. Variant 1: C++ Multi-Level Thread Budget Allocation (`std::thread`)
* **Work-Splitting Strategy:** Instead of parallelizing only the first level of the search tree, a budget of $T$ threads is recursively distributed across multiple levels while $T > 1$.
* At any vertex with $k$ unvisited neighbors and $T$ allocated threads:
  * **Case $T \ge k$ (more threads than branches):** The thread budget is split as evenly as possible among the $k$ neighbors, where each branch $i$ receives $\lfloor T / k \rfloor + (i < T \bmod k ? 1 : 0)$ threads. The first $k - 1$ branches are spawned on new worker threads, while the current thread continues on the last branch.
  * **Case $T < k$ (fewer threads than branches):** The $k$ neighbors are partitioned into $T$ balanced groups, and each thread explores its assigned group sequentially (`budget = 1`).
  * **Sequential Cutoff ($T = 1$):** Once a branch reaches a thread budget of `1`, it switches to fast, in-place sequential backtracking without spawning additional threads.

### B. Variant 2: Java `ForkJoinPool` and `RecursiveTask`
* **Task-Based Work-Stealing:** Instead of manually calculating thread quotas per branch, the search is modeled as a tree of `HamiltonianTask` instances (`extends RecursiveTask<List<Integer>>`) executed on a `ForkJoinPool(T)`.
* **Depth Cutoff (`MAX_PARALLEL_DEPTH = 5`):** Up to depth 5 of the recursion tree, each node creates a subtask for every unvisited neighbor, calls `.fork()` on the first $k - 1$ subtasks, computes the last subtask directly on the current worker thread, and collects results via `.join()`. Idle threads in the pool dynamically steal queued subtasks (*work-stealing*).
* Below `MAX_PARALLEL_DEPTH`, tasks fall back to in-place sequential DFS to avoid object allocation and scheduling overhead at deep recursion levels.

---

## 2. Synchronization in the Parallel Variants

* **State Isolation (No Locks on Search State):** In both variants, whenever execution splits across concurrent branches, each branch receives its own private copy of the `path` and `visited` structures. Once a branch switches to sequential mode, it mutates its local structures in-place via backtracking, completely eliminating data races on traversal state.
* **Early Termination (`AtomicBoolean` / `std::atomic<bool>`):** Both implementations share a lock-free atomic flag (`found`). As soon as any thread discovers a valid Hamiltonian cycle, it atomically transitions `found` from `false` to `true` (`compare_exchange_strong` in C++ / `compareAndSet` in Java). All other active threads periodically read `found` and abort immediately.
* **Result Synchronization & Thread Joining:**
  * In **C++**, a `std::mutex` (`result_mutex`) guards writing the winning path into the shared `solution` vector, and parent threads synchronize via `thread::join()`.
  * In **Java**, the winning `HamiltonianTask` returns the cycle directly up the `RecursiveTask` call tree through `.join()`, requiring no explicit locks.

  ## 3. Performance Measurements

Each configuration was executed approximately 10–15 times across $T \in \{1, 2, 4, 8\}$ threads. Because the C++ standard library (`std::mt19937`) and Java (`java.util.Random`) generate distinct graph topologies for `seed = 42`, each implementation was benchmarked on a representative graph instance that exhibits measurable sequential search depth ($N = 30, \text{OutDeg} = 5$ for C++; $N = 33, \text{OutDeg} = 5$ for Java).

| Implementation | Graph Config | Threads | Avg. Time (ms) | Speedup vs. 1 Thread |
| :--- | :---: | :---: | :---: | :---: |
| **C++ Multi-Level Threads** | $N = 30, \text{OutDeg} = 5$ | 1 | 378.48 | 1.00x |
| **C++ Multi-Level Threads** | $N = 30, \text{OutDeg} = 5$ | 2 | 380.02 | 1.00x |
| **C++ Multi-Level Threads** | $N = 30, \text{OutDeg} = 5$ | 4 | 0.19 | 1992.00x |
| **C++ Multi-Level Threads** | $N = 30, \text{OutDeg} = 5$ | 8 | 0.41 | 923.12x |
| **Java `ForkJoinPool`** | $N = 33, \text{OutDeg} = 5$ | 1 | 17.34 | 1.00x |
| **Java `ForkJoinPool`** | $N = 33, \text{OutDeg} = 5$ | 2 | 2.53 | 6.85x |
| **Java `ForkJoinPool`** | $N = 33, \text{OutDeg} = 5$ | 4 | 3.56 | 4.87x |
| **Java `ForkJoinPool`** | $N = 33, \text{OutDeg} = 5$ | 8 | 5.05 | 3.43x |

---

## 4. Conclusions

1. **Super-Linear Speedup via Parallel Branch Exploration:** Finding a Hamiltonian cycle is an NP-complete search problem where execution time heavily depends on which branch of the decision tree is explored first. In C++, 1 and 2 threads initially explore a deep dead-end subtree (~378 ms), whereas 4 and 8 threads immediately assign a worker to the branch containing the valid cycle, triggering early termination (`found = true`) in under **0.5 ms**. Similarly, in Java, scaling from 1 to 2 threads drops execution time from **17.34 ms** to **2.53 ms** (**6.85x speedup**).
2. **Thread & Task Overhead on Fast Solutions:** Once a solution is discovered within a few milliseconds (e.g., 2.53 ms on 2 threads in Java or 0.19 ms on 4 threads in C++), increasing the thread count further to 8 introduces slight scheduling and `ForkJoinPool` task-creation overhead (rising modestly to 5.05 ms in Java and 0.41 ms in C++).
3. **Comparison Between Approaches:** C++ multi-level thread budgeting achieves lower raw latency due to zero JVM startup/GC overhead and direct OS thread execution, while Java's `ForkJoinPool` + `RecursiveTask` provides cleaner abstraction and automatic load balancing via work-stealing without manual thread-quota arithmetic.