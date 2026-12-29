# 001217 — CSS2 positioning and stacking

## What is tested

This case validates CSS2 `position`, `top`, `right`, `bottom`, `left`, `z-index`, `clip`, `overflow`, and `visibility`: relative/absolute/fixed containing blocks, percent and signed offsets, right/bottom geometry, out-of-flow behavior, stable z-order, `rect()` and ancestor clip intersections, visible/hidden/scroll/auto overflow, visibility override/collapse, and explicit `inherit` for every property.

Stable feature 76, `ATHENA_FEATURE_CSS_2_POSITION`, is controlled by default-on `ATHENA_CSS2_POSITION_ENABLED` and an independent extended runtime switch. Section 54 advertises optional word `0x1000`. Section 67 version 1 stores 24 28-byte position records. Section 68 version 1 stores twelve 8-byte stacking records in stable paint order.

## Inputs

- [`position.html`](input/position.html) — twenty targets with nested containing blocks and visibility children.
- [`position.css`](input/position.css) — positioning, offsets, stacking, clipping, overflow, and visibility declarations.
- [`position.athbake`](input/position.athbake) — CSS2 profile and `css2-position` opt-in.
- [`invalid.athbake`](input/invalid.athbake) — rejected feature directive with an unexpected argument.
- [`position-v1.athb`](golden/position-v1.athb) — 11,136-byte package with 26 sections and FNV-1a `0x7F7E05DE`.
- [`browser-position.json`](golden/browser-position.json) and [`browser-position.png`](golden/browser-position.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`, with computed styles and Range metrics.
- [`position-v1.rgba`](golden/position-v1.rgba) — deterministic reference output with FNV-1a `0x97599795`.
- [`position-v1.json`](golden/position-v1.json) and [`position-manifest.txt`](golden/position-manifest.txt) — aggregate evidence and identities.

Normative references are CSS2 [`position`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visuren.html#propdef-position), [`z-index`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visuren.html#propdef-z-index), [`clip` and `overflow`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visufx.html), and [`visibility`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visufx.html#propdef-visibility).

## Expected behavior

The 400×60 relative containing block places the absolute left/top child at `(20,10)` and right/bottom child at `(350,35)`. Its normal-flow child remains at `(0,0)`. The relative box is visually `(15,65)` while the next normal-flow box starts at `y=80`. The fixed child uses the viewport at `(500,300)`.

Paint stacking is `z-negative`, ordinary/z-auto records, `z-low`, `z-high`, then the z=4 inherit parent and child. Equal z-levels preserve source order. The profile is a flat stable z-order, not a claim of complete nested stacking conformance.

`rect(5px,20px,15px,10px)` uses offsets from the respective sides and produces `(30,205,70,20)` after clipping. Hidden, scroll, and auto overflow produce their own clips. The hidden parent is not painted; its explicitly visible child is painted. CSS2.0 non-inherited visibility makes the default child visible, while Chromium 159 inherits hidden there. This is the only computed revision delta. Collapse and inherited-hidden records remain in layout but are not painted.

The package has 59 DOM nodes, 22 rules, 23 boxes, 19 text runs, 19 glyphs, 28 commands, 26 batches/draw calls, and six clip records. All 84 rectangle components, 179 computed position/offset/z/clip/overflow/visibility values, and 19 normalized glyph-Y/codepoint checks match Brave. Every run records a 2px Range-to-line-box offset. Raster comparison reports 8,244 different pixels and does not claim browser-identical glyphs or scrollbar UI.

## Pass criteria

- All 20 position and twelve stacking lookups match, including containing links, signed Q4 values, auto flags, z-order, and parent context.
- All six clip rectangles match, including the zero-height nested inherit clip. Hidden, collapse, and inherited-hidden colors never reach the command list.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- Invalid directive input fails without output; legacy manifests omit sections 54, 67, and 68.
- C99 default and compile-disabled smoke cover malformed records, runtime switching, two sequential reads, strict clip validation, and `NOT_COMPILED` behavior.
- `tools/css2_position_evidence.py --bake <athena_bake> --smoke <athena_css2_position_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_position_smoke athena_css2_position_disabled_smoke -j 4
py -3 tools/css2_position_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_position_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_position_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
