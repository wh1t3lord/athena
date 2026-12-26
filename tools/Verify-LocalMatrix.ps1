param(
    [string]$RootDir = (Join-Path $PSScriptRoot '..'),
    [switch]$Full,
    [switch]$HostedCI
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
    if ($Full) {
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
    }
    else {
        Invoke-Step 'VS2013 focused build and tests' {
            & cmd.exe /d /c 'call ide\vs\vs13\verify.bat'
        }
        Invoke-Step 'VS2026 focused build and tests' {
            & cmd.exe /d /c 'call ide\vs\vs26\verify.bat'
        }
        Invoke-Step 'Manifest and license validation' {
            & wsl.exe -e bash -lc 'cd /mnt/d/prj/cpp/athena && python3 tools/check_manifests.py'
        }
    }
    if ($HostedCI) {
        if (-not $Full) {
            throw 'HostedCI requires the full local matrix'
        }
        Invoke-Step 'Hosted CI workflow' {
            & gh workflow run ci.yml --ref main
            if ($LASTEXITCODE -ne 0) { return }
            $sha = (& git -C $root rev-parse HEAD).Trim()
            $run = $null
            for ($attempt = 0; $attempt -lt 60 -and $null -eq $run; ++$attempt) {
                Start-Sleep -Seconds 2
                $runs = & gh run list --workflow ci.yml --branch main --limit 20 --json databaseId,headSha,status,url | ConvertFrom-Json
                $run = $runs | Where-Object { $_.headSha -eq $sha } | Select-Object -First 1
            }
            if ($null -eq $run) {
                throw "Hosted run was not found for $sha"
            }
            & gh run watch $run.databaseId --exit-status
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
