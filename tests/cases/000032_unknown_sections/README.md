# 000032 — Unknown sections and forward compatibility

## What is tested

C++11 and C++20 handling of unknown optional/required section IDs and feature bits, canonical writer validation, and loader behavior after header versus payload reads.

## References

- `athena.h`, section directory validation and feature bitmap rules.
- Test `000023_package_directory` and `000031_compatibility`.

A browser reference is not applicable because this test validates binary compatibility rather than rendering.

## Inputs and environment

- The same pinned golden package used by test `000031_compatibility`.
- A generated known DOM section and an unknown optional section with optional unknown flag bits.
- Required unknown sections/features and a future MINOR header variant.

## Expected behavior

- Unknown optional sections and optional feature bits do not prevent loading. Known sections remain directly accessible and the unknown optional bytes are not interpreted.
- Unknown required sections return `ATHENA_STATUS_UNSUPPORTED_SECTION` after the payload read.
- Unknown required features return `ATHENA_STATUS_NOT_COMPILED` after the header read; future MINOR returns `ATHENA_STATUS_UNSUPPORTED_FORMAT` after the header read.
- The C99 writer rejects unknown required sections before serialization. The golden package loads identically through the C++11 and C++20 consumers.
- The application prints `athena unknown sections smoke: success (C++11)` or `(C++20)` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017 for the C++11 consumer, VS2019/2022/2026 for both consumers, and WSL GCC/Clang for both consumers, including ASan/UBSan.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_unknown_sections_(cpp11|cpp20)_smoke$' --output-on-failure
```
