# 001218 — CSS2 sizing constraints

## What is tested

This case validates CSS2 `min-width`, `max-width`, `min-height`, and `max-height`: fixed and percentage dimensions, auto width/height, min-over-max conflicts, inheritance, `none`, invalid negative values, invalid `auto` constraints, float behavior, absolute right/bottom positioning after clamps, and percentage constraints with an undefined containing-block height.

Stable feature 77, `ATHENA_FEATURE_CSS_2_SIZING`, is controlled by default-on `ATHENA_CSS2_SIZING_ENABLED` and an independent extended runtime switch. Section 54 advertises optional word `0x2000`; the manifest also enables positioning feature 76. Section 69 version 1 stores 27 18-byte records with four signed-Q4 values and four dimension kinds.

## Inputs

- [`sizing.html`](input/sizing.html) — twenty targets and three additional line boxes.
- [`sizing.css`](input/sizing.css) — min/max declarations, percentages, auto dimensions, inheritance, float/positioning, and invalid inputs.
- [`sizing.athbake`](input/sizing.athbake) — CSS2 positioning and sizing opt-ins.
- [`invalid.athbake`](input/invalid.athbake) — rejected feature directive with an unexpected argument.
- [`sizing-v1.athb`](golden/sizing-v1.athb) — 12,736-byte package with 27 sections and FNV-1a `0xC0D1C391`.
- [`browser-sizing.json`](golden/browser-sizing.json) and [`browser-sizing.png`](golden/browser-sizing.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`, with computed styles and Range metrics.
- [`sizing-v1.rgba`](golden/sizing-v1.rgba) — deterministic reference output with FNV-1a `0xC008ACE5`.
- [`sizing-v1.json`](golden/sizing-v1.json) and [`sizing-manifest.txt`](golden/sizing-manifest.txt) — aggregate evidence and identities.

Normative references are CSS2 [`min-width`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visudim.html#propdef-min-width), [`max-width`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visudim.html#propdef-max-width), [`min-height`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visudim.html#propdef-min-height), and [`max-height`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visudim.html#propdef-max-height).

## Expected behavior

`min-width:120px` expands a 50px box to 120px; `max-width:120px` clamps a 200px box to 120px. A 180px minimum wins over a 60px maximum. A 25% maximum uses the 400px containing block and produces 100px. Auto width clamps to 100px. Auto height clamps to 40px after content is measured, including three additional line boxes.

Percentage min/max height resolves against the explicit 1000px containing height: 25% produces 250px and 10% produces 100px. The nested auto-height parent leaves the 50% maximum undefined, so the child remains 100px high. Negative constraints and `max-width:auto` are ignored without replacing valid defaults.

The inherited child computes 150×60. The absolute right/bottom child clamps to 100×40 before final positioning at `(290,760)`. The float is 80px wide and the following auto parent starts at the same `y=810`, with its child at `y=826`. Subsequent boxes start at `y=926`, `y=942`, and `y=958`.

The package has 73 DOM nodes, 23 rules, 26 boxes, 22 text runs, 22 glyphs, 40 commands, and 36 batches/draw calls. All 80 min/max computed values, 96 rectangle components, and 22 normalized glyph-Y/codepoint checks match Brave. Every run records a 2px Range-to-line-box offset. Raster comparison reports 2,329 different pixels and does not claim browser-identical glyph contours or scrollbar rendering.

## Pass criteria

- All 20 sizing lookups match, including kinds, Q4 values, inheritance, defaults, and invalid suppression.
- All 96 geometry components match, including float flow, auto height, and final absolute right/bottom coordinates.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- Invalid directive input fails without output; legacy manifests omit sections 54, 67, 68, and 69.
- C99 default and compile-disabled smoke cover malformed records, runtime switching, two sequential reads, and `NOT_COMPILED` behavior.
- `tools/css2_sizing_evidence.py --bake <athena_bake> --smoke <athena_css2_sizing_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_sizing_smoke athena_css2_sizing_disabled_smoke -j 4
py -3 tools/css2_sizing_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_sizing_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_sizing_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
