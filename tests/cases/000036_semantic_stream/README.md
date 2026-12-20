# 000036 — Bounded semantic chunk streaming

## What is tested

C99/C++11/C++20 loading of an external semantic package and its ATCH sidecar, fixed-layout session memory, nonblocking acquire/prefetch/pump/release, priority ordering, LRU eviction, leases, read-ahead, sequential ranges, failed reads, in-flight cancellation, stale generations, and independent sessions.

## References

- `athena.h`, sections 07C and 30, and feature bit 26.
- `docs/semantic-streaming.md` for format, threading, residency, and error contracts.
- `golden/stream-v1.athb` and `golden/stream-v1.athb.chunks` with their hashes in `golden/manifest.txt`.
- Test `000034_semantic_image` for the equivalent inline data used in comparisons.

A browser reference is not applicable because this test validates bounded binary I/O and residency rather than rendering.

## Inputs and environment

- A 1,024-byte main package and 1,886-byte sidecar with 15 chunks, produced using `--semantic-stream --chunk-bytes 256`.
- The equivalent 2,624-byte inline package with 34 DOM nodes and 305 actual string-pool bytes.
- Caller-owned 64-byte-aligned package buffers and 16-byte-aligned session memory sized by `athena_semantic_stream_layout`.
- Instrumented callbacks that record order, reject short reads, fail selected chunks, and cancel an active read from inside the I/O callback.

## Expected behavior

- Main-package loading takes exactly two reads. Sidecar I/O happens only through explicit `athena_semantic_stream_pump_io` calls on the chosen thread.
- Acquire returns `PENDING` before I/O and `SUCCESS` with a direct chunk view after publication. A high-priority later chunk completes before lower-priority earlier requests.
- Four resident chunks can be leased simultaneously. Leased entries cannot be evicted or cancelled; released entries are eligible for bounded LRU eviction.
- Read-ahead queues the following chunk within the configured slot budget. Hits do not repeat I/O.
- An 816-byte DOM range crosses four chunks and matches inline bytes. A 305-byte string range crosses two raw chunks, excludes alignment padding, and matches inline bytes exactly.
- An active range rejects another `range_start` with `BUSY`. Its current view must be released before `range_next`; `END_OF_STREAM` follows the final release.
- Failed and truncated reads return `ATHENA_STATUS_IO_ERROR` and permit a clean retry. In-flight cancellation does not publish the overwritten marker bytes. Reused slots have a different generation.
- Two sessions have independent payload addresses and callback counters. Runtime-disabled streaming returns `ATHENA_STATUS_INVALID_STATE` until explicitly enabled.
- Invalid sidecar size and corrupted chunk offsets are rejected. External section views return `ATHENA_STATUS_UNSUPPORTED_FEATURE` instead of a payload pointer.
- The test prints `athena semantic stream C99 smoke: success` or `athena semantic stream smoke: success (C++11/C++20)`.

## Pass criteria

All assertions pass on VS2013/2017 for C99/C++11, VS2019/2022/2026 and WSL GCC/Clang for C99/C++11/C++20, including ASan/UBSan. Memory remains bounded by the caller-provided layout, and every session is drained before release.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_stream_(smoke|cpp11_smoke|cpp20_smoke)$' --output-on-failure
```
