# 000021 — Bounded CPU streaming and double-buffered scratch

## What is tested

Fixed-layout caller memory, bounded request/payload slots, priority-ordered I/O pumping, chunked large-resource ranges, generation-checked cancellation, a real in-flight cancellation race, failed reads, and double-buffered scratch ownership.

## References

- `athena.h`, SECTIONS 22–23.
- `AGENTS.md`, streaming, bounded memory, and threading rules.
- `ATHENA_CPU_STREAMING_ENABLED=1` and the CPU runtime flag.

A browser reference is not applicable because this test validates streaming primitives rather than document rendering.

## Inputs and environment

- One 16-byte-aligned caller buffer containing the state, two 64-byte payload slots, and two 32-byte scratch buffers.
- A callback with deterministic byte fills, an intentional read error, and a blocking test resource controlled by a worker thread.
- Three 64-byte chunks of one 192-byte resource, pending cancellation, in-flight cancellation, and release/reuse cycles.

## Expected behavior

- Initialization computes the exact fixed layout and validates alignment. No operation allocates or grows the block.
- A full payload queue returns `ATHENA_STATUS_BUSY` and leaves range progress unchanged.
- The pump honors priority and reports progress. Ready data retains its resource ID, offset, size, and bytes.
- Payload views remain valid until `release_request`; released generations are rejected.
- Pending cancellation recycles safely. In-flight cancellation is reported immediately but recycles only after the callback exits, so an active read cannot be overwritten.
- A failed read returns `ATHENA_STATUS_IO_ERROR` and can be discarded without leaking a slot.
- Scratch supports one writer and one reader on separate buffers. A buffer cannot be overwritten while its reader is active, and publication alternates indices.
- The application prints `athena CPU stream smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. The worker thread is joined before stream release, and no slot or metadata remains owned at the end.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_cpu_stream_smoke$' --output-on-failure
```
