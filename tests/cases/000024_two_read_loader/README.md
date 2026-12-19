# 000024 — Two-read binary package loader

## What is tested

The instrumented header-plus-payload loading path: exactly two callback reads into a fixed header and the final aligned caller buffer, direct section views, short-read detection, and early validation failures.

## References

- `athena.h`, SECTIONS 07, 08, 26, and 27.
- `AGENTS.md`, two-read and aligned-memory contracts.
- `ATHENA_PACKAGE_LOADER_ENABLED=1` and `ATHENA_PACKAGE_RUNTIME_READ`.

A browser reference is not applicable because this test validates binary loading rather than rendering.

## Inputs and environment

- An instrumented callback that counts calls and can cap each read size.
- A valid 64-byte header and a 32-byte payload with one section directory record.
- Disabled runtime loading, truncated header, truncated payload, insufficient destination memory, unaligned destination, bad magic, and required/optional unknown sections.

## Expected behavior

- A valid package performs exactly two reads: the fixed header and the complete payload. The returned payload pointer is the caller's original buffer.
- A short header produces `ATHENA_STATUS_IO_ERROR` after one read; a short payload produces it after two.
- Insufficient memory or misalignment stops before the payload read. Invalid headers stop before payload I/O.
- Optional unknown sections load normally; required unknown sections return `ATHENA_STATUS_UNSUPPORTED_SECTION`.
- The package and instrumented reader agree on the actual read-call count. No temporary payload copy, parser, DOM construction, or pointer fixup occurs.
- The application prints `athena package loader smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan, without invalid reads, writes, or additional read calls.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_package_loader_smoke$' --output-on-failure
```
