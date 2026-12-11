# Project Plan — Parallel Histogram Equalization (Project #4)

## 1. Problem Overview

Histogram equalization enhances the contrast of a grayscale image (pixel intensities in `0..255`) by redistributing pixel intensities more uniformly across the intensity range.

### Core Algorithm Pipeline (5 Stages)
1. **Histogram Computation:** Count the frequency of each pixel intensity (`0..255`, 256 bins) across all $N = W \times H$ pixels.
2. **Probability Distribution (PMF):** Divide each bin count by total pixels $N$:
   $$p(i) = \frac{\text{count}(i)}{N}$$
3. **Cumulative Probability (CDF):** Compute the prefix sum of probabilities across all 256 intensity levels:
   $$\text{cdf}(i) = \sum_{k=0}^{i} p(k)$$
4. **Intensity Mapping (Lookup Table):** Scale each cumulative probability to the target range (`0..255`) and floor-round:
   $$\text{map}(i) = \lfloor \text{cdf}(i) \times 255 \rfloor$$
5. **Image Transformation:** Replace every pixel intensity `x` in the input image with `map(x)` to produce the output image.

---

## 2. Compulsory Requirements Checklist

- [ ] **Sequential version** implemented in `src/sequential/`
- [ ] **OpenMP version** implemented in `src/openmp/`
- [ ] **MPI version** implemented in `src/mpi/`
- [ ] **Dynamic input size:** All three versions accept arbitrary image dimensions/files at runtime (no hardcoded width/height).
- [ ] **Dynamic threads / processes:**
  - OpenMP accepts thread count dynamically (CLI argument or `OMP_NUM_THREADS`).
  - MPI runs cleanly with any number of processes (`-np P`), including cases where total pixels are **not** evenly divisible by `P`.
- [ ] **Exact output consistency:** OpenMP and MPI outputs match the Sequential output pixel-for-pixel.
- [ ] **Timing excludes file I/O** (or reports compute time and total time separately) so parallel speedup is measured fairly.
- [ ] **Deliverables ready:** Source code + Report (implementation description, input/output screenshots, timing comparison & conclusion).

---

## 3. Parallel Design Considerations (Discussion Points for the Team)

### Shared Interface (`common/`)
Agree on these on **Day 1** so all three implementations plug into the same I/O and testing flow:
- Which image I/O method to use (course Drive template, `stb_image`, OpenCV, or PGM).
- Standard grayscale buffer layout (e.g., flat 1D array of unsigned 8-bit pixels of size `width * height`).
- Consistent CLI interface across all executables (e.g., input path, output path, thread count where applicable).
- Shared verification check (compare output buffer against Sequential reference).

### OpenMP (`src/openmp/`)
- **Stage 1 (Histogram):** Avoid race conditions and false sharing when multiple threads update the 256-bin histogram (compare thread-local/private histograms merged at the end vs atomic updates).
- **Stages 2–4 (PMF, CDF, LUT):** Only 256 bins — tiny workload; keep sequential to avoid parallel overhead.
- **Stage 5 (Pixel Mapping):** Embarrassingly parallel across all $W \times H$ pixels; evaluate scheduling policies (`static`, `dynamic`, `guided`) if relevant.

### MPI (`src/mpi/`)
- **Distribution:** Root process (`rank 0`) loads the image, broadcasts metadata (width/height/total pixels), and distributes pixel chunks across all `P` processes (handle remainder pixels cleanly when $N \bmod P \neq 0$, e.g., using variable-size scatter/gather).
- **Stage 1 (Local Histogram + Reduction):** Each process computes a local 256-bin histogram on its chunk, then combines them into the global histogram via reduction (`Reduce` / `Allreduce`).
- **Stages 2–4 (PMF, CDF, LUT):** Compute the 256-entry lookup table (either on root and broadcast, or identically on all ranks after `Allreduce`).
- **Stage 5 (Local Mapping + Gather):** Each process remaps its local pixel chunk using the LUT, then root gathers the final equalized image and saves it.

---

## 4. Suggested Team Role Division (3–5 Members)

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

## 5. Timeline & Milestones (Dec 11 – Dec 19, 2026)

| Dates | Phase | Goals & Exit Criteria |
| :--- | :--- | :--- |
| **Dec 11 (Day 1)** | **Setup & Alignment** | Everyone clones repo, downloads course Drive template & sample images, agrees on language/compiler/image library & shared buffer format. |
| **Dec 12 – Dec 13** | **Common I/O + Sequential** | Image load/save works for any grayscale image size; Sequential version verified on small matrix (e.g., 4x4 example) and real images (e.g., Einstein). |
| **Dec 14 – Dec 16** | **Parallel Implementations** | OpenMP and MPI developed in parallel on separate branches; both pass pixel-exact match against Sequential on multiple image sizes & non-divisible counts. |
| **Dec 17** | **Integration & Benchmarking** | Merge all branches into `main`; run full benchmark suite (varying image sizes, thread counts, process counts) on the same hardware; record timings & generate charts. |
| **Dec 18** | **Report & Screenshots** | Complete report (implementation explanations, input/output + histogram screenshots, timing tables, speedup analysis, conclusion). |
| **Dec 19 (by 11:59 PM)** | **Final QA & LMS Submission** | Clean build test from scratch, verify zip/LMS package, submit well before midnight; prepare for discussions starting **Dec 20**. |
