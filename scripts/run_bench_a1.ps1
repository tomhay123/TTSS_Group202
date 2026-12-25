param(
    [int]$Runs = 5,
    [string]$OutCsv = "results\bench_a1.csv"
)

$ErrorActionPreference = "Stop"
$RepoRoot = Split-Path -Parent $PSScriptRoot
Set-Location $RepoRoot

if (Test-Path "C:\msys64\ucrt64\bin") {
    $env:PATH = "C:\msys64\ucrt64\bin;" + $env:PATH
}

& "$PSScriptRoot\build.ps1"
New-Item -ItemType Directory -Force -Path "results" | Out-Null

$Sizes = @(10000, 1000000, 20000000, 100000000)
$ThreadsList = @(1, 2, 4, 6, 8, 12, 16)

"method,n,threads,schedule,run,init_ms,compute_ms,cost_ms,result,abs_err,rel_err" | Set-Content -Encoding UTF8 $OutCsv

$env:OMP_PROC_BIND = "true"
$env:OMP_PLACES = "cores"
$env:OMP_SCHEDULE = "static"
foreach ($n in $Sizes) {
    foreach ($t in $ThreadsList) {
        Write-Host "[BENCH A1] N=$n, Threads=$t, Runs=$Runs ..."
        & ".\build\dot_bench.exe" $n $Runs $t | Add-Content -Encoding UTF8 $OutCsv
        if ($LASTEXITCODE -ne 0) { throw "dot_bench failed at N=$n, T=$t" }
    }
}

Write-Host "[BENCH A1] Saved results to $OutCsv"
