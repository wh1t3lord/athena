# 000025 — Deterministic C99 package writer

## What is tested

Canonical serialization into caller-owned memory: sorted section records, relative offsets, alignment padding, deterministic content IDs, exact output sizing, and a complete writer-to-two-read-loader round trip.

## References

- `athena.h`, SECTIONS 07A, 08, and 28.
- `ATHENA_BAKER_ENABLED=1` and `ATHENA_BAKE_RUNTIME_WRITE`.
- `ATHENA_PACKAGE_LOADER_ENABLED=1` and test `000024_two_read_loader`.

A browser reference is not applicable because this test validates deterministic binary packaging rather than rendering.

## Inputs and environment

- Three ordered sections: required chunked DOM bytes, an optional source manifest record, and an empty optional source-map section.
- Two independent aligned 512-byte output buffers.
- Invalid ordering, duplicate IDs, missing data, nonzero input offsets, invalid strides/alignment/flags, undersized output, and an uninitialized plan.

## Expected behavior

- The three sections occupy a 128-byte aligned payload after a 64-byte header; the complete file is 192 bytes.
- Two measurements and writes produce identical plans and byte-identical files. All alignment padding is zero.
- The loader reads the generated file with exactly two callbacks and returns direct views of the original caller buffer.
- Invalid inputs fail before output is written. Empty packages have a 64-byte header and no payload.
- The application prints `athena deterministic bake smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan, without allocations inside the writer, out-of-bounds accesses, or nondeterministic bytes.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_bake_writer_smoke$' --output-on-failure
```
