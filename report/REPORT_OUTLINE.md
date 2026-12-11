# Project Report Outline — Parallel Histogram Equalization

> **Deliverable #2 Requirements:**
> 1. Your implementation with a proper description (Sequential, OpenMP, MPI).
> 2. Screenshots of the input and output (images + histograms).
> 3. Comparison between each approach with respect to execution time, and your conclusion.

---

## 1. Title Page & Team Information
- Course Name & Project #4: Parallel Histogram Equalization of Grayscale Images
- Team Members & IDs
- Role / Contribution Breakdown

## 2. Introduction & Problem Definition
- What histogram equalization is and why it enhances grayscale image contrast.
- Mathematical steps (Histogram → PMF → CDF → Scaling/Floor Rounding → Pixel Remapping).
- Why parallelization is useful for large images.

## 3. System & Environment Setup
- Hardware specifications (CPU, cores, RAM, cluster/nodes if applicable).
- Software/compiler versions (C/C++, OpenMP, MPI implementation, image I/O library).
- Compilation flags and how dynamic inputs / threads / processes are passed at runtime.

## 4. Implementation Descriptions
### 4.1 Sequential Implementation
- Data structures and step-by-step flow.
- Complexity analysis ($O(W \times H + L)$ where $L = 256$).

### 4.2 OpenMP Implementation
- Parallelized stages vs sequential stages (and why).
- How histogram race conditions / false sharing were handled (e.g., private histograms + reduction).
- Dynamic thread configuration.

### 4.3 MPI Implementation
- Data decomposition across `P` processes (including handling non-divisible pixel counts).
- Collective communication pattern (broadcast, scatter, reduce/allreduce, gather).
- Dynamic process/node count support.

## 5. Input and Output Screenshots
- Include side-by-side screenshots from `report/screenshots/`:
  - Original grayscale image + its intensity histogram.
  - Equalized output image + its equalized intensity histogram.
- Confirm visual contrast improvement and pixel-wise verification across Sequential, OpenMP, and MPI.

## 6. Performance Evaluation & Comparison
- Summary tables of execution times (Sequential vs OpenMP vs MPI) across:
  - Different image sizes (Small, Medium, Large, Extra-Large).
  - Different numbers of threads (OpenMP) and processes/nodes (MPI).
- Charts from `benchmarks/charts/`:
  - Execution Time comparison bar/line chart.
  - Speedup ($S_p$) and Efficiency ($E_p$) curves.
- Analysis of overhead (thread creation, memory bandwidth, MPI scatter/gather communication cost on small vs large images).

## 7. Conclusion
- Key takeaways on when Sequential, OpenMP, and MPI each perform best.
- Trade-offs between shared-memory (OpenMP) and distributed-memory (MPI) for histogram equalization.
- Lessons learned and possible future improvements (e.g., hybrid MPI+OpenMP or GPU/CUDA).
