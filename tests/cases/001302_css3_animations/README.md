# 001302 — CSS Animations Level 1 timelines and baked frames

## What is tested

This case verifies `@keyframes`, animation longhands and shorthand, linear/named/custom Bézier timing, steps, per-keyframe timing, positive/negative delay, directions, finite/infinite iterations, fill modes, paused state, caller playback, and exact-time paint variants. The interpolated property is solid `background-color`.

Feature 113 and `ATHENA_ANIMATIONS1_ENABLED` have independent compile-time and runtime switches. Sections 126–136 store timelines, keyframes, variant descriptors/directories, and precomputed layout/paint arrays.

## Inputs

- [`animations.html`](input/animations.html), [`animations.css`](input/animations.css), and [`animations.athbake`](input/animations.athbake) — 12 animated elements.
- [`browser-animations.json`](golden/browser-animations.json) and six `browser-animations-*.png` files — Brave 159.1.101.68 at 640×480, DPR 1, using deterministic Web Animations `currentTime` values.
- [`animations-v1.athb`](golden/animations-v1.athb), six `animations-*.rgba` files, [`animations-v1.json`](golden/animations-v1.json), and [`animations-manifest.txt`](golden/animations-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

The six times are 0, 250, 500, 750, 1000, and 1250 ms. All 72 node/time colors match Brave. Negative delay starts partway through an iteration; backwards fill applies before the delay; reverse and alternate direction use the correct iteration parity; infinite animations wrap; no-fill returns the initial green outside the active interval; paused CSS animation remains at its initial frame.

The package has **21,696 bytes**, 41 sections, 12 timeline records, 24 keyframes, six variants, and FNV-1a `0xC743FBCE`. Every frame has 12 commands/batches/draw calls. Loading takes two sequential reads. Brave and Athena have **0 differing pixels / 1,843,200** across all six frames. D3D11 and reference RGBA/statistics match exactly.

## Pass criteria

- Timeline/keyframe/variant records and all 72 samples match the expected values.
- Caller playback advances, pauses, and restarts without a global clock; a missing time returns `PROFILE_MISMATCH`.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed flags are rejected.
- Repeated, reversed-source-order, and CRLF bakes are byte-identical; both invalid manifests are rejected.
- Every exact-time frame matches its committed RGBA, Brave PNG, and D3D11 output.

## Run

```bat
py -3 tools/animations1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_animations_smoke.exe --disabled-smoke build/vs26/Debug/athena_animations_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_animations_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_animations" --output-on-failure
```

One animation per element and explicit 0%/100% endpoints are required. Multiple animations per element, implicit endpoints, transform animation, transitions, and complete CSS Animations Level 1 remain subsequent work. See [`docs/css-animations-1.md`](../../../docs/css-animations-1.md).
