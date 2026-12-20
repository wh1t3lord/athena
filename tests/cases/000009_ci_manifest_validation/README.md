# 000009 — CI and manifest validation

## What is tested

The dependency-free validator in `tools/check_manifests.py` and the CI workflows for hosted Windows, Linux, and macOS, plus self-hosted legacy Windows and WSL toolchains.

## References

- `.github/workflows/ci.yml`.
- `.github/workflows/legacy-windows.yml`.
- `tests/manifest.txt` and `tests/standards/`.
- `AGENTS.md`, CI/CD and commit checklist.

A browser reference is not applicable because this test validates repository metadata and build automation.

## Inputs and environment

- Python 3 standard library only; no third-party packages.
- Hosted MSVC on Windows, GCC/Clang on Linux, and AppleClang on macOS.
- Debug and Release configurations.
- Self-hosted runner labels `windows`, `athena-toolchain`, and optionally `wsl` for legacy jobs.

## Expected behavior

- The validator checks record field counts, IDs, targets, directories, README titles and sections, statuses, and reference commit hashes.
- It also validates five committed solutions, project counts, toolsets, relative paths, and output directories.
- Every numbered directory is registered; no unregistered case remains.
- The Level 3 inventory covers all 36 modules from the pinned CSSWG root.
- Hosted CI performs configure, build, CTest, and an applications/tools-only build for every platform matrix entry.
- GCC and Clang sanitizer jobs run the complete suite with ASan, UBSan, and leak detection.
- The validator rejects exception constructs, mutable static declarations, and null bytes in `athena.h`, and checks the sanitizer build/workflow contracts.
- The legacy workflow starts manually and invokes the verified offline VS/WSL generators.
- Invalid metadata or a failed test produces a nonzero exit code.

## Pass criteria

The local validator prints a `37 cases` summary and `36/36` coverage. It also validates pinned golden packages, the streamed main package and its ATCH sidecar, including exact sizes, content IDs, versions, and chunk counts. YAML files parse correctly, and actual CI runs complete successfully on available runners.

## Run

```sh
python3 tools/check_manifests.py
```

Legacy Windows:

```text
Actions → Legacy Windows Toolchains → Run workflow
```
