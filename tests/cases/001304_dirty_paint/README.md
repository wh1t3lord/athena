# 001304 — Bounded dirty regions and incremental repainting

## What is tested

This case verifies damage calculation between immutable transition frames, merged `uint16_t` rectangles, bounded incremental reference and D3D11 repainting, clip intersection, exact full-frame output, no-op updates, null-previous full redraw, malformed overlap rejection, runtime/compile switches, and independent multithreaded snapshot computation.

It reuses the real transition package and Brave frame from `001303_css3_transitions`; only the changed 80×80 background is repainted. The static green sibling must remain byte-identical outside that region.

## Inputs

- [`transitions.html`](input/transitions.html), [`transitions.css`](input/transitions.css), and [`transitions.athbake`](input/transitions.athbake) — the same reviewed source fixture as `001303`.
- `tests/cases/001303_css3_transitions/golden/transitions-v1.athb` — linked package, 7,936 bytes, FNV-1a `0xA275856C`, loaded in two sequential reads.
- [`damage-0250.rgba`](golden/damage-0250.rgba) — incremental output, expected to equal the full 250 ms frame and real Brave PNG byte-for-byte.
- [`damage-v1.json`](golden/damage-v1.json) and [`damage-manifest.txt`](golden/damage-manifest.txt) — executable evidence.

## Expected behavior

The damage between 0 ms and 250 ms is exactly `(100,100,80,80)`, 6,400 pixels and one region. Incremental clearing and painting produce two draw calls: the region clear and the changed solid command. The unrelated static draw is skipped. Output exactly matches a full frame and Brave at 640×480, DPR 1, with **0 differing pixels / 307,200**.

An unchanged frame produces zero regions and zero draw calls. A null previous frame produces one full-viewport region. Overlapping caller-provided regions are rejected. Compile-disabled APIs return `NOT_COMPILED`; runtime disabling returns `UNSUPPORTED_FEATURE`. Four C++20 workers complete 64 independent snapshot/damage computations without shared mutable state.

## Pass criteria

- Damage bounds, counts and repainted-pixel statistics match the values above.
- Reference and D3D11 incremental output is byte-identical to the full frame and Brave.
- No-op, full-redraw, overlap and runtime/compile-disable behavior match the contract.
- Every threaded computation returns the same damage or no-op result without data races.

## Run

```bat
py -3 tools/damage_evidence.py --smoke build/vs26/Debug/athena_damage_smoke.exe --disabled-smoke build/vs26/Debug/athena_damage_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_damage_d3d11_smoke.exe --threads-smoke build/vs26/Debug/athena_damage_threads_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_damage" --output-on-failure
```

Complex command coverage and complete damage tracking for arbitrary scene changes remain subsequent work. See [`docs/dirty-paint.md`](../../../docs/dirty-paint.md).
