# 000015 — Chunked vector growth and ownership

## What is tested

Resource-owned fixed-stride chunks, runtime growth policy, directory reallocation, compact chunk-local addressing, mixed owned/external buffers, non-trivial lifetime, and release of all owned memory.

## References

- `athena.h`, SECTIONS 15–18.
- `AGENTS.md`, chunked data, growth, and ownership rules.
- `ATHENA_REALLOCATION_ENABLED=1` with runtime growth enabled explicitly.

A browser reference is not applicable because this test validates containers and memory ownership.

## Inputs and environment

- A system memory resource and a four-element chunk stride.
- Eighteen append operations, followed by an external chunk attachment.
- Cross-chunk lookup, invalid indices, removal, clear, and move ownership transfer.
- Non-trivial objects with an independent alive counter.

## Expected behavior

- Appending before runtime growth is enabled returns `ATHENA_STATUS_OUT_OF_MEMORY`.
- New chunks and the directory are allocated only through the configured resource after growth is enabled.
- Each chunk has a fixed stride. The directory can relocate without moving any element buffer.
- `{uint16_t chunk, uint16_t element}` addresses retrieve the expected value; invalid addresses return null instead of accessing memory.
- `chunk_allocation_count` includes owned chunks only. External chunks remain caller-owned.
- `release_chunks` destroys elements and releases owned chunks but retains the directory allocation for reuse. Final `release` returns upstream usage to zero.
- Move transfer preserves chunk ownership and destroys each non-trivial element exactly once.
- The application prints `athena chunked vector smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang without warnings, leaks, double frees, invalid reads, or stale ownership.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_chunked_vector_smoke$' --output-on-failure
```
