# 000014 — Inline vector, span, and fixed chunks

## What is tested

Stack-only `inplace_vector` storage and element lifetime, bounded non-owning `span` views, alignment preservation, move/copy/swap behavior, and `chunked_vector` operation with caller-provided directory and chunk buffers while reallocation is not compiled.

## References

- `athena.h`, SECTIONS 15–18.
- `AGENTS.md`, memory and data-layout rules.
- C++11 aligned storage, placement construction, and bounded-view semantics.
- Compile-time alignment specializations cover 1, 2, 4, 8, 16, 32, 64, and 128 bytes, including the VS2013 path.

A browser reference is not applicable because this test validates containers and memory ownership.

## Inputs and environment

- Inline arrays of scalar, over-aligned, and non-trivial objects.
- Full-capacity insertion and resize attempts.
- Mutable and read-only views, clamped subspans, empty vector views, and null views.
- Two externally owned three-element chunks and a two-entry external chunk directory.
- C++11 implementation with `ATHENA_REALLOCATION_ENABLED=0`.

## Expected behavior

- Inline insertion and resize never allocate; exceeding compile-time capacity returns `ATHENA_STATUS_OUT_OF_MEMORY` and preserves existing elements.
- Element alignment and constructor/destructor counts are preserved through copy, move, swap, resize, clear, and destruction.
- A span refers to caller-owned data without copying or taking ownership. Mutable-to-const view conversion and bounded first/last/subspan operations work.
- Empty views avoid null pointer arithmetic.
- Fixed chunks use caller storage in attachment order. `{chunk, element}` addressing, backward removal, clear, and release are valid.
- Chunk release never frees caller-owned storage; releasing the directory leaves its external capacity available until final release.
- The application prints `athena inplace/span smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang without warnings, allocations, leaks, double destruction, or invalid memory access.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_inplace_span_smoke$' --output-on-failure
```
