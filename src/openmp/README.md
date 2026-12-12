# OpenMP Histogram Equalization

Parallel shared-memory implementation of grayscale histogram equalization (`0..255`) using OpenMP.

## Build

From the repository root:

**g++ (MinGW / MSYS2 / Linux):**
```powershell
g++ -O3 -fopenmp src/openmp/main.cpp -o build/hist_omp.exe
```

**MSVC (`cl.exe`):**
```powershell
cl /O2 /EHsc /openmp src/openmp/main.cpp /Fe:build/hist_omp.exe
```

## Run

```powershell
./build/hist_omp.exe <input_image> <output_image> [num_threads]
```

- `<input_image>`: Path to any grayscale image (PNG, JPG, BMP, or binary PGM).
- `<output_image>`: Destination path (`.png`, `.bmp`, `.jpg`, or `.pgm`).
- `[num_threads]`: Optional dynamic thread count (defaults to `omp_get_max_threads()`).

### Example
```powershell
./build/hist_omp.exe data/input/sample.png data/output/sample_omp.png 4
```
