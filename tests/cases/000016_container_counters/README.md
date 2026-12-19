# 000016 — Container counters and high-water statistics

## What is tested

Opt-in per-container invalidation and peak-size counters, always-available relocation counts, counter transfer through move/swap, reset/disable behavior, chunk-directory statistics, and resource allocation/high-water snapshots.

## References

- `athena.h`, SECTIONS 13–18.
- `ATHENA_CONTAINER_COUNTERS_ENABLED=1` and runtime `enable_counters`.
- `AGENTS.md`, ownership and no-global-state rules.

A browser reference is not applicable because this test validates diagnostics and ownership.

## Inputs and environment

- A resource-backed vector with growth and generation handles enabled.
- Pop, shrink, growth, clear, reset, disable/re-enable, move, and swap operations.
- External fixed vector storage and a chunked vector with three directory entries.
- A four-block pool driven to exhaustion and then reset.

## Expected behavior

- Runtime counters start disabled. Enabling them does not allocate memory.
- `peak_size` records the largest enabled vector size. Pop, shrink, and clear add the number of removed elements to `invalidations` with saturating arithmetic.
- Relocation counts remain available independently of optional invalidation tracking.
- Disabling tracking hides optional values and preserves history for re-enable. Reset starts a new statistics epoch without reallocating storage.
- Move and swap transfer counters with container ownership; the moved-from container is empty and disabled.
- Chunk-directory counters measure directory entries. `release_chunks` invalidates those entries while preserving their peak for inspection.
- Resource statistics track allocation/deallocation/failure counts and preserve peak bytes across reset.
- All owned allocations are released; the application prints `athena container counters smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang. Case `000012` additionally confirms that enabling counters without the compile-time feature returns `ATHENA_STATUS_NOT_COMPILED`.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_container_counters_smoke$' --output-on-failure
```
