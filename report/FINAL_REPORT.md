# HPC Project #4: Parallel Histogram Equalization of Grayscale Images

**Ain Shams University — Faculty of Engineering**

**Team Members:**
- Abdulrahman Wael Maher (`23p0155`)
- Ahmed Hossam Abdullah (`23p0109`)
- Marwan Wagih Mohamed (`23p0247`)
- Seif Amjad (`23p0145`)
- Kareem Ahmed Talat (`23p0225`)

**Source code:** https://github.com/AbdulrhmanHammouda/Parallel-Histogram-Equalization

---

## 1. Problem Overview & Approach

Histogram equalization enhances the contrast of an 8-bit grayscale image (`0..255`) by spreading crowded pixel intensities across the full intensity range. All three C++ implementations follow the exact five steps from the project sheet (using `stb_image` only for loading/saving images, while all algorithm steps are written manually):

1. **Count intensities:** Build a 256-bin histogram counting how many pixels have each intensity (`0..255`).
2. **Probability:** Divide each bin count by total pixels $N = W \times H$: $p(i) = \text{count}(i) / N$.
3. **Cumulative probability:** Compute the running sum across all 256 levels.
4. **Scale and floor round:** Multiply cumulative probability by the max intensity ($M = 255$, or $20$ for the 4×4 spec test) and floor-round into a lookup table `lut[256]`.
5. **Map output image:** Replace every pixel `x` in the input image with `lut[x]`.

**Implementation note:** In the code, Steps 2–4 are computed exactly with integers: `lut[i] = (cumCount(i) × M) / N` with 64-bit integer division. This equals `floor(cumProb(i) × M)`, but it avoids floating-point rounding. With a `double` running sum, the cumulative probability ended at 0.99999… instead of 1.0 on some images, so the brightest level was mapped to 254 instead of 255.

How each of the three approaches works (all supporting dynamic image sizes and dynamic thread/process counts):
- **Sequential (`src/sequential/main.cpp`):** Single-threaded baseline looping over all pixels in Steps 1 and 5, used as the timing baseline ($T_{\text{seq}}$) and correctness reference.
- **OpenMP (`src/openmp/main.cpp`):** Shared-memory parallelism (`omp_set_num_threads`). Step 1 gives each thread a private `localHist[256]` inside `#pragma omp parallel` with `#pragma omp for schedule(static)` and merges them in `#pragma omp critical` to avoid atomic contention and false sharing. Steps 2–4 run on 256 bins, and Step 5 remaps pixels with `#pragma omp parallel for schedule(static)`.
- **MPI (`src/mpi/main.cpp`):** Distributed-memory parallelism (`mpiexec -n P`). Rank 0 broadcasts image dimensions (`MPI_Bcast`) and splits pixels across processes using `MPI_Scatterv` (handling non-divisible counts). Each process counts a local histogram, combines counts via `MPI_Allreduce`, builds `lut[256]`, remaps its local chunk, and sends it back to Rank 0 with `MPI_Gatherv`.

---

## 2. Input & Output Samples

All three implementations pass the 4×4 worked matrix from the project sheet (`1..8 → 1..20`) and produce bit-for-bit identical outputs across all 12 tested images (`12/12 SHA-256 MATCH`). Below is one sample output (with input/output histograms) from each approach:

### Sequential Output — Einstein (`227 x 222`)
![Sequential Output — Einstein](../data/output/sequential/comparisons/00_einstein_comparison.png)

### OpenMP Output — Cathedral (`2000 x 3008`)
![OpenMP Output — Cathedral](../data/output/openmp/comparisons/05b_cathedral_2000x3008_comparison.png)

### MPI Output — Night Highway (`3136 x 2352`)
![MPI Output — Nightshot](../data/output/mpi/comparisons/06_nightshot_3136x2352_comparison.png)

---

## 3. Performance Comparison

All three versions were compiled with `g++ 16.2.0` (`-O3 -std=c++17`) and benchmarked on the same laptop (AMD Ryzen 7 7435HS, 8 physical cores / 16 threads, 15.7 GB RAM, Windows 11, MS-MPI). Each time below is the median across 3 interleaved rounds (file I/O excluded; MPI includes `Scatterv` through `Gatherv`).

**Test datasets:** 12 grayscale images from 0.05 MP to 39.05 MP, from three sources: the Einstein image from the project sheet, the USC-SIPI Image Database (moon, truck, boat, airplane), and the imagecompression.info 8-bit grayscale test set (flower, cathedral, artificial, nightshot, spider_web, big_tree, big_building). Every image was run with Sequential, OpenMP at 1/2/4/8 threads, and MPI at 1/2/4/8 processes.

### Execution Time (ms)

| Image | MP | Seq | OMP 1T | OMP 2T | OMP 4T | OMP 8T | MPI 1P | MPI 2P | MPI 4P | MPI 8P |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `00_einstein` | 0.05 | **0.029** | 0.039 | 0.093 | 0.135 | 0.190 | 0.056 | 0.065 | 0.263 | 0.897 |
| `01b_moon` | 0.07 | **0.035** | 0.046 | 0.108 | 0.181 | 0.297 | 0.067 | 0.080 | 0.286 | 0.844 |
| `02d_truck` | 0.26 | 0.149 | 0.161 | **0.137** | 0.242 | 0.253 | 0.310 | 0.313 | 0.539 | 1.115 |
| `02e_boat` | 0.26 | **0.139** | 0.151 | 0.168 | 0.189 | 0.265 | 0.305 | 0.320 | 0.426 | 1.044 |
| `03c_airplane` | 1.05 | 0.569 | 0.568 | 0.517 | **0.439** | 0.459 | 0.874 | 0.889 | 0.926 | 1.584 |
| `04_flower` | 3.43 | 2.292 | 2.317 | 1.231 | 1.267 | **0.816** | 3.662 | 2.157 | 2.149 | 2.897 |
| `05b_cathedral` | 6.02 | 3.516 | 3.554 | 2.412 | 1.211 | **0.985** | 5.379 | 3.390 | 3.623 | 3.806 |
| `05f_artificial` | 6.29 | 5.813 | 5.900 | 3.655 | 2.313 | **1.413** | 8.376 | 5.449 | 4.120 | 4.623 |
| `06_nightshot` | 7.38 | 5.646 | 5.682 | 3.759 | 2.619 | **1.723** | 8.021 | 5.562 | 4.256 | 4.673 |
| `07b_spider_web` | 12.12 | 8.104 | 8.199 | 4.535 | 2.987 | **2.027** | 13.168 | 8.363 | 6.936 | 6.560 |
| `08_big_tree` | 27.70 | 15.410 | 15.269 | 8.017 | 5.230 | **3.854** | 26.813 | 18.561 | 14.809 | 13.480 |
| `09_big_building` | 39.05 | 22.239 | 22.249 | 12.115 | 7.275 | **6.146** | 38.113 | 25.615 | 20.021 | 19.279 |

### Speedup vs. Sequential ($S_p = T_{\text{seq}} / T_p$)

| Image | MP | OMP 2T | OMP 4T | OMP 8T | MPI 2P | MPI 4P | MPI 8P |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `00_einstein` | 0.05 | 0.31x | 0.21x | 0.15x | 0.45x | 0.11x | 0.03x |
| `01b_moon` | 0.07 | 0.32x | 0.19x | 0.12x | 0.44x | 0.12x | 0.04x |
| `02d_truck` | 0.26 | **1.09x** | 0.62x | 0.59x | 0.48x | 0.28x | 0.13x |
| `02e_boat` | 0.26 | 0.83x | 0.74x | 0.52x | 0.44x | 0.33x | 0.13x |
| `03c_airplane` | 1.05 | **1.10x** | **1.30x** | **1.24x** | 0.64x | 0.61x | 0.36x |
| `04_flower` | 3.43 | **1.86x** | **1.81x** | **2.81x** | **1.06x** | **1.07x** | 0.79x |
| `05b_cathedral` | 6.02 | **1.46x** | **2.90x** | **3.57x** | **1.04x** | 0.97x | 0.92x |
| `05f_artificial` | 6.29 | **1.59x** | **2.51x** | **4.11x** | **1.07x** | **1.41x** | **1.26x** |
| `06_nightshot` | 7.38 | **1.50x** | **2.16x** | **3.28x** | **1.02x** | **1.33x** | **1.21x** |
| `07b_spider_web` | 12.12 | **1.79x** | **2.71x** | **4.00x** | 0.97x | **1.17x** | **1.24x** |
| `08_big_tree` | 27.70 | **1.92x** | **2.95x** | **4.00x** | 0.83x | **1.04x** | **1.14x** |
| `09_big_building` | 39.05 | **1.84x** | **3.06x** | **3.62x** | 0.87x | **1.11x** | **1.15x** |

### Parallel Efficiency ($E_p = S_p / p$)

| Image | MP | OMP 2T | OMP 4T | OMP 8T | MPI 2P | MPI 4P | MPI 8P |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| `einstein` | 0.05 | 16% | 5% | 2% | 22% | 3% | <1% |
| `moon` | 0.07 | 16% | 5% | 1% | 22% | 3% | 1% |
| `truck` | 0.26 | 54% | 15% | 7% | 24% | 7% | 2% |
| `boat` | 0.26 | 41% | 18% | 7% | 22% | 8% | 2% |
| `airplane` | 1.05 | 55% | 32% | 15% | 32% | 15% | 4% |
| `flower` | 3.43 | 93% | 45% | 35% | 53% | 27% | 10% |
| `cathedral` | 6.02 | 73% | 73% | 45% | 52% | 24% | 12% |
| `artificial` | 6.29 | 80% | 63% | 51% | 53% | 35% | 16% |
| `nightshot` | 7.38 | 75% | 54% | 41% | 51% | 33% | 15% |
| `spider_web` | 12.12 | 89% | 68% | 50% | 48% | 29% | 15% |
| `big_tree` | 27.70 | 96% | 74% | 50% | 42% | 26% | 14% |
| `big_building` | 39.05 | 92% | 76% | 45% | 43% | 28% | 14% |

Efficiency drops as p grows. On images of 27 MP and up, OpenMP keeps 74–96% at 2–4 threads and falls to 45–50% at 8 threads, because the loop becomes memory-bandwidth bound. On images of 3.4 MP and up, MPI holds 42–53% at 2 processes and 16% or less at 8, because the `MPI_Scatterv`/`MPI_Gatherv` copying grows with every process on a single machine.

![Execution Time vs Image Size](../benchmarks/charts/time_vs_image_size.png)

![Speedup by Image Size](../benchmarks/charts/speedup_by_image_size.png)

![Speedup Scaling vs Threads and Processes](../benchmarks/charts/speedup_vs_threads_processes.png)

---

## 4. Conclusion

- **Correctness:** Sequential, OpenMP, and MPI all pass the 4×4 spec check and produce identical output images on every tested resolution (from 0.05 MP to 39.05 MP).
- **Small images (< 1 MP):** Sequential is the fastest on almost all of them (`0.03–0.15 ms`), because thread synchronization and MPI communication cost more than the computation itself.
- **Large images on one multi-core machine:** OpenMP is clearly the fastest, reaching **2.8x–4.1x speedup** with 8 threads on 3.4–39 MP images (cutting the 39 MP image from `22.2 ms` to `6.1 ms`) since threads read shared memory directly without copying data. Speedup caps around ~4x because histogram equalization is memory-bandwidth bound.
- **MPI trade-off:** On a single laptop, MPI's `MPI_Scatterv` and `MPI_Gatherv` must copy the full image across process memory, so it takes `38.1 ms` at 1 process vs `22.2 ms` for Sequential on 39 MP. Still, MPI scales ~2.0x against its own 1-process run (`38.1 ms → 19.3 ms`) and beats Sequential (`1.14x–1.41x`) on images from 6.3 MP up. On a multi-node cluster with separate memory per node, MPI would scale much further.
