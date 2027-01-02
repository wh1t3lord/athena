# CSS Transitions Level 1 implementation notes

## Scope

Athena implements a bounded [CSS Transitions Level 1](https://www.w3.org/TR/css-transitions-1/) profile for solid `background-color`. It supports `transition-property`, `transition-duration`, `transition-timing-function`, `transition-delay`, and the `transition` shorthand. Duration and signed delay use the shared millisecond parser; easing uses the same named/custom Bézier and steps implementation as Animations1.

One target transition and one interpolated property are stored per package. `background-color` and `all` are accepted when the changed property is background color. Multiple properties, transform transitions, implicit property discovery, reversing-adjustment for a hover reversal, and complete CSS Transitions Level 1 are subsequent work.

Events are explicit offline inputs rather than new CSS syntax:

```text
transition-target box
transition-event start 0
transition-event cancel 500
transition-event restart 750
```

The target uses `:hover` only while the baker computes its target color; base layout remains unchanged. `cancel` models `transition-property: none`, so the element returns immediately to its initial value. `restart` starts a full-duration transition from the value current at that event. General reversing-adjustment is not claimed.

## Binary and API model

Default-on feature 114 and `ATHENA_TRANSITIONS1_ENABLED` use the existing extension bitmap independently of Animations1. A separate runtime test with `ATHENA_ANIMATIONS1_ENABLED=0` executes the same transition resolver and package.

Sections are append-only:

- **137** — one 44-byte transition record with node/declaration IDs, flags, duration, signed delay, initial/target RGBA, and timing.
- **138** — sorted 12-byte start/cancel/restart events.
- **139–140** — 16-byte exact-time variant descriptors and seven-record directories.
- **141–147** — precomputed layout, text, glyph, profile, paint, batch, and clip arrays.

C99 APIs expose indexed/node transition lookup, indexed event/variant lookup, arbitrary-time resolution, and exact-time frame opening. Validation covers strides, versions, node/declaration ranges, timing controls, reserved fields, event kinds, and strict event ordering. Up to 32 events and 32 variants are supported.

`athena_transition_resolve()` walks sorted events once. Start/restart captures the current interpolated value; cancel returns the initial value; active time applies delay and the timing function. The caller-owned Animations1 playback record supplies deterministic time to `athena_paint_open_transition()` without a global clock. Missing times return `PROFILE_MISMATCH`. Exact-time lookup performs no CSS parsing, interpolation, DOM construction, relayout, allocation, or pointer fixup.

The offline `--transition-times` command accepts up to 32 sorted unique millisecond values. Frame generation shares the zoom/animation serializer and updates layout boxes, computed color records, and solid Background3 layers consistently. Matched package loading remains two sequential reads.

## Executable evidence

Case `001303_css3_transitions` uses `background-color 1s ease-in-out` with `transition-delay: -250ms`. It captures start at 0 ms, immediate cancellation at 500 ms, restart at 750 ms, and completion at 1750 ms. Seven frames cover negative-delay interpolation, easing, cancellation, restarted interpolation, and completion. A static green sibling remains unchanged. The C99 smoke also resolves a positive delay before and after its start threshold.

The package is **7,936 bytes**, has 41 sections, one transition, three events, seven variants, and FNV-1a `0xA275856C`. Each frame has two commands/batches/draw calls. Brave **159.1.101.68**, 640×480, DPR 1 confirms **0 differing pixels / 2,150,400**. D3D11 and reference RGBA/statistics match exactly in all seven frames. Repeated, reversed-source-order, and CRLF bakes are byte-identical; two invalid manifests are rejected.

Run:

```bat
py -3 tools/transitions1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_transitions_smoke.exe --disabled-smoke build/vs26/Debug/athena_transitions_disabled_smoke.exe --no-animations-smoke build/vs26/Debug/athena_transitions_no_animations_smoke.exe --d3d-smoke build/vs26/Debug/athena_transitions_d3d11_smoke.exe --check
```

Refresh the real browser capture after reviewing an input or behavior change:

```bat
py -3 tools/transitions1_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
