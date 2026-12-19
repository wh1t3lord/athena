# 000001 — C99 consumer + C++11 implementation

## What is tested

The base Athena C ABI: a C99 translation unit calls the implementation compiled as C++11. The test also covers version APIs, the runtime feature bitmap, UTF-8 validation, and the 64-byte binary header.

## References

- ISO/IEC 9899:1999 (C99), draft: https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1256.pdf
- `athena.h`, SECTIONS 03–08 and 10–12.
- `AGENTS.md`, language, UTF-8, and binary compatibility rules.

A browser reference is not applicable because this test does not render visuals.

## Inputs and environment

- Consumer: `c99_consumer.c`, compiled as C99.
- Implementation: `tests/support/implementation_cpp11.cpp`, compiled as C++11.
- C++ exceptions are disabled.
- No external dependencies are used.
- Non-ASCII UTF-8 data is specified by bytes to avoid depending on the source execution charset.

## Expected behavior

- Library version `0.0.1` and binary format `1.0.0` are returned.
- The default config passes validation.
- Enabling an unavailable compiled feature returns `ATHENA_STATUS_NOT_COMPILED`; disabling it restores a valid config.
- ASCII, empty input, and valid UTF-8 bytes are accepted; the overlong sequence `C0 80` is rejected.
- The default binary header passes validation; a damaged magic value returns `ATHENA_STATUS_BAD_MAGIC`.
- The application prints `athena C99 smoke: success` and exits with code 0.

## Pass criteria

Every `ATHENA_TEST_CHECK` succeeds on VS2013/2017/2019/2022/2026 and WSL GCC/Clang. Compiler warnings are errors through `/WX` and `-Werror`.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_c99_smoke$' --output-on-failure
```

Generated executables and object files remain under `build/<toolchain>`.
