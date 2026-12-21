$ErrorActionPreference = "Stop"

$RepoRoot = Split-Path -Parent $PSScriptRoot
Set-Location $RepoRoot

if (Test-Path "C:\msys64\ucrt64\bin") {
    $env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
}

New-Item -ItemType Directory -Force -Path "build" | Out-Null

$CommonFlags = @("-O3", "-fopenmp", "-std=c++17", "-Wall", "-Wextra")

$DotSources = @(
    "src\dot_product\main_dot.cpp",
    "src\dot_product\dot_seq.cpp",
    "src\dot_product\dot_omp_manual.cpp"
)
$DotDefines = @()
if (Test-Path "src\dot_product\dot_omp_reduction.cpp") {
    $DotSources += "src\dot_product\dot_omp_reduction.cpp"
    $DotDefines += "-DHAS_DOT_REDUCTION"
}

Write-Host "[BUILD] Compiling build\dot_bench.exe ..."
& g++ @CommonFlags @DotDefines @DotSources -o "build\dot_bench.exe"
if ($LASTEXITCODE -ne 0) { throw "Failed to build dot_bench.exe" }

$HistSources = @(
    "src\histogram\main_hist.cpp",
    "src\histogram\hist_seq.cpp",
    "src\histogram\hist_omp_critical.cpp",
    "src\histogram\hist_omp_local.cpp",
    "src\histogram\hist_omp_reduction.cpp"
)
$HistDefines = @()
if (Test-Path "src\histogram\hist_omp_atomic.cpp") {
    $HistSources += "src\histogram\hist_omp_atomic.cpp"
    $HistDefines += "-DHAS_HIST_ATOMIC"
}
if (Test-Path "src\histogram\hist_omp_par_reduce.cpp") {
    $HistSources += "src\histogram\hist_omp_par_reduce.cpp"
    $HistDefines += "-DHAS_HIST_PAR_REDUCE"
}

Write-Host "[BUILD] Compiling build\hist_bench.exe ..."
& g++ @CommonFlags @HistDefines @HistSources -o "build\hist_bench.exe"
if ($LASTEXITCODE -ne 0) { throw "Failed to build hist_bench.exe" }

if ((Test-Path "tests\test_dot.cpp") -and (Test-Path "src\dot_product\dot_omp_reduction.cpp")) {
    Write-Host "[BUILD] Compiling build\test_dot.exe ..."
    & g++ @CommonFlags "tests\test_dot.cpp" "src\dot_product\dot_seq.cpp" "src\dot_product\dot_omp_manual.cpp" "src\dot_product\dot_omp_reduction.cpp" -o "build\test_dot.exe"
    if ($LASTEXITCODE -ne 0) { throw "Failed to build test_dot.exe" }
}
if ((Test-Path "tests\test_hist.cpp") -and (Test-Path "src\histogram\hist_omp_atomic.cpp") -and (Test-Path "src\histogram\hist_omp_par_reduce.cpp")) {
    Write-Host "[BUILD] Compiling build\test_hist.exe ..."
    & g++ @CommonFlags "tests\test_hist.cpp" "src\histogram\hist_seq.cpp" "src\histogram\hist_omp_critical.cpp" "src\histogram\hist_omp_atomic.cpp" "src\histogram\hist_omp_local.cpp" "src\histogram\hist_omp_reduction.cpp" "src\histogram\hist_omp_par_reduce.cpp" -o "build\test_hist.exe"
    if ($LASTEXITCODE -ne 0) { throw "Failed to build test_hist.exe" }
}

Write-Host "[BUILD] All targets built cleanly"
