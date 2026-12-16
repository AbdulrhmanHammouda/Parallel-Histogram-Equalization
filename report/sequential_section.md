# 4.1 Sequential Implementation

**Authors:** Marwan Elsaba, Kareem Ahmed
**Source file:** `src/sequential/main.cpp`

## Overview

The sequential version is the baseline of the project. It runs on a single thread and its execution time (T_seq) is used to compute the speedup of the OpenMP and MPI versions (Speedup = T_seq / T_parallel). It is also the correctness reference: the OpenMP and MPI outputs must be identical to it pixel by pixel.

Images are loaded and saved using the shared team header `common/image_io.h` (stb_image / stb_image_write). As allowed by the TA, the library is only used to read and write images. All the histogram equalization steps are written manually.

## Data Structures

| Name | Type | Purpose |
| :--- | :--- | :--- |
| `GrayImage` | `width`, `height`, `vector<unsigned char> pixels` | The image stored as a flat 1D array of N = W x H gray values (0..255) |
| `hist[256]` | `int` | Number of pixels for each intensity |
| `cumCount` | `long long` | Running count of pixels with intensity <= i |
| `lut[256]` | `unsigned char` | Lookup table: old intensity -> new intensity |

## Algorithm (the 5 steps from the project description)

1. **Count pixel intensities:** one loop over all N pixels, `hist[pixel]++`.
2. **Probability:** `p(i) = hist[i] / N`.
3. **Cumulative probability:** `cumProb(i) = p(0) + ... + p(i) = cumCount / N`, where `cumCount` is a running sum of `hist`.
4. **Scale and floor:** `lut[i] = floor(cumProb(i) * 255)`, computed as `cumCount * 255 / N` in whole numbers so the floor is exact. (Adding up decimal probabilities left the last cumProb at 0.99999… on some images, so the brightest pixels became 254 instead of 255.)
5. **Output image:** one loop over all N pixels, `out[i] = lut[in[i]]`.

Steps 1 and 5 loop over all N pixels. Steps 2, 3 and 4 only loop over 256 values, so almost all of the work is in steps 1 and 5. That is why these two steps are the ones parallelized in OpenMP and MPI.

**Complexity:** O(N + L) time, where N = W x H and L = 256 gray levels. Memory is O(N) for the input and output images.

## How to Compile and Run

Compile from the repository root:

```
g++ -O2 -std=c++17 src/sequential/main.cpp -o sequential.exe
```

- **Batch mode:** `.\sequential.exe` runs all images in `data/input/`, prints a table and saves a CSV.
- **Single mode:** `.\sequential.exe <input_image> <output_image>`

The program works with any image size because the width and height are read from the file at runtime. For each image it saves:
- the equalized image (`data/output/sequential/images/`)
- input and output histograms (`data/output/sequential/histograms/`)
- a comparison card with input, output and both histograms (`data/output/sequential/comparisons/`)
- the timing results (`benchmarks/results/sequential_results.csv`)

## Correctness Verification

- **4x4 example from the project description** (values 1..8 scaled to 1..20): the output is exactly `[[8,5,11,13],[18,18,20,5],[8,1,5,8],[13,11,15,18]]` -> **PASS**.
- **Comparison with OpenMP and MPI:** for all 10 test images, the sequential output is identical pixel by pixel to both the OpenMP and the MPI output -> **10/10 MATCH** for each.
- **Edge cases:** odd size image (503 x 317), very small image (7 x 3) and a flat image where all pixels have the same value (the output becomes all 255, as expected from the formula). All gave the same result as OpenMP and MPI (MPI tested with 2 and 5 processes, so the pixel count does not divide evenly).

## Timing Method

- Only the 5 steps are timed (`std::chrono::steady_clock`). Reading and writing image files is not included, so the comparison with OpenMP and MPI is fair.
- Each image is run 3 times per program run, and the whole benchmark (`benchmarks/run_benchmarks.ps1`) was repeated in 3 rounds. The time below is the **median of all 9 runs**, which removes random spikes caused by background activity on the laptop.
- All three versions (Sequential, OpenMP, MPI) were measured on the **same laptop** with the same compiler flags, so the times can be compared directly.
- Environment: AMD Ryzen 7 3700U (4 cores / 8 threads), 13.9 GB RAM, Windows 11 Home, g++ 16.2.0 (MSYS2 UCRT64), flags `-O2 -std=c++17`, charger plugged in, Best performance power mode.

## Results

| Image | Resolution | Pixels (M) | Time (ms) | Time per Mpixel (ms) |
| :--- | :--- | ---: | ---: | ---: |
| 00_einstein | 227 x 222 | 0.05 | 0.084 | 1.67 |
| 01b_moon_256x256 | 256 x 256 | 0.07 | 0.107 | 1.63 |
| 02d_truck_512x512 | 512 x 512 | 0.26 | 0.678 | 2.59 |
| 02e_boat_512x512 | 512 x 512 | 0.26 | 0.537 | 2.05 |
| 03c_airplane_u2_1024x1024 | 1024 x 1024 | 1.05 | 3.179 | 3.03 |
| 04_flower_2268x1512 | 2268 x 1512 | 3.43 | 7.326 | 2.14 |
| 05b_cathedral_2000x3008 | 2000 x 3008 | 6.02 | 18.607 | 3.09 |
| 05f_artificial_3072x2048 | 3072 x 2048 | 6.29 | 24.609 | 3.91 |
| 06_nightshot_3136x2352 | 3136 x 2352 | 7.38 | 20.961 | 2.84 |
| 07b_spider_web_4256x2848 | 4256 x 2848 | 12.12 | 40.041 | 3.30 |
| **Total** | | | **116.129** | |

**Observations:**
- The time grows roughly linearly with the number of pixels, as expected from O(N + L).
- Images under 1 million pixels take about 1.6–2.6 ms per million pixels, while images of 1 million pixels and more take about 2.1–3.9 ms per million pixels. Small images fit in the CPU cache (4 MB L3 on this CPU), large ones have to be read from main memory, which is slower.
- The time per pixel is not perfectly constant because the measurements were taken on a laptop, where CPU speed changes with temperature and background activity. This is why every time is the median of 9 runs.
- The sequential time is already very small for small images (under 0.7 ms up to 512 x 512). This means the parallel versions cannot help much there, because creating threads or sending MPI messages costs more than the work itself. The benefit of parallelism appears on the larger images (see section 6).

## Screenshots

Use these files from `data/output/sequential/comparisons/` (input image + histogram on top, output image + histogram on the bottom):
- `00_einstein_comparison.png` (same image as the project description)
- `06_nightshot_3136x2352_comparison.png` (dark, low-contrast image where the improvement is very clear)
