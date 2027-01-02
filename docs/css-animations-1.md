# CSS Animations Level 1 implementation notes

## Scope

Athena implements a bounded [CSS Animations Level 1](https://www.w3.org/TR/css-animations-1/) profile for solid `background-color`. It supports `@keyframes`, all eight animation longhands, the `animation` shorthand, positive and negative delays, finite and infinite iteration counts, all four directions, fill modes, running/paused state, and caller-driven playback.

Timing functions include `linear`, `ease`, `ease-in`, `ease-out`, `ease-in-out`, `cubic-bezier()`, `steps()`, `step-start`, and `step-end`. A keyframe can override the animation timing function for the interval beginning at that keyframe. Color interpolation uses premultiplied RGBA and deterministic rounding. The executable fixture uses opaque colors.

The current profile accepts one animation per element with at most 32 keyframes and requires explicit, strictly ordered 0% and 100% endpoints. Multiple animations per element, implicit endpoints, transform/property interpolation beyond solid background color, transitions, and complete CSS Animations Level 1 are subsequent work.

## Binary and API model

Default-on feature 113 and `ATHENA_ANIMATIONS1_ENABLED` provide independent compile-time and runtime switches through the existing extension bitmap. Sections are append-only:

- **126** — 48-byte timeline records with node/name/declaration IDs, contiguous keyframe range, flags, duration, signed delay, iteration count, initial color, and timing.
- **127** — 28-byte resolved keyframes with a Q16 offset, RGBA8 color, and interval timing.
- **128–129** — 16-byte exact-time variant descriptors and their seven-record section directories.
- **130–136** — precomputed layout, text, glyph, profile, paint, batch, and clip arrays.

C99 APIs provide indexed/node timeline lookup, indexed keyframe and variant lookup, arbitrary-time resolution, and exact-time frame opening. Validation checks section versions, strides, ordering, ranges, timing controls, direction/fill/playback flags, string IDs through the interned-string API, and keyframe endpoints.

`athena_animation_resolve()` is a pure bounded calculation shared with the offline baker. Cubic Bézier solving uses eight Newton steps, an early precision exit, and at most 20 bisection steps. It allocates no memory and uses no global clock or cache.

`athena_animation_playback_t` is an eight-byte caller-owned value with enabled/running flags and a 32-bit millisecond timestamp. Advance saturates, pause prevents advancement, and restart is an explicit time write. `athena_paint_open_animation()` returns `PROFILE_MISMATCH` for a time that was not baked. Exact-time lookup performs no CSS parsing, interpolation, DOM construction, relayout, allocation, or pointer fixup. Matched package loading remains two sequential reads.

The offline command `--animation-times 0,250,500,750,1000,1250` accepts up to 32 sorted unique times. Variant generation reuses the same linear layout/paint serializer as zoom variants. Solid Background3 layers and layout boxes receive the same sampled color; the paint validator accepts that color only for a node with a valid animation timeline.

## Executable evidence

Case `001302_css3_animations` contains 12 elements and six frames. It covers linear and named/custom cubic Bézier easing, steps, per-keyframe timing, negative and positive delay, backwards/forwards/both/no fill, reverse, alternate, infinite iteration, paused state, shorthand, and longhand overrides.

The package is **21,696 bytes**, has 41 sections, 12 timeline records, 24 keyframes, six variants, and FNV-1a `0xC743FBCE`. Each frame has 12 commands, 12 batches, and 12 draw calls. The C99 smoke checks all **72 node/time samples**, playback, runtime disabling, malformed records, missing-time rejection, and exact serialized command colors. The compile-disabled API returns `NOT_COMPILED`. D3D11 and reference output match byte-for-byte in all six frames.

Brave **159.1.101.68**, 640×480, DPR 1 confirms all **72 computed colors** and **0 differing pixels / 1,843,200** across the six screenshots. The 0.1% ceiling is not needed. Repeated, reversed-source-order, and CRLF bakes are byte-identical; two invalid manifests are rejected.

Run:

```bat
py -3 tools/animations1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_animations_smoke.exe --disabled-smoke build/vs26/Debug/athena_animations_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_animations_d3d11_smoke.exe --check
```

Refresh the real browser capture only after reviewing an input/layout/raster change:

```bat
py -3 tools/animations1_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
