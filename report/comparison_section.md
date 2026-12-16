# 6. Performance Evaluation & Comparison

**Benchmark run and analysis:** Marwan Elsaba

## 6.1 Test Setup

To compare the three approaches fairly, all of them were run **on the same laptop, with the same compiler and the same flags**, using the script `benchmarks/run_benchmarks.ps1`.

| Item | Value |
| :--- | :--- |
| CPU | AMD Ryzen 7 3700U (4 physical cores, 8 logical threads, 4 MB L3 cache) |
| RAM | 13.9 GB |
| OS | Windows 11 Home |
| Compiler | g++ 16.2.0 (MSYS2 UCRT64), flags `-O2 -std=c++17` for all three versions |
| MPI | Microsoft MPI (MS-MPI) 10.1 |
| OpenMP threads tested | 1, 2, 4, 8 |
| MPI processes tested | 1, 2, 4, 8 |
| Test images | 10 grayscale images, from 227 x 222 (0.05 MP) to 4256 x 2848 (12.12 MP) |

**What is timed (file reading and writing is never timed):**
- **Sequential:** the 5 steps of the algorithm.
- **OpenMP:** the 5 steps of the algorithm, with steps 1 and 5 running in parallel.
- **MPI:** from `MPI_Scatterv` to `MPI_Gatherv`, i.e. the 5 steps **plus** the time needed to send the pixels to the processes and collect them back. This communication is part of the real cost of MPI, so it is included.

**How the times were measured:** a laptop's speed changes with temperature and background activity, so a single run is not reliable. The benchmark was repeated in **3 rounds** (Sequential -> OpenMP -> MPI, then again), each configuration was run several times per round, and every value below is the **median of all runs** (9 runs for Sequential and OpenMP, 6 for MPI). OneDrive syncing was turned off and the charger was plugged in during the runs.

Raw data: `benchmarks/results/comparison_results.csv`, `sequential_results.csv`, `mpi_results.csv`, `machine_info.txt`.

## 6.2 Correctness

Before looking at the times, we checked that all approaches give the same result:
- All three versions pass the 4x4 example from the project description.
- For **all 10 images**, the OpenMP and MPI output images are **identical pixel by pixel** to the sequential output (checked automatically by the sequential program: 10/10 MATCH for OpenMP and 10/10 MATCH for MPI).

## 6.3 Execution Times (ms)

The fastest value in each row is in **bold**. T = threads, P = processes.

| Image | Pixels (M) | Sequential | OMP 1T | OMP 2T | OMP 4T | OMP 8T | MPI 1P | MPI 2P | MPI 4P | MPI 8P |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| einstein | 0.05 | **0.084** | 0.165 | 0.158 | 0.208 | 0.276 | 0.185 | 0.207 | 0.732 | 4.459 |
| moon | 0.07 | **0.107** | 0.119 | 0.190 | 0.167 | 0.262 | 0.173 | 0.207 | 0.912 | 3.463 |
| truck | 0.26 | 0.678 | **0.306** | 0.330 | 0.468 | 0.412 | 0.570 | 0.734 | 1.246 | 5.093 |
| boat | 0.26 | 0.537 | 0.759 | 0.544 | 0.669 | **0.323** | 0.664 | 0.552 | 1.590 | 5.171 |
| airplane | 1.05 | 3.179 | 1.168 | 1.863 | 1.483 | **0.758** | 2.668 | 2.501 | 2.278 | 8.336 |
| flower | 3.43 | 7.326 | 10.212 | 6.833 | 3.159 | **2.648** | 12.291 | 8.381 | 7.477 | 9.353 |
| cathedral | 6.02 | 18.607 | 16.073 | 10.092 | 7.257 | **4.440** | 22.343 | 12.462 | 12.705 | 13.086 |
| artificial | 6.29 | 24.609 | 16.894 | 11.465 | 6.217 | **3.780** | 27.384 | 16.587 | 14.156 | 16.305 |
| nightshot | 7.38 | 20.961 | 18.932 | 14.143 | 8.949 | **4.700** | 29.786 | 18.391 | 13.941 | 16.963 |
| spider | 12.12 | 40.041 | 34.394 | 19.952 | 13.260 | **9.350** | 56.775 | 32.338 | 28.404 | 21.298 |

## 6.4 Speedup Compared to Sequential

Speedup = T_sequential / T_parallel. Values above 1 (in **bold**) mean faster than the sequential version.

| Image | Pixels (M) | OMP 2T | OMP 4T | OMP 8T | MPI 2P | MPI 4P | MPI 8P |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| einstein | 0.05 | 0.53 | 0.40 | 0.30 | 0.41 | 0.11 | 0.02 |
| moon | 0.07 | 0.56 | 0.64 | 0.41 | 0.52 | 0.12 | 0.03 |
| truck | 0.26 | **2.05** | **1.45** | **1.65** | 0.92 | 0.54 | 0.13 |
| boat | 0.26 | 0.99 | 0.80 | **1.66** | 0.97 | 0.34 | 0.10 |
| airplane | 1.05 | **1.71** | **2.14** | **4.19** | **1.27** | **1.40** | 0.38 |
| flower | 3.43 | **1.07** | **2.32** | **2.77** | 0.87 | 0.98 | 0.78 |
| cathedral | 6.02 | **1.84** | **2.56** | **4.19** | **1.49** | **1.46** | **1.42** |
| artificial | 6.29 | **2.15** | **3.96** | **6.51** | **1.48** | **1.74** | **1.51** |
| nightshot | 7.38 | **1.48** | **2.34** | **4.46** | **1.14** | **1.50** | **1.24** |
| spider | 12.12 | **2.01** | **3.02** | **4.28** | **1.24** | **1.41** | **1.88** |

**Scaling of each version compared to its own 1-thread / 1-process run** (large images only). This shows how well each version uses more cores, independent of the sequential measurement:

| Image | Pixels (M) | OMP 2T | OMP 4T | OMP 8T | MPI 2P | MPI 4P | MPI 8P |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| flower | 3.43 | 1.49 | 3.23 | 3.86 | 1.47 | 1.64 | 1.31 |
| cathedral | 6.02 | 1.59 | 2.21 | 3.62 | 1.79 | 1.76 | 1.71 |
| artificial | 6.29 | 1.47 | 2.72 | 4.47 | 1.65 | 1.93 | 1.68 |
| nightshot | 7.38 | 1.34 | 2.12 | 4.03 | 1.62 | 2.14 | 1.76 |
| spider | 12.12 | 1.72 | 2.59 | 3.68 | 1.76 | 2.00 | 2.67 |

**Efficiency** (speedup / number of threads or processes) on the largest image (spider web, 12.12 MP), compared to sequential: OpenMP 4 threads = 0.75, OpenMP 8 threads = 0.54, MPI 4 processes = 0.35, MPI 8 processes = 0.24.

## 6.5 Charts

![Execution time vs image size](../benchmarks/charts/time_vs_image_size.png)

![Speedup vs threads / processes](../benchmarks/charts/speedup_vs_threads_processes.png)

![Speedup by image size](../benchmarks/charts/speedup_by_image_size.png)

## 6.6 Analysis

**1. Small images (up to 512 x 512): parallelism does not help.**
The whole sequential computation takes less than 0.7 ms. Creating and synchronizing threads (OpenMP) or sending data between processes (MPI) costs about as much or more than the work itself. MPI is the worst case here: with 8 processes it takes 3.5–5.2 ms, up to about 50x slower than sequential on the Einstein image, because the MPI collective operations have a fixed cost that does not depend on the image size.

**2. From about 1 million pixels, OpenMP is clearly the fastest.**
With 8 threads, OpenMP is about 2.8–4.5x faster than sequential on the images of 1 MP and more (6.5x on the artificial image, see point 6). Compared to its own 1-thread run, OpenMP with 8 threads is 3.6–4.5x faster on the large images. 8 threads were always faster than 4 threads on these images, even though the CPU has only 4 physical cores: the 2 hardware threads per core (SMT) help hide the waiting time for memory.

**3. MPI only helps on the largest images, and the gain is small.**
MPI with 1 process is 1.1–1.7x **slower** than sequential on the large images. It does the same work, plus copying the whole image to the processes (`MPI_Scatterv`) and back (`MPI_Gatherv`). This shows the pure cost of communication. With more processes MPI becomes clearly faster than sequential only from about 6 MP (on the 1 MP airplane image MPI also looks faster, but the sequential time there is noisy, see point 6): the best results are 1.5–1.9x (cathedral 1.49x with 2 processes, artificial 1.74x and nightshot 1.50x with 4, spider web 1.88x with 8). On the 3.43 MP flower image, MPI never beats sequential.

**4. Why OpenMP beats MPI on a single machine.**
Histogram equalization does very little work per pixel: one increment for the histogram (step 1) and one table lookup (step 5). With OpenMP, all threads read the same image directly from shared memory, so no data is copied. With MPI, every process has its own memory, so the image has to be copied to the processes and the result copied back. That is about 2 bytes of copying for every pixel, which costs about as much as the computation itself. The communication for the histogram (`MPI_Allreduce` of 256 integers) is very small. MPI is designed for clusters of several machines, where each machine adds its own memory and memory bandwidth. On one laptop all processes share the same memory and the same 4 cores, so MPI only adds overhead.

**5. Why the speedup is far from ideal (8x).**
- The program is **memory-bound**: each pixel is read and written once with almost no computation, so the speed is limited by memory bandwidth, which all cores share.
- The laptop has only **4 physical cores**. Threads 5–8 share a core with another thread, so they add much less than a full core.
- Steps 2–4 (probability, cumulative probability, lookup table) run sequentially in all versions. They only loop over 256 values, so they are not the bottleneck.
- For MPI, the scatter and gather copies grow with the image size, so they never disappear.

**6. Measurement noise.**
The sequential version and OpenMP with 1 thread do exactly the same work, but on this laptop their times still differ, for example 40.0 vs 34.4 ms on spider web and 3.2 vs 1.2 ms on airplane. This comes from the laptop (CPU frequency changes, power management, background Windows activity), not from the algorithm. Because of this, single values such as the 6.5x on the artificial image should not be over-interpreted. The main trends were the same in all of our benchmark runs: sequential was the fastest on the smallest images, OpenMP was the fastest on the large images, and MPI with 8 processes was the slowest on the small images.

# 7. Conclusion

- **All three versions are correct:** Sequential, OpenMP and MPI produce identical output images for every test image and pass the 4x4 example from the project description.
- **Sequential** is the best choice for small images (below about 1 million pixels). The work is so small that any parallel overhead makes the program slower.
- **OpenMP** is the best choice on a single multi-core computer. It reached about 3–4.5x speedup with 8 threads on the large images, because the threads share memory and no data has to be copied.
- **MPI** works correctly with any number of processes (including pixel counts that do not divide evenly), but on one laptop its communication cost (copying the image to the processes and back) is about as large as the computation. It was only 1.5–1.9x faster than sequential, and only on the largest images. MPI would be more useful on a real cluster with many machines, or for images too large for one machine's memory.
- **Image size matters most:** the larger the image, the more the parallel versions gain, because the fixed overhead (thread start, MPI communication setup) becomes small compared to the work.
- **Possible improvements:** combining MPI between machines with OpenMP inside each machine (hybrid MPI + OpenMP), testing on a real multi-node cluster, testing even larger images (for example 39 MP), or using a GPU (CUDA), which suits this kind of simple per-pixel work.
