# 000005 — `athena_conformance` smoke

## What is tested

The C++20 conformance application entry point: ordered manifest parsing, unique IDs and targets, required README sections, case selection, cyclic Left/Right navigation, and held-key repeat.

## References

- `tests/manifest.txt`.
- `AGENTS.md`, numbered-test and `athena_conformance` rules.
- `apps/common/navigation.hpp`.
- `apps/conformance/main.cpp`.

The visual smoke uses the real Brave 159.1.101.67 capture from `000047_source_to_pixel`; it is decoded through Windows Imaging Component on Windows. Non-Windows smoke renders Athena and checks the mismatch model without claiming native window coverage.

## Inputs and environment

- Application: `athena_conformance`, compiled as C++20.
- `--root <repository>` identifies the source root without embedding absolute paths in the binary.
- The manifest contains cases `000001–000047`.
- Navigation repeat uses a 350 ms delay and a 90 ms interval.
- The visual case is `000047_source_to_pixel`, rendered through two package reads and compared with the pinned Brave capture.
- No external dependencies are used beyond Windows system libraries for the native window.

## Expected behavior

- `--list` prints every case in manifest order.
- `--case 000005` prints only the selected record; an unknown ID returns an error.
- Every case README exists and contains the required sections.
- Right and Left navigate between cases and wrap at the boundaries.
- A new direction applies immediately; no repeats occur before 350 ms; repeats then run every 90 ms, including multiple elapsed intervals in one update.
- `--smoke` prints `47 cases, README validation and held-key repeat: success` and exits with code 0.
- On Windows it creates a real hidden window, renders Athena/Brave/diff pixels, drives navigation and view changes, and closes automatically.
- `--case 000047 --view <athena|brave|diff> --ppm <path>` exports the selected RGB image without opening an interactive window.

## Pass criteria

The application passes on VS2019/2022/2026 and WSL GCC/Clang. No crashes, invalid reads, compiler warnings, or incorrect index transitions occur.

## Run

```sh
athena_conformance --root . --list
athena_conformance --root . --case 000005
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_conformance_smoke$' --output-on-failure
```

The interactive visual path and its controls are specified in `docs/conformance-application.md`. The application links `athena_implementation_bake_cpp11` for package/layout/paint/reference-renderer support.
