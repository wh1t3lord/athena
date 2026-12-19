# 000019 — Offset allocator model and fragmentation stress

## What is tested

A deterministic model comparison of allocation/free behavior, overlap prevention, contiguous free-space accounting, live-allocation limits, generation invalidation, and internal bin/neighbor invariants under fragmentation.

## References

- `athena.h`, SECTIONS 19–20.
- [OffsetAllocator PR #11 discussion and repro link](https://github.com/sebbbi/OffsetAllocator/pull/11).
- [OffsetAllocator PR #14 discussion](https://github.com/sebbbi/OffsetAllocator/pull/14).
- `AGENTS.md`, memory, bounded-state, and no-recursion rules.

A browser reference is not applicable because this test validates allocation correctness rather than rendering.

## Inputs and environment

- An 8192-byte logical address range, 32 live-allocation slots, and 65 metadata nodes.
- 4096 deterministic operations with 1–512-byte requests and a fixed xorshift32 seed.
- An independent stack model containing handles, sizes, and active flags for every live allocation.

## Expected behavior

- Live ranges never overlap, every offset/size pair is in bounds, and allocation size lookup returns the requested size.
- OOM is permitted only at the live-allocation limit or when no contiguous gap can satisfy the request. A suitable gap must not produce a false OOM.
- `free_bytes`, allocated bytes, peak bytes, active count, and operation counters match the model.
- The exact largest free region matches sorted model gaps after every operation.
- `validate()` confirms bin membership, mask/list consistency, neighbor links, coalescing, metadata accounting, and byte accounting after every operation.
- Final frees restore the entire range; releasing metadata returns upstream usage to zero.
- The application prints `athena offset allocator model smoke: success` and exits with code 0.

## Pass criteria

The model passes on VS2013/2017/2019/2022/2026 and WSL GCC/Clang. ASan/UBSan runs report no invalid access, leak, undefined behavior, or recovery.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_offset_allocator_model_smoke$' --output-on-failure
```
