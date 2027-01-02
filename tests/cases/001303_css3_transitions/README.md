# 001303 — CSS Transitions Level 1 interpolation and event variants

## What is tested

This case verifies solid `background-color` interpolation, transition longhands/shorthand, duration, negative and positive delay, `ease-in-out`, immediate cancellation, restart, caller playback, and exact-time layout/paint variants. A static sibling verifies that unrelated painting does not change.

Feature 114 and `ATHENA_TRANSITIONS1_ENABLED` are independent of Animations1. Sections 137–147 store the transition, sorted events, variant descriptors/directories, and precomputed frames.

## Inputs

- [`transitions.html`](input/transitions.html), [`transitions.css`](input/transitions.css), and [`transitions.athbake`](input/transitions.athbake) — one target, one static sibling, and start/cancel/restart events.
- [`browser-transitions.json`](golden/browser-transitions.json) and seven `browser-transitions-*.png` files — Brave 159.1.101.68 at 640×480, DPR 1, using real `CSS.forcePseudoState` and `CSSTransition.currentTime`.
- [`transitions-v1.athb`](golden/transitions-v1.athb), seven `transitions-*.rgba` files, [`transitions-v1.json`](golden/transitions-v1.json), and [`transitions-manifest.txt`](golden/transitions-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

The transition is `background-color 1s ease-in-out` with `transition-delay: -250ms`. Events are start at 0 ms, immediate cancellation through `transition-property: none` at 500 ms, and restart at 750 ms. Frames at 0, 250, 500, 750, 1000, 1250, and 1750 ms match the expected red/blue interpolation and completion. Restart uses the current value at its event; the static sibling stays green. Positive-delay before/after thresholds are checked directly through `athena_transition_resolve()`.

The package has **7,936 bytes**, 41 sections, one transition, three events, seven variants, and FNV-1a `0xA275856C`. Each frame has two commands/batches/draw calls. Loading takes two sequential reads. Brave and Athena have **0 differing pixels / 2,150,400** across all seven frames. D3D11 and reference output match exactly.

## Pass criteria

- Transition/event/variant records, arbitrary-time samples, and serialized command colors match.
- Cancellation and restart flags and event indices are correct; a missing time returns `PROFILE_MISMATCH`.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed reserved fields are rejected.
- `ATHENA_ANIMATIONS1_ENABLED=0` still resolves and renders the same transition package.
- Repeated, reversed-source-order, and CRLF bakes are byte-identical; both invalid manifests are rejected.
- Every exact-time frame matches its committed RGBA, Brave PNG, and D3D11 output.

## Run

```bat
py -3 tools/transitions1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_transitions_smoke.exe --disabled-smoke build/vs26/Debug/athena_transitions_disabled_smoke.exe --no-animations-smoke build/vs26/Debug/athena_transitions_no_animations_smoke.exe --d3d-smoke build/vs26/Debug/athena_transitions_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_transitions" --output-on-failure
```

One target/property is supported per package. Multiple properties, transform transitions, reversing-adjustment, and complete CSS Transitions Level 1 remain subsequent work. See [`docs/css-transitions-1.md`](../../../docs/css-transitions-1.md).
