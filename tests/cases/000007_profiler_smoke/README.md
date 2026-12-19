# 000007 — `athena_profiler` integrated overlay smoke

## What is tested

Bounded profiling history, average FPS, GPU percentiles, heavy-document counters, and generation of a CPU/GPU overlay directly in the application's output.

## References

- `apps/common/profiling.hpp`.
- `apps/profiler/main.cpp`.
- `AGENTS.md`, profiling and no-global-state rules.

A browser reference is not applicable because this test checks telemetry and overlay behavior rather than rendering correctness.

## Inputs and environment

- Heavy-document model: 24,000 nodes, 96,000 attributes, 72,000 declarations, and 4,001 selectors by default.
- Eight deterministic profile samples.
- Bounded history of 64 samples with ring overwrite.
- CPU/GPU samples are synthetic at this stage and must be labeled `simulated`.

## Expected behavior

- The history contains the required number of samples; average FPS and GPU p95 are computed.
- The overlay includes FPS, CPU/GPU milliseconds, nodes, draw calls, and batches.
- The GPU section contains a MainUI bar; the CPU section contains DOM, Style, Layout, and Paint bars.
- Output explicitly includes `CPU(simulated)` and `GPU(simulated)`, so synthetic data is not presented as hardware measurement.
- The application prints `synthetic history and integrated overlay: success` and exits with code 0.

## Pass criteria

VS2019/2022/2026 and WSL GCC/Clang pass. Empty history is handled correctly, overlay labels are present, and no crashes or compiler warnings occur.

## Run

```sh
athena_profiler --smoke
athena_profiler --frames 16 --nodes 100000
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_profiler_smoke$' --output-on-failure
```

GPU timestamp queries, Tracy transport, and the graphical timeline arrive with the profiling/backend stage. This test validates the in-app data and display foundation.
