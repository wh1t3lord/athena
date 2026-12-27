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

The default focused runner executes these steps in sequence:

1. Visual Studio 2013 incremental builds and application tests with `/m:4`.
2. Visual Studio 2026 incremental builds and application tests with `/m:4`.
3. Manifest and Apache license validation.
4. `git diff --check`.

After **10 completed `TASKS.md` items**, `tools/Verify-LocalMatrix.ps1 -Full` runs the full Visual Studio matrix, six WSL compiler/sanitizer configurations, manifest validation, and VS2022 Debug/Release builds/tests. `-HostedCI` additionally starts and watches the hosted workflow on the published SHA. Release requires the full path regardless of the current task counter.

WSL defaults to `-j8`, which gave the fastest measured clean-first build in this comparison. Override it only with a positive integer:

```sh
ATHENA_WSL_JOBS=4 bash tools/verify_wsl.sh
```

Set `ATHENA_NATIVE_REBUILD=1` when a forced native rebuild is specifically required. Normal verification uses incremental builds and still runs every test. No clean build, PCH, external cache, or reduced test selection is required by the standard gate.

## Focused-gate evidence

The current focused runner completed VS2013, VS2026, and manifest validation in **4:50.901**:

- VS2013 build and all applicable tests: **90.772 seconds**.
- VS2026 build and all applicable tests: **91.189 seconds**.
- Manifest and Apache license validation: **108.819 seconds**.
- External Boost smoke and explicit opt-out: both successful.
- Boost differential: **879 comparisons, 0 mismatches**, and four duplicate-key serialization checks.

This is the expected every-stage gate. The full **20:05.308** matrix and hosted CI belong to the 10-task cadence and release, not to every intermediate stage.

## Full-gate evidence

The sequential runner completed the complete matrix in **20:05.308**:

- Visual Studio 2013–2026 solutions and applications: **7:59.847**.
- Six WSL configurations: **612 seconds**, including manifest validation. Every configuration passed **1211/1211** tests.
- VS2022 Debug: **51.009 seconds**, **1212/1212** tests.
- VS2022 Release: **56.486 seconds**, **1212/1212** tests.
- Manifest validation after HTML 5.0 parser/tree integration: **1169 cases**, **78 projects** for VS2013/2017, **123 projects** for modern IDEs, **74 unique VS2013 tests**, and all golden/license/source guards passed.
- HTML 5.0 initial-form integration adds five CMake targets and uses **81 projects** for VS2013/2017, **128 projects** for modern IDEs, **77 unique VS2013 tests**, and **1170 numbered cases**. The real-browser form oracle requires no network access during hosted validation.
- HTML 5.0 advanced-value integration adds four CMake targets and uses **83 projects** for VS2013/2017, **132 projects** for modern IDEs, **79 unique VS2013 tests**, and **1171 numbered cases**. Hosted validation replays committed GET/DOM evidence without launching Brave.
- HTML 5.0 basic-constraint integration adds five CMake targets and uses **86 projects** for VS2013/2017, **137 projects** for modern IDEs, **82 unique VS2013 tests**, and **1172 numbered cases**. The committed C99 state dump provides 38 browser-differential states without a hosted browser dependency.
- HTML 5.0 bounded-pattern integration adds five CMake targets and uses **89 projects** for VS2013/2017, **142 projects** for modern IDEs, **85 unique VS2013 tests**, and **1173 numbered cases**. The committed C99 state dump provides 39 browser-differential states, 15 invalid controls, and four explicit unsupported constructs without a hosted browser dependency. Full VS2022 Debug CTest passed **1242/1242**. The final focused gate took **6:43.903**: VS2013 **170.664 s**, VS2026 **122.229 s**, manifest/license **110.842 s**, and whitespace **0.145 s**.
- HTML 5.0 activated-form integration adds five CMake targets and uses **92 projects** for VS2013/2017, **147 projects** for modern IDEs, **88 unique VS2013 tests**, and **1174 numbered cases**. Ten committed C99 request records and nine real Brave GET/POST submissions provide zero-difference evidence without a hosted browser dependency. Full VS2022 Debug CTest passed **1247/1247**. The final focused gate took **5:57.279**: VS2013 **143.097 s**, VS2026 **117.496 s**, manifest/license **96.565 s**, and whitespace **0.107 s**.
- HTML 5.0 caller-snapshot integration adds five CMake targets and uses **95 projects** for VS2013/2017, **152 projects** for modern IDEs, **91 unique VS2013 tests**, and **1175 numbered cases**. Four committed C99 request records and three real Brave submissions provide zero-difference evidence without a hosted browser dependency. Full VS2022 Debug CTest passed **1252/1252**. The final focused gate took **8:44.704**: VS2013 **325.208 s**, VS2026 **105.193 s**, manifest/license **94.140 s**, and whitespace **0.131 s**.
- HTML 5.0 control-rendering integration adds six CMake targets and uses **99 projects** for VS2013/2017, **158 projects** for modern IDEs, **95 unique VS2013 tests**, and **1176 numbered cases**. Eleven DOMRect/state records match, with 19 commands, 13 draw calls, and byte-identical reference/D3D11 RGBA `0xED077C05`. Full VS2022 Debug CTest passed **1258/1258**. The focused gate took **10:30.144**: VS2013 **402.907 s**, VS2026 **117.908 s**, manifest/license **109.158 s**, and whitespace **0.141 s**. All six WSL GCC/Clang Debug/Release/ASan configurations passed **1257/1257** tests, with manifest guards and **896 s** total time. The final standard `-Full` matrix completed in **11:43.450**: Visual Studio native **244.359 s**, WSL **302.084 s**, VS2022 Debug **68.878 s**, VS2022 Release **79.706 s**, and whitespace **0.151 s**.
- HTML 5.0 media-resource integration adds five CMake targets and uses **102 projects** for VS2013/2017, **163 projects** for modern IDEs, **98 unique VS2013 tests**, and **1177 numbered cases**. Four available Brave URLs match with one documented missing-resource delta. Full VS2022 Debug CTest passed **1263/1263**. The final focused gate took **5:50.549**: VS2013 **152.463 s**, VS2026 **99.721 s**, manifest/license **98.246 s**, and whitespace **0.106 s**, including all four VS2013 configurations and deterministic package/sidecar checks. Targeted Clang Debug and Clang ASan+UBSan each passed **1262/1262** after correcting the minimal semantic declaration guard; the sanitizer configure/build/test sequence took **4 m 19 s**.

- HTML 5.0 upstream tokenizer integration adds one Python/CTest differential target and **1178 numbered cases** with **2254 mappings**, preserving 102/163 offline project counts and 98 VS2013 executables. All **114** token comparisons match, with one explicit literal-NUL limitation. Full VS2022 Debug CTest passed **1264/1264**; Clang Debug and Clang ASan+UBSan each passed **1263/1263**, and an independent `ATHENA_HTML50_ENABLED=0` baker build returned `NOT_COMPILED`. The final focused gate took **2:24.930**: VS2013 **24.090 s**, VS2026 **26.446 s**, manifest/license **94.303 s**, and whitespace **0.076 s**.

- HTML 5.0 basic adoption integration adds one Python/CTest target and **1179 numbered cases** with **2256 mappings**, preserving 102/163 offline project counts and 98 VS2013 executables. The supported WPT slice has **13 comparisons with zero differences**, seven advanced pending cases, and two explicit exclusions. Full VS2022 Debug CTest passed **1265/1265**; Clang Debug and Clang ASan+UBSan each passed **1264/1264** in **1 m 14 s**. The focused gate took **2:25.979**: VS2013 **22.863 s**, VS2026 **26.414 s**, manifest/license **96.600 s**, and whitespace **0.086 s**.

The default-on feature policy, Apache-2.0 license header, JSON DOM/serialization, and sequential build optimization all passed on the same final source snapshot.
