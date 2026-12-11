# Testing & Benchmarking Checklist

Use this checklist to satisfy the course requirements for **dynamic input sizes**, **dynamic thread/process counts**, and **performance comparison**.

---

## 1. Correctness Verification Tests

Before measuring speed, verify **exact correctness** on every implementation:

- [ ] **Tiny known matrix test:** Verify against the worked 4x4 matrix example from the project description (manual hand calculation).
- [ ] **Standard sample image:** Run on the Einstein grayscale image (and/or course Drive images) and visually verify contrast enhancement.
- [ ] **Edge-case image dimensions:**
  - Odd / prime dimensions (e.g., `503 x 317`) so `total_pixels % num_processes != 0` and `total_pixels % num_threads != 0`.
  - Flat/uniform image (all pixels same intensity) and high-contrast image.
- [ ] **Cross-implementation equivalence:** Confirm `output(OpenMP) == output(Sequential)` and `output(MPI) == output(Sequential)` for every test image and every thread/process count.

---

## 2. Dynamic Input Size Matrix

Test across a wide variety of image resolutions so parallel speedup vs communication overhead is clearly visible:

| Size Category | Example Resolution | Total Pixels | Purpose |
| :--- | :--- | :--- | :--- |
| **Small** | ~512 × 512 | ~0.26M | Highlights parallel/MPI startup overhead |
| **Medium** | ~1920 × 1080 (Full HD) | ~2.07M | Standard real-world image |
| **Large** | ~3840 × 2160 (4K) | ~8.29M | Clear parallel speedup |
| **Extra Large** | ~7680 × 4320 (8K) or larger | ~33.18M+ | Stress-test scalability & memory bandwidth |

---

## 3. Dynamic Threads & Processes Matrix

Record the hardware specs used for ALL runs (CPU model, physical cores, logical threads, RAM, OS, compiler & optimization flags):

- **Sequential:** 1 thread / 1 process (baseline $T_{\text{seq}}$)
- **OpenMP:** `1, 2, 4, 8, 16` threads (up to available CPU cores/threads)
- **MPI:** `1, 2, 4, 8` processes (and multi-node if running on a cluster)

---

## 4. Measurement Guidelines

- Run each configuration **at least 3–5 times** and record the average (or median) execution time to reduce noise.
- Measure **algorithm computation time** separately from **disk I/O time** (you can report both, clearly labeled).
- Save raw timings into `benchmarks/results/` (e.g., CSV files).
- Compute and plot in `benchmarks/charts/`:
  - **Execution Time** ($T_p$) vs Threads / Processes
  - **Speedup:** $S_p = \frac{T_{\text{seq}}}{T_p}$
  - **Efficiency:** $E_p = \frac{S_p}{p}$
- Record observations:
  - At what image size does OpenMP beat Sequential?
  - At what image size does MPI overcome scatter/gather communication overhead?
  - How do OpenMP and MPI compare on the same machine?
