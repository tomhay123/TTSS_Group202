param(
    [int]$Runs = 5,
    [string]$OutCsv = "results\bench_a2.csv",
    [string]$OutImgCsv = "results\bench_a2_image.csv"
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
Set-Location $RepoRoot

if (Test-Path "C:\msys64\ucrt64\bin") {
    $env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
}

& "$PSScriptRoot\build.ps1"
New-Item -ItemType Directory -Force -Path "results" | Out-Null

"method,n,num_bins,dist,threads,schedule,run,init_ms,io_ms,compute_ms,total_ms,cost_ms,verified" | Set-Content -Encoding UTF8 $OutCsv

# 1. Scaling across N, distributions, and thread counts (bins = 256)
$Sizes = @(10000, 1000000, 20000000, 100000000)
$Dists = @("uniform", "normal", "skewed", "hotspot")
$ThreadsList = @(1, 2, 4, 6, 8, 12, 16)

$env:OMP_PROC_BIND = "true"
$env:OMP_PLACES = "cores"
$env:OMP_SCHEDULE = "static"
foreach ($n in $Sizes) {
    $mode = if ($n -le 1000000) { "all" } else { "fast" }
    foreach ($d in $Dists) {
        foreach ($t in $ThreadsList) {
            Write-Host "[BENCH A2 - Scale] N=$n, Bins=256, Dist=$d, Threads=$t ..."
            & ".\build\hist_bench.exe" $n 256 $d $t $Runs --method $mode | Add-Content -Encoding UTF8 $OutCsv
            if ($LASTEXITCODE -ne 0) { throw "hist_bench failed at N=$n, Dist=$d, T=$t" }
        }
    }
}

# 2. Varying bin counts B in {4, 16, 256, 4096, 65536} at N = 20,000,000
foreach ($b in @(4, 16, 4096, 65536)) {
    foreach ($d in @("uniform", "skewed")) {
        foreach ($t in @(1, 4, 8, 16)) {
            Write-Host "[BENCH A2 - Bins] N=20000000, Bins=$b, Dist=$d, Threads=$t ..."
            & ".\build\hist_bench.exe" 20000000 $b $d $t $Runs --method fast | Add-Content -Encoding UTF8 $OutCsv
            if ($LASTEXITCODE -ne 0) { throw "hist_bench failed at Bins=$b" }
        }
    }
}

# 3. OpenMP schedule comparison (static vs dynamic vs guided) at N = 20,000,000, Bins = 256
foreach ($sched in @("dynamic,4096", "guided")) {
    $env:OMP_SCHEDULE = $sched
    foreach ($t in @(6, 12, 16)) {
        Write-Host "[BENCH A2 - Schedule] Sched=$sched, Threads=$t ..."
        & ".\build\hist_bench.exe" 20000000 256 "uniform" $t $Runs --method omp_local_padded | Add-Content -Encoding UTF8 $OutCsv
        & ".\build\hist_bench.exe" 20000000 256 "uniform" $t $Runs --method omp_reduction | Add-Content -Encoding UTF8 $OutCsv
    }
}
$env:OMP_PROC_BIND = "true"
$env:OMP_PLACES = "cores"
$env:OMP_SCHEDULE = "static"

# 4. Optional PGM image I/O vs Compute benchmark if sample image exists
foreach ($img in @("data\sample_large.pgm", "data\sample_small.pgm")) {
    if (Test-Path $img) {
        "method,n,num_bins,dist,threads,schedule,run,init_ms,io_ms,compute_ms,total_ms,cost_ms,verified" | Set-Content -Encoding UTF8 $OutImgCsv
        foreach ($t in @(1, 4, 8, 16)) {
            Write-Host "[BENCH A2 - Image] Image=$img, Threads=$t ..."
            & ".\build\hist_bench.exe" --image $img 0 256 "pgm" $t $Runs --method fast | Add-Content -Encoding UTF8 $OutImgCsv
        }
        Write-Host "[BENCH A2] Saved image benchmark to $OutImgCsv"
        break
    }
}

Write-Host "[BENCH A2] Saved results to $OutCsv"
