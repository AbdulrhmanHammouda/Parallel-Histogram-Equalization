# Project #4: Parallel Histogram Equalization of Grayscale Images

Repository for the HPC course project implementing **Histogram Equalization of Grayscale Images** using three compulsory approaches:

1. **Sequential** (baseline & correctness reference)
2. **OpenMP** (shared-memory parallelism with dynamic thread count & dynamic input size)
3. **MPI** (distributed-memory parallelism with dynamic process/node count & dynamic input size)

> **Academic Integrity Notice:** All source code in this repository must be authored originally by our team members.

---

## Repository Structure

```text
Parallel-Histogram-Equalization/
├── .gitignore
├── README.md
├── docs/
│   ├── PLAN.md                   # Milestones (Dec 11–19), roles, and design checklist
│   ├── GIT_WORKFLOW.md           # Branching, PR, and collaboration rules
│   └── BENCHMARK_CHECKLIST.md    # Test matrix (image sizes, threads, processes, metrics)
├── common/                       # Shared image I/O template/library, shared headers & helpers
├── src/
│   ├── sequential/               # Compulsory: Sequential implementation
│   ├── openmp/                   # Compulsory: OpenMP implementation
│   └── mpi/                      # Compulsory: MPI implementation
├── data/
│   ├── input/                    # Grayscale test images (small -> extra-large)
│   └── output/
│       ├── sequential/           # Sequential outputs (images/, histograms/, comparisons/)
│       ├── openmp/               # OpenMP outputs (images/, histograms/, comparisons/)
│       └── mpi/                  # MPI outputs (images/, histograms/, comparisons/)
├── benchmarks/
│   ├── results/                  # Execution time tables / CSV logs
│   └── charts/                   # Comparison plots (time, speedup, efficiency)
└── report/
    ├── REPORT_OUTLINE.md         # Structure matching all course report requirements
    └── screenshots/              # Input/output images and histograms for the report
```

---

## Key Deadlines

| Milestone | Date |
| :--- | :--- |
| **Project LMS Submission** | **19/12/2026 — 11:59 PM** |
| **Project Discussions Start** | **20/12/2026** (slots TBA) |

---

## Quick Links for Team Members

- Read the full schedule and task breakdown: [docs/PLAN.md](docs/PLAN.md)
- Read the Git branching & collaboration guide before pushing: [docs/GIT_WORKFLOW.md](docs/GIT_WORKFLOW.md)
- Follow the test & timing checklist: [docs/BENCHMARK_CHECKLIST.md](docs/BENCHMARK_CHECKLIST.md)
- Draft the final submission report using: [report/REPORT_OUTLINE.md](report/REPORT_OUTLINE.md)
