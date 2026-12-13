# MPI Histogram Equalization

Distributed-memory implementation of grayscale histogram equalization (`0..255`) using MPI.
Authors: Seif Amjad & Ahmed Hossam.

## How it works

The five numbered steps are the ones from the project PDF. Scatter and Gather are the MPI communication around them.

- **Load:** Rank 0 loads the image and broadcasts its width and height (`MPI_Bcast`).
- **Scatter:** Rank 0 splits the pixels into one chunk per process and sends them out (`MPI_Scatterv`).
  When the pixel count does not divide evenly by the number of processes, the first ranks get one extra pixel each.
- **Step 1, count intensities:** Each process builds a 256-bin histogram of its own chunk, then `MPI_Allreduce` sums them so every process has the full histogram.
- **Step 2, probability:** `p(i) = count(i) / total pixels`.
- **Step 3, cumulative probability:** running sum of the probabilities.
- **Step 4, scale and floor round:** `lut(i) = floor(cumProb(i) * 255)`.
- **Step 5, output image:** Each process remaps its own pixels with the lookup table.
- **Gather:** Rank 0 collects the chunks (`MPI_Gatherv`), then saves the image, its histograms and the comparison card.

The reported time covers Scatter to Gather. Loading, saving and drawing are not timed.

## Build

From the repository root.

**Linux / WSL (Open MPI or MPICH):**
```bash
mpic++ -O3 src/mpi/main.cpp -o build/hist_mpi
```

**Windows, MS-MPI + g++ (MinGW / MSYS2 / w64devkit), in PowerShell:**
```powershell
g++ -O3 src/mpi/main.cpp -I"$($env:MSMPI_INC)." -L"$($env:MSMPI_LIB64)." -lmsmpi -o build/hist_mpi.exe
```
(The MS-MPI paths end in a backslash, so the trailing `.` keeps PowerShell's quoting intact. Open a new terminal after installing MS-MPI so these variables exist.)

**Windows, MS-MPI + MSVC (`cl.exe`), in a 64-bit Developer PowerShell:**

(The default Developer PowerShell is 32-bit and fails to link the 64-bit MPI library. Open a 64-bit one with: `& "C:\Program Files\Microsoft Visual Studio\2022\Community\Common7\Tools\Launch-VsDevShell.ps1" -Arch amd64`.)

```powershell
cl /std:c++17 /O2 /EHsc src/mpi/main.cpp /I"$($env:MSMPI_INC)." /Fe:build/hist_mpi.exe /link /LIBPATH:"$($env:MSMPI_LIB64)." msmpi.lib
```

## Run

Run from the repository root, because the histogram and comparison files go to `data/output/mpi/`.

**4x4 check from the project PDF** (no arguments, prints `PASS` or `FAIL`):
```powershell
mpiexec -n <num_processes> ./build/hist_mpi.exe
```

**Equalize one image:**
```powershell
mpiexec -n <num_processes> ./build/hist_mpi.exe <input_image> <output_image>
```

- `<num_processes>`: any number of processes (dynamic).
- `<input_image>`: any grayscale image (PNG, JPG, BMP, or binary PGM), any size.
- `<output_image>`: destination path (`.png`, `.bmp`, `.jpg`, or `.pgm`).

### Example
```powershell
mpiexec -n 4 ./build/hist_mpi.exe data/input/00_einstein.png data/output/mpi/images/00_einstein.png
```

Besides the output image, this saves:
- `data/output/mpi/histograms/00_einstein_input_hist.png`
- `data/output/mpi/histograms/00_einstein_output_hist.png`
- `data/output/mpi/comparisons/00_einstein_comparison.png`
