# 000012 — Vector with fixed external storage

## What is tested

Move-only `athena::vector<T>` with external storage, 16-bit size/capacity, OOM behavior, placement construction/destruction, resize, move, swap, and disabled growth/generation features.

## References

- `athena.h`, SECTIONS 15–16.
- `AGENTS.md`, memory, containers, and no-global-state rules.
- `ATHENA_REALLOCATION_ENABLED=0` and `ATHENA_VECTOR_GENERATIONS_ENABLED=0`.

A browser reference is not applicable because this test validates containers.

## Inputs and environment

- External arrays for four 16-bit elements and two non-trivial objects.
- Five insertion attempts into a four-element vector.
- Non-trivial object lifetime counter.
- Move and swap operations.
- Reallocation and generation features are physically disabled.

## Expected behavior

- Four insertions succeed; the fifth returns `ATHENA_STATUS_OUT_OF_MEMORY` without relocation.
- Existing values and external pointer identity are preserved.
- Resize and pop destroy the correct elements and permit subsequent insertion.
- Non-trivial destructors run exactly once per destroyed object.
- Move transfers the vector without copying or freeing external storage.
- Swap exchanges contents and ownership metadata.
- Enabling growth or generations returns `ATHENA_STATUS_NOT_COMPILED`.
- The application prints `athena fixed vector smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang without warnings, leaks, invalid frees, or duplicate destructor calls.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_fixed_vector_smoke$' --output-on-failure
```
