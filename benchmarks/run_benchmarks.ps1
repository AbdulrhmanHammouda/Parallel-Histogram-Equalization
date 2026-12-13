# Runs Sequential, OpenMP and MPI on the same machine and saves a timing comparison.
# Run from the repo root:
#   powershell -ExecutionPolicy Bypass -File benchmarks\run_benchmarks.ps1
#
# Laptop timings are noisy, so everything is repeated in rounds
# (sequential -> openmp -> mpi, then again) and the median of all runs is kept.

$inv = [System.Globalization.CultureInfo]::InvariantCulture
Set-Location (Split-Path -Parent $PSScriptRoot)

$counts = @(1, 2, 4, 8)
$rounds = 3
$mpiRunsPerRound = 2
$resultsDir = "benchmarks/results"
New-Item -ItemType Directory -Force -Path "build", $resultsDir | Out-Null

$ompCsv = "$resultsDir/openmp_results.csv"
$backup = Join-Path $env:TEMP "openmp_results_backup.csv"
$hadOriginal = $false

function Restore-OpenMPCsv {
    if ($script:hadOriginal) { Copy-Item $backup $ompCsv -Force }
}

function Fail($msg) {
    Restore-OpenMPCsv
    Write-Host "ERROR: $msg" -ForegroundColor Red
    exit 1
}

function Median($values) {
    $sorted = @($values | Sort-Object)
    $n = $sorted.Count
    if ($n -eq 0) { return $null }
    if ($n % 2 -eq 1) { return $sorted[($n - 1) / 2] }
    return ($sorted[$n / 2 - 1] + $sorted[$n / 2]) / 2
}

function Num($text) { return [double]::Parse($text, $inv) }

function Fmt($value, $format = "0.0000") {
    if ($null -eq $value) { return "" }
    return ([double]$value).ToString($format, $inv)
}

function AddTime($table, $key, $value) {
    if (-not $table.ContainsKey($key)) { $table[$key] = @() }
    $table[$key] += $value
}

# ---------------- machine info (for the report) ----------------
$cpu = Get-CimInstance Win32_Processor | Select-Object -First 1
$ramGB = [math]::Round((Get-CimInstance Win32_ComputerSystem).TotalPhysicalMemory / 1GB, 1)
$info = @(
    "CPU: $($cpu.Name.Trim())",
    "Cores: $($cpu.NumberOfCores) physical, $($cpu.NumberOfLogicalProcessors) logical",
    "RAM: $ramGB GB",
    "OS: $((Get-CimInstance Win32_OperatingSystem).Caption)",
    "Compiler: $(g++ --version | Select-Object -First 1)",
    "Flags: -O2 -std=c++17 (same for all three versions)",
    "Method: $rounds rounds (sequential -> openmp -> mpi each round). Sequential/OpenMP: 3 runs per round. MPI: $mpiRunsPerRound runs per round. Final time = median of all runs",
    "Date: $(Get-Date -Format 'yyyy-MM-dd HH:mm')"
)
$info | Set-Content "$resultsDir/machine_info.txt"
$info | ForEach-Object { Write-Host $_ }

# ---------------- compile ----------------
Write-Host "`nCompiling..." -ForegroundColor Cyan
g++ -O2 -std=c++17 src/sequential/main.cpp -o build/sequential.exe
if ($LASTEXITCODE -ne 0) { Fail "sequential did not compile" }

g++ -O2 -std=c++17 -fopenmp src/openmp/main.cpp -o build/openmp.exe
if ($LASTEXITCODE -ne 0) { Fail "openmp did not compile (install mingw-w64-ucrt-x86_64-libgomp in MSYS2)" }

$sdk = "C:\Program Files (x86)\Microsoft SDKs\MPI"
$mpiInc = $env:MSMPI_INC
$mpiLib = $env:MSMPI_LIB64
if (-not $mpiInc) { $mpiInc = "$sdk\Include\" }
if (-not $mpiLib) { $mpiLib = "$sdk\Lib\x64\" }

$built = $false
if (Test-Path ($mpiInc.TrimEnd('\', '/') + "/mpi.h")) {
    Write-Host "Using MS-MPI SDK: $mpiInc"
    g++ -O2 -std=c++17 src/mpi/main.cpp -I"$($mpiInc)." -L"$($mpiLib)." -lmsmpi -o build/hist_mpi.exe
    $built = ($LASTEXITCODE -eq 0)
}
if (-not $built) {
    # no working MS-MPI SDK, use the msmpi package from MSYS2 instead
    Write-Host "Trying the MSYS2 msmpi package..."
    g++ -O2 -std=c++17 src/mpi/main.cpp -lmsmpi -o build/hist_mpi.exe
    $built = ($LASTEXITCODE -eq 0)
}
if (-not $built) { Fail "mpi did not compile. In the MSYS2 window run: pacman -S --needed mingw-w64-ucrt-x86_64-msmpi   then run this script again" }

$mpiexec = "mpiexec"
if ($env:MSMPI_BIN) { $mpiexec = Join-Path $env:MSMPI_BIN "mpiexec.exe" }
if (-not (Get-Command $mpiexec -ErrorAction SilentlyContinue)) { Fail "mpiexec not found (install the MS-MPI runtime msmpisetup.exe)" }

$images = @(Get-ChildItem "data/input" -File |
    Where-Object { @(".png", ".jpg", ".jpeg", ".bmp", ".pgm") -contains $_.Extension.ToLower() } |
    Sort-Object Name)
if ($images.Count -eq 0) { Fail "no images found in data/input" }

# ---------------- rounds ----------------
$script:hadOriginal = Test-Path $ompCsv
if ($script:hadOriginal) { Copy-Item $ompCsv $backup -Force }

$seqT = @{}
$seqInfo = @{}
$ompT = @{}
$mpiT = @{}
$mpiSize = @{}
$mpiSkipped = 0

for ($round = 1; $round -le $rounds; $round++) {
    Write-Host "`n================ Round $round of $rounds ================" -ForegroundColor Cyan

    Write-Host "[Sequential]" -ForegroundColor Cyan
    if ($round -eq 1) { & ./build/sequential.exe } else { & ./build/sequential.exe | Out-Null }
    if ($LASTEXITCODE -ne 0) { Fail "sequential run failed" }
    foreach ($row in Import-Csv "$resultsDir/sequential_results.csv") {
        $seqInfo[$row.Image] = $row
        AddTime $seqT $row.Image (Num $row.Time_ms)
    }

    Write-Host "[OpenMP]" -ForegroundColor Cyan
    if ($round -eq 1) { & ./build/openmp.exe } else { & ./build/openmp.exe | Out-Null }
    if ($LASTEXITCODE -ne 0) { Fail "openmp run failed" }
    foreach ($row in Import-Csv $ompCsv) {
        AddTime $ompT "$($row.Image)|$($row.Threads)" (Num $row.Time_ms)
    }

    Write-Host "[MPI]" -ForegroundColor Cyan
    foreach ($img in $images) {
        foreach ($p in $counts) {
            for ($r = 0; $r -lt $mpiRunsPerRound; $r++) {
                # stderr hidden: a run that cannot save its file (file still locked by Windows) is just skipped
                $out = & $mpiexec -n $p ./build/hist_mpi.exe "data/input/$($img.Name)" "data/output/mpi/images/$($img.BaseName).png" 2>$null | Out-String
                if ($out -match 'Image:\s+(\d+) x (\d+)') { $mpiSize[$img.BaseName] = @([int]$Matches[1], [int]$Matches[2]) }
                if ($out -match 'Time:\s+([0-9.]+)') {
                    AddTime $mpiT "$($img.BaseName)|$p" (Num $Matches[1])
                } else {
                    $mpiSkipped++
                }
            }
        }
        Write-Host "  $($img.BaseName) done"
    }
}

Restore-OpenMPCsv

# ---------------- save results ----------------
$seqLines = @("Image,Width,Height,Pixels_M,Time_ms")
$mpiLines = @("Image,Width,Height,Pixels_M,Processes,Time_ms")

$header = "Image,Pixels_M,Sequential_ms"
foreach ($c in $counts) { $header += ",OpenMP_${c}T_ms" }
foreach ($c in $counts) { $header += ",MPI_${c}P_ms" }
$lines = @($header)

Write-Host "`n===== Comparison (ms, same machine, median of all runs) =====" -ForegroundColor Green
$title = "{0,-28}{1,9}" -f "Image", "Seq"
foreach ($c in $counts) { $title += "{0,9}" -f "OMP-$c" }
foreach ($c in $counts) { $title += "{0,9}" -f "MPI-$c" }
Write-Host $title
Write-Host ("-" * $title.Length)

foreach ($img in $images) {
    $name = $img.BaseName
    if (-not $seqInfo.ContainsKey($name)) { continue }
    $s = $seqInfo[$name]

    $seqMed = Median $seqT[$name]
    $seqLines += "$name,$($s.Width),$($s.Height),$($s.Pixels_M),$(Fmt $seqMed)"

    $vals = @($seqMed)
    foreach ($c in $counts) { $vals += (Median $ompT["$name|$c"]) }
    foreach ($c in $counts) {
        $m = Median $mpiT["$name|$c"]
        $vals += $m
        if ($null -eq $m) { Fail "MPI never ran successfully for $name with $c processes" }
        $mpiLines += "$name,$($s.Width),$($s.Height),$($s.Pixels_M),$c,$(Fmt $m)"
    }

    $lines += "$name,$($s.Pixels_M)," + (($vals | ForEach-Object { Fmt $_ }) -join ",")

    $row = "{0,-28}" -f $name
    foreach ($v in $vals) { $row += "{0,9}" -f (Fmt $v "0.000") }
    Write-Host $row
}

$seqLines | Set-Content "$resultsDir/sequential_results.csv"
$mpiLines | Set-Content "$resultsDir/mpi_results.csv"
$lines | Set-Content "$resultsDir/comparison_results.csv"

if ($mpiSkipped -gt 0) {
    Write-Host "`n($mpiSkipped MPI runs were skipped because Windows was still busy with the output file, the other runs were used)"
}

Write-Host "`nSaved:"
Write-Host "  $resultsDir/comparison_results.csv  (all three, same machine)"
Write-Host "  $resultsDir/sequential_results.csv"
Write-Host "  $resultsDir/mpi_results.csv"
Write-Host "  $resultsDir/machine_info.txt"
