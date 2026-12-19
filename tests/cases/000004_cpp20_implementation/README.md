# 000004 — Athena implementation as C++20

## What is tested

The second supported integration mode: a user defines `ATHENA_IMPLEMENTATION` and compiles the entire implementation directly as C++20.

## References

- ISO/IEC 14882:2020 (C++20).
- `char8_t` proposal P0482R6: https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0482r6.html
- `athena.h`, SECTIONS 01 and 09–12.
- Test `000003_cpp20_cpp11_interop`, which describes the shared UTF-8 expectations.

## Inputs and environment

- Implementation: `tests/support/implementation_cpp20.cpp`.
- The consumer is reused from `000003_cpp20_cpp11_interop` to avoid duplicating behavior checks.
- Implementation and consumer are compiled as C++20 and linked together.
- The toolchain must support C++20.

## Expected behavior

- The C++11-compatible implementation compiles unchanged as C++20.
- `char8_t` adapters and `ATHENA_TEXT_VIEW` compile without conversion through `std::string`.
- All UTF-8 checks pass.
- The application prints success and exits with code 0.

## Pass criteria

The test passes on VS2019/2022/2026 and WSL GCC/Clang without warnings. No duplicate symbols are produced: the implementation exists in exactly one translation unit.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_cpp20_single_smoke$' --output-on-failure
```
