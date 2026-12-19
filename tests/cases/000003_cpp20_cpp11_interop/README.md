# 000003 — C++20 consumer + C++11 implementation

## What is tested

Integration of a C++20 application with a separately compiled C++11 implementation. The test focuses on `char8_t`, `std::u8string`, Unicode literals, and `ATHENA_TEXT_VIEW`.

## References

- ISO/IEC 14882:2020 (C++20).
- `char8_t` proposal P0482R6: https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0482r6.html
- `athena.h`, SECTIONS 01, 06, and 09.

A browser reference is not applicable because this test validates bytes and ABI behavior rather than glyph rendering.

## Inputs and environment

- Consumer: `cpp20_consumer.cpp`, compiled as C++20.
- Implementation: `tests/support/implementation_cpp11.cpp`, compiled as C++11.
- The toolchain must support C++20; this target is not created for VS2013 or VS2017.
- Inputs include Unicode text, `std::u8string`, emoji `U+1F600`, and macro-created literal views.

## Expected behavior

- `char8_t*` and `std::u8string::data()` are accepted by the C++ adapters without copying.
- The explicit byte size is preserved.
- Valid UTF-8 sequences pass validation, including the four-byte emoji.
- The C++20 consumer links successfully with the C++11 implementation without STL types in the C ABI.
- The application prints `athena C++20 smoke: success (char8_t=1)` when `char8_t` is available and exits with code 0.

## Pass criteria

All checks succeed on VS2019/2022/2026 and WSL GCC/Clang without compiler warnings.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_cpp20_smoke$' --output-on-failure
```
