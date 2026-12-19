# 000023 — Versioned package section directory

## What is tested

The fixed 24-byte section record layout, relative payload ranges, record versions, stride/count consistency, alignment, chunk counts, duplicate IDs, required/optional flags, and backward-compatible format MINOR handling.

## References

- `athena.h`, SECTIONS 07, 12, and 26.
- `AGENTS.md`, binary package versioning and linear data rules.
- `ATHENA_PACKAGE_LOADER_ENABLED=1`.

A browser reference is not applicable because this test validates the binary container rather than rendering.

## Inputs and environment

- An aligned payload containing one required DOM section and one optional user section.
- Valid offsets, two chunks, stride/count pairs, and a `MINOR=1` header.
- Malformed offsets, strides, sizes, versions, chunk counts, alignment, duplicates, and reserved fields.
- Unknown required and optional sections, compressed size limits, and external/runtime resource flags.

## Expected behavior

- The section record remains exactly 24 bytes. `reserved[0]` in the 64-byte header contains the directory byte size.
- Valid records are found by ID and expose direct views into the original payload without copying or pointer fixups.
- Forged section descriptors and malformed ranges return explicit format errors.
- Unknown required sections or feature bits are rejected; unknown optional sections do not prevent loading.
- Future format MINOR versions are rejected, while MINOR 0/1 headers use the same major format.
- External/self-contained and runtime-source flag combinations are validated.
- Empty payloads and zero-section directories are accepted.
- The application prints `athena package directory smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan, without out-of-bounds reads or writes.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_package_directory_smoke$' --output-on-failure
```
