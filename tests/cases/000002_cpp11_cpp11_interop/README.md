# 000002 — C++11 consumer + C++11 implementation

## What is tested

C++11 literal adapters, explicit-size UTF-8 views, and binary compatibility errors. Both the consumer and implementation are compiled as C++11.

## References

- ISO/IEC 14882:2011 (C++11).
- `athena.h`, SECTIONS 06–12.
- `AGENTS.md`, UTF-8 and binary versioning rules.

A browser reference is not applicable because this test validates API behavior rather than rendering.

## Inputs and environment

- Consumer: `cpp11_consumer.cpp`.
- Implementation: `tests/support/implementation_cpp11.cpp`.
- Inputs include ASCII literals, an embedded null, a UTF-8 surrogate sequence, and a truncated four-byte sequence.
- MSVC v120 uses ordinary literals only for ASCII because it does not support `u8` literals.

## Expected behavior

- `ATHENA_TEXT_VIEW("Athena")` contains six bytes and equals the null-terminated view.
- An embedded null is preserved in an explicit-size view and remains valid UTF-8.
- Surrogate sequence `ED A0 80` and the truncated sequence are rejected.
- The default header is accepted.
- A newer major version and serialization ABI are rejected with their respective status codes.
- A newer minor version without required features is compatible.
- A required feature missing from the runtime returns `ATHENA_STATUS_NOT_COMPILED`.
- Invalid alignment `3` is rejected.
- The application prints `athena C++11 smoke: success` and exits with code 0.

## Pass criteria

All checks succeed on VS2013/2017/2019/2022/2026 and WSL GCC/Clang without compiler warnings.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_cpp11_smoke$' --output-on-failure
```
