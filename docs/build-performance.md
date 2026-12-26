# Build performance

## Measured environment

- Windows host with WSL, 16 logical CPUs and 15 GiB RAM.
- Source and generated artifacts under `/mnt/d`, a 9p filesystem.
- GCC C++11 Debug, 222 compile/link steps after implementation unification.
- Timing command: `/usr/bin/time -p cmake --build build/wsl-gcc --clean-first -j<N>`.

The benchmark includes compilation and linking, not CTest execution. Parallel projects on the host can change absolute timings, so comparisons are kept on the same source and build directory with their exact commands.

## Results

| Build | Wall time | User CPU | System CPU |
| --- | ---: | ---: | ---: |
| Original default-on, `-j4` | 71.25 s | 101.78 s | 35.24 s |
| Unified implementation, `-j4` | 75.52 s | 90.78 s | 37.61 s |
| Unified implementation and shared PCH, `-j4` | 107.30 s | 84.29 s | 54.39 s |
| Unified implementation, `-j8` | 57.67 s | 109.98 s | 55.75 s |

The unified build removes five redundant full implementation libraries and reduces project counts from 76 to 71 for VS2013/2017 and from 117 to 112 for modern Visual Studio versions. Disabled, minimal, fixed-reallocation, and C++20 variants remain separate because their macro environments differ.

Shared PCH produced 4.9 MB C99, 16 MB C++11, and 26 MB C++20 files. It reduced user CPU time but increased 9p I/O and total wall time. The PCH implementation was removed rather than retained on the basis of a theoretical improvement.

## Sequential full gate

Use:

```bat
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\Verify-LocalMatrix.ps1
```

The runner executes these steps in sequence:

1. Visual Studio 2013–2026 incremental builds and application tests with `/m:4`.
2. WSL GCC/Clang Debug and Release, then GCC/Clang ASan+UBSan with leak detection and UBSan failure handling.
3. Manifest and Apache license validation.
4. VS2022 Debug and Release builds and full CTest suites.
5. `git diff --check`.

WSL defaults to `-j8`, which gave the fastest measured clean-first build in this comparison. Override it only with a positive integer:

```sh
ATHENA_WSL_JOBS=4 bash tools/verify_wsl.sh
```

Set `ATHENA_NATIVE_REBUILD=1` when a forced native rebuild is specifically required. Normal verification uses incremental builds and still runs every test. No clean build, PCH, external cache, or reduced test selection is required by the standard gate.

## Full-gate evidence

The sequential runner completed the complete matrix in **20:05.308**:

- Visual Studio 2013–2026 solutions and applications: **7:59.847**.
- Six WSL configurations: **612 seconds**, including manifest validation. Every configuration passed **1211/1211** tests.
- VS2022 Debug: **51.009 seconds**, **1212/1212** tests.
- VS2022 Release: **56.486 seconds**, **1212/1212** tests.
- Manifest validation: **1166 cases**, **71 projects** for VS2013/2017, **112 projects** for modern IDEs, **67 unique VS2013 tests**, and all golden/license/source guards passed.

The default-on feature policy, Apache-2.0 license header, JSON DOM/serialization, and sequential build optimization all passed on the same final source snapshot.
