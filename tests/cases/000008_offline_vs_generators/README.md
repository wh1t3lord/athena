# 000008 — Offline Visual Studio generators

## What is tested

Committed `.sln/.vcxproj` files, their generation, and real builds for VS2013, VS2017, VS2019, VS2022, and VS2026 without dependency downloads. The test also covers relative source paths, output isolation, and execution of the resulting applications.

## References

- `ide/vs/README.md`.
- `ide/vs/vsXX/athena.sln` and the related `.vcxproj` files.
- `ide/vs/common/Generate-NativeSolution.ps1` and `Invoke-NativeVerify.ps1`.
- Versioned `generate.bat` and `verify.bat` scripts.
- `AGENTS.md`, local compiler matrix.

A browser reference is not applicable because this test validates build integration.

## Inputs and environment

- Local VS2013 v120, VS2017, VS2019, VS2022, and VS2026 installations.
- CMake 4.3.2 and Windows PowerShell.
- The VS2013 root is detected through `VS120COMNTOOLS` or `ATHENA_VS13_ROOT`.
- Output is written to `build/ide/<version>` and excluded from commits.

## Expected behavior

- All five `ide/vs/vsXX/athena.sln` files exist and open through MSBuild without CMake configuration.
- VS2013/2017 contain twenty-five projects; modern IDEs contain thirty-four projects.
- Project references connect executables to the correct implementation library.
- VS2013 builds and runs nineteen executables in every `Debug/Release × Win32/x64` configuration.
- VS2017 performs an x64 Debug Rebuild and runs nineteen core executables.
- VS2019/2022/2026 perform an x64 Debug Rebuild, build `athena_bake`, and run all twenty-six core/tool/application test executables.
- `generate_all.bat` creates build-tree solutions; `generate_committed.bat` updates committed solutions.
- `verify_all.bat` stops at the first error and succeeds only after every compiler passes.

## Pass criteria

All generators run offline. No absolute source paths appear in generated VS2013 project files, and no MSBuild errors, compiler warnings, failed tests, or application crashes occur.

## Run

```bat
ide\vs\generate_all.bat
ide\vs\generate_committed.bat
ide\vs\verify_all.bat
```

For a custom VS2013 installation path:

```bat
set ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0
ide\vs\vs13\verify.bat
```
