# 001163 — VS2013-compatible PMR string

## What is tested

This case validates `athena::pmr::string`: inline short-string storage, explicit caller-resource growth, alias-safe mutations, copy/move/swap behavior, lookup and comparison, bounded failures, C++20 conveniences, and physical feature removal.

The implementation uses C++11 and supports VS2013. The API mirrors safe `std::pmr::string` operations while replacing throwing/allocation-failure paths with `athena_status_t`. The full storage, ownership, and compatibility contract is in [`docs/pmr-string.md`](../../../docs/pmr-string.md).

## Inputs

- [`pmr_string_smoke.cpp`](pmr_string_smoke.cpp) enables `ATHENA_STRING_ENABLED=1` and `ATHENA_REALLOCATION_ENABLED=1`, then runs the C++11 checks and, when available, C++20 differential checks.
- [`pmr_string_disabled_smoke.c`](pmr_string_disabled_smoke.c) compiles with the feature physically disabled and verifies that feature ID 37 is absent.
- No external input document, package, font, browser, or image is required. C++20 tests use the standard library's `std::pmr::string` only as an oracle on the test side.

The inline capacity is 15 bytes. Larger strings use contiguous storage with 32-bit size/capacity and a caller-owned memory resource. Runtime growth starts disabled and must be explicitly enabled per string.

## Expected behavior

- Default and short strings work without a resource or allocation. Embedded null characters work with explicit-length constructors and views.
- Self-append, self-insert, and self-replace preserve the expected contents. Large contiguous strings grow through their resource and release it on destruction.
- `assign`, `append` (including ranges), `insert`, `replace`, `erase`, `resize`, `reserve`, `shrink_to_fit`, `push_back`/`pop_back`, and `swap` perform their documented behavior.
- Positional compare, `find`/`rfind`, first/last-of and first/last-not-of, `substr`, `try_at`, `starts_with`, `ends_with`, and `contains` return expected values.
- Shrinking or clearing a heap string writes the trailing null into the active heap storage while retaining capacity.
- Failed growth returns `ATHENA_STATUS_OUT_OF_MEMORY` without changing the previous text. Invalid positions return `ATHENA_STATUS_INVALID_ARGUMENT` where applicable. `status()` exposes the result without exceptions.
- `system_memory_resource` finishes with zero used bytes. A fixed pool rejects an oversized append, preserves the string, and is safely reset after the string is destroyed.
- C++20 differential results match `std::pmr::string` for self-insert, self-replace, substring, append, prefix/suffix, and containment. UTF-8 bytes supplied as `char8_t` are preserved without conversion.
- The disabled build reports no `ATHENA_FEATURE_STRING`.

## Pass criteria

- The C++11 target completes all inline/resource/mutation/error checks.
- The C++20 target completes the same checks and the `std::pmr::string` differential checks.
- The disabled C target exits successfully only when feature 37 is absent.
- No test writes artifacts or modifies a binary golden. All output is a single success line per enabled executable.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_pmr_string_smoke athena_pmr_string_cpp20_smoke \
  athena_pmr_string_disabled_smoke

build/dev-zoom/Debug/athena_pmr_string_smoke.exe
build/dev-zoom/Debug/athena_pmr_string_cpp20_smoke.exe
build/dev-zoom/Debug/athena_pmr_string_disabled_smoke.exe
```

Use equivalent paths without `.exe` on non-Windows hosts. Offline Visual Studio solutions include the same C++11, C++20, and disabled projects with the feature switches present in the test source.
