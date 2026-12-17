# Parallel Histogram Equalization of Grayscale Images (HPC Project #4)

C++ implementations of 8-bit grayscale histogram equalization (`0..255`) using **Sequential**, **OpenMP**, and **MPI**, supporting dynamic image sizes and dynamic thread/process counts.

**Team Members:**
- Abdulrahman Wael Maher (`23p0155`)
- Ahmed Hossam Abdullah (`23p0109`)
- Marwan Wagih Mohamed (`23p0247`)
- Seif Amjad (`23p0145`)
- Kareem Ahmed Talat (`23p0225`)

---

## Build (from repository root)

```powershell
# 1. Sequential
g++ -std=c++17 -O3 src/sequential/main.cpp -o build/hist_seq.exe

# 2. OpenMP
g++ -std=c++17 -O3 -fopenmp src/openmp/main.cpp -o build/hist_omp.exe

# 3. MPI (Windows with MS-MPI + g++)
g++ -std=c++17 -O3 src/mpi/main.cpp -I"$($env:MSMPI_INC)." -L"$($env:MSMPI_LIB64)." -lmsmpi -o build/hist_mpi.exe
```

*(On Linux/WSL for MPI: `mpic++ -std=c++17 -O3 src/mpi/main.cpp -o build/hist_mpi`)*

---

## Run

### 1. Sequential
```powershell
# Single image
./build/hist_seq.exe data/input/00_einstein.png data/output/sequential/images/00_einstein.png

# Batch mode (4x4 check + all images in data/input/)
./build/hist_seq.exe
```

### 2. OpenMP (dynamic thread count)
```powershell
# Single image: <input> <output> [num_threads]
./build/hist_omp.exe data/input/00_einstein.png data/output/openmp/images/00_einstein.png 4

# Batch mode (4x4 check + all images in data/input/ across 1, 2, 4, 8 threads)
./build/hist_omp.exe
```

### 3. MPI (dynamic process count)
```powershell
# Single image: mpiexec -n <num_processes> ... <input> <output>
mpiexec -n 4 ./build/hist_mpi.exe data/input/00_einstein.png data/output/mpi/images/00_einstein.png

# 4x4 spec check (works with any number of processes)
mpiexec -n 5 ./build/hist_mpi.exe
```

### Verify Identical Output Across All 3
```powershell
Get-FileHash data/output/sequential/images/00_einstein.png, data/output/openmp/images/00_einstein.png, data/output/mpi/images/00_einstein.png
```

---

## Outputs & Report

- Equalized images, histograms, and 2x2 comparisons are saved under `data/output/{sequential,openmp,mpi}/`.
- Benchmark tables and charts are in `benchmarks/results/` and `benchmarks/charts/`.
- Final report: [report/HPC_Project4_Report.pdf](report/HPC_Project4_Report.pdf)
