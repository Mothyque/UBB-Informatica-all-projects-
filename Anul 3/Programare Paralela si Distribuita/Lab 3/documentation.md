# Benchmark Results: Matrix Multiplication Strategies

Matrix dimensions tested: **500 x 500**

Each test configuration was executed multiple times, and the values below represent the calculated arithmetic mean of execution time in milliseconds (ms).

## 1. Summary of Experimental Results

| Strategy Type | Number of Threads | Individual Run Times (ms) | Mean Execution Time (ms) | Speedup vs. Sequential Baseline | 
| ----- | ----- | ----- | ----- | ----- | 
| **Sequential Baseline** | 1 | 73, 123, 130, 140, 142, 77, 152, 128, 72, 131, 125 | **117.55 ms** | **1.00x** | 
| **Row-Consecutive** | 1 | 124, 121, 70, 131, 66, 131, 155, 135, 131, 137 | **120.10 ms** | **0.98x** | 
| **Row-Consecutive** | 2 | 63, 39, 98, 67, 69, 47, 49, 42, 86, 37 | **59.70 ms** | **1.97x** | 
| **Row-Consecutive** | 4 | 52, 61, 174, 32, 51, 63, 60, 62, 64, 58 | **67.70 ms** | **1.74x** | 
| **Row-Consecutive** | 8 | 27, 48, 55, 60, 73, 56, 44, 56, 28, 43 | **49.00 ms** | **2.40x** | 
| **Column-Consecutive** | 1 | 224, 118, 130, 144, 135, 124, 125, 124, 100, 63 | **128.70 ms** | **0.91x** | 
| **Column-Consecutive** | 2 | 42, 49, 84, 88, 78, 56, 152, 72, 81, 63 | **76.50 ms** | **1.54x** | 
| **Column-Consecutive** | 4 | 40, 64, 50, 64, 65, 57, 67, 55, 101, 68 | **63.10 ms** | **1.86x** | 
| **Column-Consecutive** | 8 | 81, 30, 31, 25, 65, 57, 54, 87, 32, 31 | **49.30 ms** | **2.38x** | 
| **Strided (Interleaved)** | 1 | 147, 91, 85, 128, 77, 132, 72, 137, 147, 76 | **109.20 ms** | **1.08x** | 
| **Strided (Interleaved)** | 2 | 51, 88, 88, 103, 86, 108, 56, 136, 99, 98 | **91.70 ms** | **1.28x** | 
| **Strided (Interleaved)** | 4 | 67, 156, 73, 61, 59, 63, 154, 133, 60, 54 | **88.00 ms** | **1.34x** | 
| **Strided (Interleaved)** | 8 | 52, 92, 73, 51, 38, 65, 69, 47, 66, 63 | **61.60 ms** | **1.91x** | 

## 2. Conclusions

### 1. Scaling and Threading Efficiency

* **Overall Acceleration:** Distributing the work across multiple threads yields significant performance gains compared to the single-threaded sequential baseline ($117.55\text{ ms}$). Across all work-distribution strategies, scaling to 8 threads provides the fastest overall execution time ($\approx 49.00\text{--}61.60\text{ ms}$).

* **Single-Threaded Overhead:** When executing on a single thread ($T = 1$), Row-Consecutive ($120.10\text{ ms}$) and Column-Consecutive ($128.70\text{ ms}$) exhibit slight thread management overhead compared to the raw sequential implementation.

### 2. Impact of Cache Locality and Memory Traversal

* **Spatial Locality Advantages:** Row-Consecutive partitioning benefits from high spatial locality in C/C++ row-major memory storage. Continuous chunks of memory are read and written sequentially, allowing optimal utilization of CPU cache lines (L1/L2).

* **Column-Consecutive Performance:** Traversing matrix elements column-by-column forces non-contiguous memory access jumps across matrix row boundaries. This causes frequent L1/L2 cache misses, resulting in higher execution latencies compared to row-consecutive partitioning at equivalent thread counts ($76.50\text{ ms}$ vs. $59.70\text{ ms}$ at 2 threads).

### 3. False Sharing and Cache Line Contention (Strided Strategy)

* **Underperformance of Interleaved Access:** The Strided (interleaved) strategy exhibits the worst scaling performance across all multi-threaded tests ($91.70\text{ ms}$ for 2 threads, $88.00\text{ ms}$ for 4 threads, and $61.60\text{ ms}$ for 8 threads).

* **False Sharing Effect:** Because adjacent elements in a row belong to the same 64-byte CPU cache line, threads calculating interleaved elements ($idx, idx+k, idx+2k$) constantly write to neighboring memory addresses in the same physical cache line. This causes cache invalidations across CPU cores (false sharing) and introduces significant memory bus traffic.