# Project Plan — Parallel Histogram Equalization (Project #4)

## 1. Problem Overview

Histogram equalization enhances the contrast of a grayscale image (pixel intensities in `0..255`) by redistributing pixel intensities more uniformly across the intensity range.

### Exact 5-Step Algorithm Pipeline (From Project Specification)

All three implementations (**Sequential**, **OpenMP**, and **MPI**) must follow these exact 5 steps so they produce identical outputs:

1. **Step 1 — Count Pixel Intensities (Histogram):**
   Count the total number of pixels associated with each pixel intensity (`0..255` for 8-bit grayscale, or `1..8` in the small worked example).
2. **Step 2 — Calculate Probability of Each Intensity:**
   - Total number of pixels: $N = W \times H$
   - Probability of each intensity $i$:
     $$p(i) = \frac{\text{no. pixels}(i)}{N}$$
3. **Step 3 — Calculate Cumulative Probability (CDF):**
   Compute the running prefix sum across all intensity levels:
   $$\text{Cum.Prob}(i) = \sum_{k=0}^{i} p(k)$$
4. **Step 4 — Scale to Target Intensity Range & Floor Round:**
   Multiply cumulative probability by the target maximum intensity $M$ (`20` in the 4×4 spec example; `255` for standard 8-bit grayscale images) and apply **floor rounding**:
   $$\text{LUT}(i) = \lfloor \text{Cum.Prob}(i) \times M \rfloor$$
5. **Step 5 — Generate Final Output Image:**
   Replace every pixel intensity `x` in the input image with `LUT(x)`.

#### Worked 4×4 Spec Verification Reference ($M = 20$)
Every implementation must pass this exact hand-calculated test before benchmarking:
- **Input (`4×4`, values `1..8`):**
  `[[3, 2, 4, 5], [7, 7, 8, 2], [3, 1, 2, 3], [5, 4, 6, 7]]`
- **Intermediate Table:**

| Intensity | 1 | 2 | 3 | 4 | 5 | 6 | 7 | 8 | 9 | 10 |
| :--- | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
| **No. Pixels** | 1 | 3 | 3 | 2 | 2 | 1 | 3 | 1 | 0 | 0 |
| **Probability** | 0.0625 | 0.1875 | 0.1875 | 0.125 | 0.125 | 0.0625 | 0.1875 | 0.0625 | 0 | 0 |
| **Cum.Prob.** | 0.0625 | 0.25 | 0.4375 | 0.5625 | 0.6875 | 0.75 | 0.9375 | 1 | 1 | 1 |
| **Cum.Prob. × 20** | 1.25 | 5 | 8.75 | 11.25 | 13.75 | 15 | 18.75 | 20 | 20 | 20 |
| **Floor Round** | 1 | 5 | 8 | 11 | 13 | 15 | 18 | 20 | 20 | 20 |

- **Expected Final Output (`4×4`, scaled to `1..20`):**
  `[[8, 5, 11, 13], [18, 18, 20, 5], [8, 1, 5, 8], [13, 11, 15, 18]]`

---

## 2. Compulsory Requirements Checklist

- [x] **Sequential version** implemented in `src/sequential/main.cpp`
- [x] **OpenMP version** implemented in `src/openmp/main.cpp` (with shared `common/image_io.h` & `common/histogram_plot.h`)
- [x] **MPI version** implemented in `src/mpi/main.cpp` (with `src/mpi/README.md`)
- [x] **Dynamic input size:** All three versions accept arbitrary image dimensions/files at runtime (no hardcoded width/height).
- [x] **Dynamic threads / processes:**
  - OpenMP accepts thread count dynamically (CLI argument or `OMP_NUM_THREADS`).
  - MPI runs cleanly with any number of processes (`-np P`), including cases where total pixels are **not** evenly divisible by `P`.
- [x] **Exact output consistency:** OpenMP and MPI outputs match the Sequential output pixel-for-pixel.
- [x] **Timing excludes file I/O** (or reports compute time and total time separately) so parallel speedup is measured fairly.
- [x] **Deliverables ready:** Source code + Report (implementation description, input/output screenshots, timing comparison & conclusion).

---

## 3. Selected Dataset

To satisfy the course requirements (**dynamic input sizes**, **variety of inputs**, and **clear visual contrast enhancement**), we will use a combined two-tier grayscale dataset (plus any sample images provided in the course Drive):

### Tier A — Primary High-Resolution Benchmark Set: `imagecompression.info` (8-bit Grayscale Set)
- **Source:** https://imagecompression.info/test_images/ (*"Gray 8-bit"* package, ~103 MB total, 15 native 8-bit grayscale images, no login required).
- **Why chosen:**
  - Native **8-bit grayscale (`0..255`)** matching the exact problem specification.
  - Wide range of **real high-resolution & odd/non-power-of-two dimensions** (up to **39 million pixels**), ideal for testing dynamic input sizes, uneven MPI chunks ($N \bmod P \neq 0$), and measuring real OpenMP/MPI speedup.
  - Includes low-contrast/dark scenes (e.g., `nightshot_iso_100`, `cathedral`) that clearly demonstrate contrast enhancement in report screenshots.

### Tier B — Small Baseline & Classic Academic Set: USC-SIPI Image Database + Course Drive Images
- **Source:** https://sipi.usc.edu/database/database.php?volume=misc (*Miscellaneous* & *Aerials* monochrome volumes) + course Drive sample images (e.g., Einstein).
- **Why chosen:** Industry-standard `256×256`, `512×512`, and `1024×1024` grayscale images for fast correctness testing, debugging, and demonstrating parallel/MPI startup overhead on small inputs.

### Curated Test Subset (Stored in `data/input/`)

| Size Tier | File in `data/input/` | Source | Resolution ($W \times H$) | Total Pixels | Testing Purpose |
| :--- | :--- | :--- | :--- | :--- | :--- |
| **Tiny (Unit Test)** | In-memory 4×4 Matrix | Project Spec | `4 × 4` | `16` | Exact 5-step hand-verified spec test (`1..8 → 1..20`) |
| **Spec Portrait** | `00_einstein.png` | Project Spec / User Upload | `227 × 222` | `0.05M` | Flagship visual before/after comparison for report |
| **Small** | `01b_moon_256x256.png` | USC-SIPI | `256 × 256` | `0.07M` | Small-input parallel startup overhead check |
| **Small** | `02d_truck_512x512.png` | USC-SIPI | `512 × 512` | `0.26M` | Classic 512×512 academic baseline |
| **Small** | `02e_boat_512x512.png` | USC-SIPI | `512 × 512` | `0.26M` | Classic 512×512 academic baseline |
| **Small-Med** | `03c_airplane_u2_1024x1024.png` | USC-SIPI | `1024 × 1024` | `1.05M` | Crossover point from overhead to speedup |
| **Medium** | `04_flower_2268x1512.png` | imagecompression.info | `2268 × 1512` | `3.43M` | Low-contrast real-world HD/2K workload |
| **Medium** | `05b_cathedral_2000x3008.png` | imagecompression.info | `2000 × 3008` | `6.02M` | Dark, low-contrast high-res image |
| **Medium** | `05f_artificial_3072x2048.png` | imagecompression.info | `3072 × 2048` | `6.29M` | Synthetic image with flat regions |
| **Large (Low Contrast)** | `06_nightshot_3136x2352.png` | imagecompression.info | `3136 × 2352` | `7.38M` | Strong visual before/after for report screenshots |
| **Large** | `07b_spider_web_4256x2848.png` | imagecompression.info | `4256 × 2848` | `12.12M` | Large high-res workload |
| **Extra-Large** | `08_big_tree_6088x4550.png` | imagecompression.info | `6088 × 4550` | `27.70M` | High-load scalability benchmark (local only, too big for Git) |
| **Mega-Scale** | `09_big_building_7216x5412.png` | imagecompression.info | `7216 × 5412` | `39.05M` | Peak speedup & memory-bandwidth benchmark (local only, too big for Git) |

> **Storage Note:** Downloaded images are stored as unified 8-bit grayscale PNGs in `data/input/`. Each algorithm writes its outputs into its own divided folder (`data/output/sequential/`, `data/output/openmp/`, `data/output/mpi/`), each containing `images/`, `histograms/`, and `comparisons/`. Ten curated showcase samples (inputs + the outputs of all three versions) are tracked in Git; the remaining large benchmark images remain local.

---

## 4. Mapping the 5 Steps Across Sequential, OpenMP, and MPI

### Shared Interface (`common/image_io.h`) — Ready
- Loads PNG/JPG/BMP/PGM directly into a flat 1D 8-bit grayscale `GrayImage` buffer (`width`, `height`, `pixels`).
- Saves equalized outputs to PNG/BMP/JPG/PGM so Sequential, OpenMP, and MPI share identical I/O.

### Step-by-Step Execution Strategy

| Step | Sequential (`src/sequential/`) | OpenMP (`src/openmp/`) — Implemented | MPI (`src/mpi/`) |
| :--- | :--- | :--- | :--- |
| **Step 1: Count Intensities** | Single loop over all $N$ pixels incrementing `hist[pixel]` | `#pragma omp parallel` with thread-local `localHist[256]`, `#pragma omp for schedule(static)`, merged in `#pragma omp critical` | Root scatters pixel chunks (`MPI_Scatterv` for uneven $N \bmod P \neq 0$); each rank computes `localHist[256]`, combined via `MPI_Allreduce` (or `MPI_Reduce`) |
| **Step 2: Probability** | Loop `0..255`: `prob[i] = hist[i] / N` | Sequential over 256 bins (faster than spawning threads for 256 iterations) | Computed identically on all ranks (after `MPI_Allreduce`) or on root |
| **Step 3: Cumulative Prob.** | Prefix sum `0..255`: `cumProb[i] = cumProb[i-1] + prob[i]` | Sequential prefix sum over 256 bins (`double` precision) | Computed over 256 bins on all ranks (or root) |
| **Step 4: Scale & Floor Round** | Loop `0..255`: `lut[i] = floor(cumProb[i] * M)` | Sequential over 256 bins (`M = 255` for grayscale, `M = 20` for 4×4 spec test) | Computed on all ranks (or broadcast `lut[256]` via `MPI_Bcast`) |
| **Step 5: Output Image** | Single loop over all $N$ pixels: `out[i] = lut[in[i]]` | `#pragma omp parallel for schedule(static)` over all $N$ pixels | Each rank remaps its local chunk (`localOut[i] = lut[localIn[i]]`), root gathers full image via `MPI_Gatherv` |

---

## 5. Suggested Team Role Division (3–5 Members)

> Teams with more than 5 members require prior instructor approval.

| Role | Primary Ownership | Folder(s) |
| :--- | :--- | :--- |
| **Member 1 — Setup, I/O & Sequential** | Image I/O setup (from Drive template or library), shared interface, Sequential baseline, pixel-wise verification | `common/`, `src/sequential/` |
| **Member 2 — OpenMP Lead** | Shared-memory parallelization, thread scaling, avoiding race conditions & false sharing | `src/openmp/` |
| **Member 3 — MPI Lead** | Distributed-memory parallelization, uneven chunk distribution, collective communication | `src/mpi/` |
| **Member 4 — Datasets & Benchmarking** | Collect/generate multi-size grayscale test images, run all timing experiments, generate charts & tables | `data/input/`, `benchmarks/` |
| **Member 5 — Report & Integration** | Coordinate merges/PRs, capture input/output & histogram screenshots, write report & discussion prep | `report/`, `docs/` |

*(For a 3- or 4-person team, merge Members 4 & 5 into shared responsibilities across the team.)*

---

## 6. Timeline & Milestones (Dec 11 – Dec 19, 2026)

| Dates | Phase | Goals & Exit Criteria |
| :--- | :--- | :--- |
| **Dec 11 (Day 1)** | **Setup & Alignment** | Everyone clones repo, downloads course Drive template & sample images, agrees on language/compiler/image library & shared buffer format. |
| **Dec 12 – Dec 13** | **Common I/O + Sequential** | Image load/save works for any grayscale image size; Sequential version verified on small matrix (e.g., 4x4 example) and real images (e.g., Einstein). |
| **Dec 14 – Dec 16** | **Parallel Implementations** | OpenMP and MPI developed in parallel on separate branches; both pass pixel-exact match against Sequential on multiple image sizes & non-divisible counts. |
| **Dec 17** | **Integration & Benchmarking** | Merge all branches into `main`; run full benchmark suite (varying image sizes, thread counts, process counts) on the same hardware; record timings & generate charts. |
| **Dec 18** | **Report & Screenshots** | Complete report (implementation explanations, input/output + histogram screenshots, timing tables, speedup analysis, conclusion). |
| **Dec 19 (by 11:59 PM)** | **Final QA & LMS Submission** | Clean build test from scratch, verify zip/LMS package, submit well before midnight; prepare for discussions starting **Dec 20**. |
