# 000022 — GPU staging and fence lifecycle model

## What is tested

Bounded resident-page and staging-slot ownership, partial uploads, backpressure, per-slot fences, out-of-order completion, cancellation, generation validation, and page-sized range streaming. This is the backend-neutral lifecycle model; real GPU drivers are integrated in the backend stage.

## References

- `athena.h`, SECTIONS 24–25.
- `AGENTS.md`, GPU streaming, fences, and no-wait frame-loop rules.
- `ATHENA_GPU_STREAMING_ENABLED=1` and the GPU runtime flag.
- `upload_begin`, `next_packet`, and `submit` are producer-serialized for each request; cancellation and fence polling may run on other threads.

A browser reference is not applicable because this test validates the GPU resource lifecycle rather than document rendering.

## Inputs and environment

- One or two 64-byte resident pages, two 16-byte staging slots, and one fixed-layout caller buffer.
- A 40-byte upload requiring three packets, an 80-byte resource streamed as two pages, cancellation before and after submission, and fences completed out of order.

## Expected behavior

- A full resident set or staging ring returns `ATHENA_STATUS_BUSY` without growth or a wait.
- Each packet contains source offset, byte count, resident/staging slots, priority, and last-chunk state. The caller writes staging bytes and records the backend command before submitting its fence.
- Partial submissions reclaim only staging slots whose fences completed. The final packet can proceed after the corresponding fence, while the resident page remains pending until its last required fence.
- Cancellation with no staged bytes recycles immediately. With staged data, the caller stops writing and calls `submit`, which returns `ATHENA_STATUS_CANCELLED` and marks staging for fence reclaim without representing a GPU command. Cancellation after submission preserves metadata until the required fence completes.
- Ready pages expose resource ID, resident slot, offset, byte count, generation, and hints. Release invalidates old handles and allows safe slot reuse.
- Large resources use page-sized range steps. BUSY leaves range progress unchanged.
- Peak staging usage never exceeds the configured ring, and final ownership counters return to their initial state.
- The application prints `athena GPU stream smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. No operation performs a synchronous GPU wait or allocates beyond the supplied block.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_gpu_stream_smoke$' --output-on-failure
```
