# 000005 — `athena_conformance` smoke

## What is tested

The C++20 conformance application entry point: ordered manifest parsing, unique IDs and targets, required README sections, case selection, cyclic Left/Right navigation, and held-key repeat.

## References

- `tests/manifest.txt`.
- `AGENTS.md`, numbered-test and `athena_conformance` rules.
- `apps/common/navigation.hpp`.
- `apps/conformance/main.cpp`.

A browser reference is not applicable because this smoke test does not invoke visual rendering.

## Inputs and environment

- Application: `athena_conformance`, compiled as C++20.
- `--root <repository>` identifies the source root without embedding absolute paths in the binary.
- The manifest contains cases `000001–000024`.
- Navigation repeat uses a 350 ms delay and a 90 ms interval.
- No external dependencies are used.

## Expected behavior

- `--list` prints every case in manifest order.
- `--case 000005` prints only the selected record; an unknown ID returns an error.
- Every case README exists and contains the required sections.
- Right and Left navigate between cases and wrap at the boundaries.
- A new direction applies immediately; no repeats occur before 350 ms; repeats then run every 90 ms, including multiple elapsed intervals in one update.
- `--smoke` prints `33 cases, README validation and held-key repeat: success` and exits with code 0.

## Pass criteria

The application passes on VS2019/2022/2026 and WSL GCC/Clang. No crashes, invalid reads, compiler warnings, or incorrect index transitions occur.

## Run

```sh
athena_conformance --root . --list
athena_conformance --root . --case 000005
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_conformance_smoke$' --output-on-failure
```

Graphical reference and diff views arrive with the rendering stage. This smoke test validates the working CLI and navigation foundation.
