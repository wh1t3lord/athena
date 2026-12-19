# 000013 — Vector growth and generation handles

## What is tested

Resource-backed vector growth, relocation, ownership transfer, optional per-slot generations, external-to-owned storage transition, and non-trivial object lifetime management.

## References

- `athena.h`, SECTIONS 15–16.
- `AGENTS.md`, memory, containers, and generation-safe handle rules.
- `ATHENA_REALLOCATION_ENABLED=1` and `ATHENA_VECTOR_GENERATIONS_ENABLED=1`.

A browser reference is not applicable because this test validates containers.

## Inputs and environment

- A system upstream resource.
- Repeated insertions and resize operations that force reallocation.
- Generation handles to retained and removed elements.
- External storage that later grows into owned storage.
- Non-trivial objects with an alive counter.

## Expected behavior

- Runtime growth and generation tracking can be enabled explicitly.
- Reallocation preserves values and existing generation handles.
- Removing an element invalidates only its handle; retained handles remain valid.
- Swap transfers values and generation arrays safely.
- Disabling generations releases their storage; index-only validation remains available.
- Growth from external storage preserves the original buffer and switches to owned storage.
- Non-trivial objects are moved and destroyed correctly.
- Releasing every vector returns upstream `used_bytes` to zero.
- The application prints `athena growth vector smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang without warnings, leaks, double frees, or stale-handle acceptance.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_growth_vector_smoke$' --output-on-failure
```
