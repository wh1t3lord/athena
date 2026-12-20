# 000010 — Fixed and pool memory resources

## What is tested

Non-growing memory resources: fixed and temporary buffers, block pool, callback and system allocators, statistics, alignment, OOM behavior, reuse, and the compile-time reallocation guard.

## References

- `athena.h`, SECTIONS 13–14.
- `AGENTS.md`, memory, alignment, and no-global-state rules.
- `ATHENA_REALLOCATION_ENABLED=0` and `ATHENA_OFFSET_ALLOCATOR_ENABLED=0`.

A browser reference is not applicable because this test validates memory management rather than rendering.

## Inputs and environment

- A 256-byte aligned buffer.
- A fixed buffer and a temporary buffer.
- Eight 32-byte pool blocks with 32-byte alignment.
- Callback and system allocators.
- A monotonic resource built with reallocation physically disabled.

## Expected behavior

- Allocations satisfy 16/32/64-byte alignment requirements.
- `used_bytes` and `peak_bytes` reflect successful allocations; reset preserves the high-water mark and clears current usage.
- Exhausted buffers return null and increment failure counters.
- Pool exhaustion returns null; valid deallocations restore free blocks and permit reuse.
- Callback allocation/deallocation is forwarded once and statistics return to zero after release.
- System allocation is aligned and released correctly.
- Enabling growth when it is not compiled returns `ATHENA_STATUS_NOT_COMPILED`; further allocation fails without growing.
- Offset allocator initialization and allocation also return `ATHENA_STATUS_NOT_COMPILED` when that feature is absent, and its metadata size helper returns zero.
- CPU and GPU streaming feature validation, layout computation, stream initialization, and adaptive-policy initialization return `ATHENA_STATUS_NOT_COMPILED` when their compile-time support is absent.
- Package-loader feature validation and `athena_package_load` return `ATHENA_STATUS_NOT_COMPILED` when binary loading support is absent.
- Baker feature validation, measurement, writing, and content ID generation return `ATHENA_STATUS_NOT_COMPILED` or zero when deterministic baking support is absent.
- Document lookup and navigation return zero, and document-source views return `ATHENA_STATUS_NOT_COMPILED`, when package loading is absent.
- Resource index/content lookup returns zero; resource data, dependency views, and external reads return `ATHENA_STATUS_NOT_COMPILED` when package loading is absent.
- Semantic feature validation and `athena_semantic_open` return `ATHENA_STATUS_NOT_COMPILED` when semantic support is absent. Semantic stream layout/open also return `ATHENA_STATUS_NOT_COMPILED` when their support is absent.
- Layout open returns `ATHENA_STATUS_NOT_COMPILED`; box/text/glyph lookup returns zero or `ATHENA_STATUS_NOT_COMPILED` when basic layout support is absent.
- Paint open returns `ATHENA_STATUS_NOT_COMPILED`; command/batch/clip/glyph lookup returns zero or `ATHENA_STATUS_NOT_COMPILED` when display-list support is absent.
- Render context layout/initialization, drawing, readback, target release, and context release return `ATHENA_STATUS_NOT_COMPILED` when reference and D3D11 backends are absent. Backend-independent target initialization still validates the caller RGBA8 buffer.
- The application prints `athena fixed memory smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang without warnings, invalid writes, double frees, or leaks.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_fixed_memory_smoke$' --output-on-failure
```
