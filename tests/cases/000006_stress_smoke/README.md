# 000006 — `athena_stress` deterministic smoke

## What is tested

Three execution modes of the C++20 stress application: a pure render thread, separate simulation/render threads using a bounded SPSC queue, and a task system with two workers.

## References

- `apps/common/workload.hpp`.
- `apps/stress/main.cpp`.
- `AGENTS.md`, threading and application verification rules.

A browser reference is not applicable because deterministic workload results are compared instead of images.

## Inputs and environment

- 16 frames and 64 tasks per frame.
- The same deterministic `workload_value(frame, task)` is used by every mode.
- The simulation/render queue contains four reusable frame packets with acquire/release publication.
- The task system uses two real `std::thread` workers and a unique output slot for each task.
- Frame and task arguments are validated without exception-based parsing.

## Expected behavior

- Every mode executes the same operation and frame counts.
- Every mode produces the same checksum as the single-thread baseline.
- A checksum mismatch fails the test.
- The application joins all threads and does not hang when the queue is full.
- `--frames`, `--tasks`, and `--mode` allow individual scenarios.
- The application prints `deterministic modes: success` and exits with code 0.

## Pass criteria

Repeated runs produce the same checksum. VS2019/2022/2026 and WSL GCC/Clang pass without crashes, data-race symptoms, warnings, or thread leaks.

## Run

```sh
athena_stress --smoke
athena_stress --frames 32 --tasks 64 --mode simulation-render
athena_stress --frames 32 --tasks 64 --mode tasks
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_stress_smoke$' --output-on-failure
```

Actual Athena rendering is added at the corresponding backend stage; this smoke test verifies the execution architecture and determinism.
