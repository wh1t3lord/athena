param(
    [string]$RootDir = (Join-Path $PSScriptRoot '..')
)

$ErrorActionPreference = 'Stop'
$total = [Diagnostics.Stopwatch]::StartNew()
$root = [IO.Path]::GetFullPath($RootDir)

function Invoke-Step {
    param(
        [string]$Name,
        [scriptblock]$Action
    )
    $watch = [Diagnostics.Stopwatch]::StartNew()
    Write-Output "=== $Name ==="
    & $Action
    if ($LASTEXITCODE -ne 0) {
        throw "$Name failed with exit code $LASTEXITCODE"
    }
    Write-Output "=== $Name completed in $($watch.Elapsed.ToString()) ==="
}

Push-Location $root
try {
    Invoke-Step 'Visual Studio native matrix' {
        & cmd.exe /d /c 'call ide\vs\verify_all.bat'
    }
    Invoke-Step 'WSL compiler, sanitizer and manifest matrix' {
        & wsl.exe -e bash -lc 'cd /mnt/d/prj/cpp/athena && bash tools/verify_wsl.sh'
    }
    Invoke-Step 'VS2022 CMake configure' {
        & cmake -S . -B build/vs22
    }
    foreach ($configuration in @('Debug', 'Release')) {
        Invoke-Step "VS2022 $configuration build and tests" {
            & cmake --build build/vs22 --config $configuration --parallel 8
            if ($LASTEXITCODE -ne 0) { return }
            & ctest --test-dir build/vs22 -C $configuration --output-on-failure -j4
        }
    }
    Invoke-Step 'Repository whitespace validation' {
        & git -C $root diff --check
    }
}
finally {
    Pop-Location
}
Write-Output "Local matrix completed in $($total.Elapsed.ToString())"
