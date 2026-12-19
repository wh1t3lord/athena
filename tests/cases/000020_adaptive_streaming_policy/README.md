# 000020 — Adaptive memory and streaming policy

## What is tested

The C99 adaptive-memory policy: fixed, growth, and adaptive modes; sustained hysteresis; bounded capacity growth; large/sequential streaming bypass; pinned/in-flight admission; and independent CPU/GPU compile/runtime controls.

## References

- `athena.h`, SECTIONS 04, 05, 08, and 21.
- `AGENTS.md`, adaptive memory, streaming, and no-global-state rules.
- `ATHENA_STREAMING_POLICY_ENABLED`, `ATHENA_CPU_STREAMING_ENABLED`, and `ATHENA_GPU_STREAMING_ENABLED`.

A browser reference is not applicable because this test validates memory policy rather than document rendering.

## Inputs and environment

- A caller-owned policy with a 1000-byte budget and a 100-byte pinned reserve.
- Fixed-size four-sample windows, two-sample sustained thresholds, EMA occupancy, and 25% capped headroom.
- Single spikes, alternating high/low occupancy, warmup sequences, steady-state admission, oversized requests, and pinned pressure.
- Independent CPU and GPU policy domains with explicit runtime flags.

## Expected behavior

- Fixed mode selects resident or stream actions without increasing target capacity.
- Growth mode raises capacity only to the required bounded size and rejects allocations beyond the regular budget when streaming is disabled.
- Adaptive mode waits for warmup and sustained high occupancy. One spike or alternating occupancy does not trigger growth.
- Sustained pressure can approve one capped growth decision; subsequent steady-state admissions do not grow again. Sustained low occupancy clears pressure without capacity flapping.
- Large/sequential requests select bounded streaming with the configured chunk size when enabled. Disabled streaming produces an explicit OOM rejection instead of unbounded growth.
- Pinned and in-flight requests use their reserved budget and are never evicted. Exhausting that reserve produces OOM.
- CPU and GPU runtime flags are independent and domain-checked. State, EMA, high-water marks, and counters belong to each policy instance.
- The application prints `athena streaming policy smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang. Case `000010` also confirms disabled streaming features are rejected during configuration and policy initialization.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_streaming_policy_smoke$' --output-on-failure
```
