# 000017 — Memory stress and independent contexts

## What is tested

Deterministic pool exhaustion/reuse, vector/model equivalence under mixed mutations, generation invalidation, fixed-buffer growth exhaustion, and independence of multiple memory-resource/container contexts. The full suite is also run under AddressSanitizer and UndefinedBehaviorSanitizer.

## References

- `athena.h`, SECTIONS 13–18.
- `AGENTS.md`, exception-free and no-global-state requirements.
- GCC/Clang AddressSanitizer and UndefinedBehaviorSanitizer documentation.

A browser reference is not applicable because this test validates memory behavior rather than rendering.

## Inputs and environment

- An eight-block pool driven to exhaustion, followed by 2048 deterministic allocate/free choices.
- A generation-enabled vector compared with a bounded stack model through 4096 mutations and periodic shrinking.
- A 512-byte upstream buffer that cannot satisfy all vector growth requests.
- Two independent system resources and vectors with different allocation peaks.
- Normal C++11 builds plus GCC and Clang Debug builds with `ATHENA_ENABLE_SANITIZERS=ON`.

## Expected behavior

- Pool exhaustion returns null without changing existing allocations. Every successful allocation is aligned and later reclaimed exactly once.
- Vector size and values match the stack model. Removed handles become invalid, counters advance, and upstream usage returns to zero.
- Fixed-buffer growth stops at the available budget. A failed append preserves the existing elements and peak size; reset releases the arena for reuse.
- Allocation, failure, and high-water statistics in one resource do not affect another resource.
- ASan/UBSan runs complete without invalid memory access, leaks, undefined-behavior reports, or sanitizer recovery.
- The application prints `athena memory stress smoke: success` and exits with code 0.

## Pass criteria

The case passes on VS2013/2017/2019/2022/2026 and WSL GCC/Clang. GCC and Clang sanitizer configurations pass all registered CTest cases, including the three C++20 applications.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_memory_stress_smoke$' --output-on-failure

cmake -S . -B build/gcc-asan -G Ninja \
  -DCMAKE_BUILD_TYPE=Debug -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++ \
  -DATHENA_ENABLE_SANITIZERS=ON
cmake --build build/gcc-asan --parallel 2
ASAN_OPTIONS=detect_leaks=1 UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1 \
  ctest --test-dir build/gcc-asan --output-on-failure
```

Use `clang`/`clang++` and `build/clang-asan` for the Clang configuration.
