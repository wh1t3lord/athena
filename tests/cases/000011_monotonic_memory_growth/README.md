# 000011 — Monotonic buffer growth

## What is tested

Monotonic allocation from an initial buffer and an upstream system allocator, runtime growth enable/disable, additional chunks, alignment, failure behavior, reset, and release of owned chunks.

## References

- `athena.h`, SECTIONS 13–14.
- `AGENTS.md`, memory and compile-time/runtime reallocation rules.
- `ATHENA_REALLOCATION_ENABLED=1`.

A browser reference is not applicable because this test validates allocation behavior.

## Inputs and environment

- A 64-byte aligned initial buffer.
- A callback-counted system upstream resource.
- `ATHENA_REALLOCATION_ENABLED=1` is set in `tests/support/implementation_realloc_cpp11.cpp`.
- Allocations of 32, 64, 128, and 256 bytes with 16/32/64-byte alignment.

## Expected behavior

- Runtime growth starts disabled and can be enabled explicitly.
- The first allocation uses the initial chunk; subsequent allocations create chunks two and three.
- New allocations satisfy alignment requirements and update peak usage.
- Disabling runtime growth prevents a later large allocation and returns null.
- Reset releases every owned upstream chunk, restores the initial chunk, and clears current usage.
- Upstream allocation and deallocation counts match after reset.
- The application prints `athena monotonic memory smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang without warnings, leaks, invalid writes, or duplicate releases.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_monotonic_memory_smoke$' --output-on-failure
```
