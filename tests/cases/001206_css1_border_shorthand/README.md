# 001206 — CSS1 border shorthands

## What is tested

This case validates `border`, `border-top`, `border-right`, `border-bottom`, and `border-left` across 29 targets. It covers arbitrary component order, missing width/style/color reset, thin/medium/thick and numeric widths, all supported paint styles, per-longhand override, `!important`, full/side reset order, invalid declarations, explicit inheritance, default non-inheritance, final `currentColor`, zero width, and inline layout.

Stable feature 65 adds the second extended feature bit. Optional section 54 version 1 contains required words zero and optional word `0x0003` for features 64 and 65. Existing sections 52, 53, and 55 store the computed width, color, and style records; no duplicate shorthand record section is needed. All three sections contain 59 records.

Brave Browser 159.1.101.68 supplies computed styles, rectangles, and per-character Range geometry at 640×900, DPR 1. All 228 style and 228 color components match. All 85 nonzero used widths match. Local geometry reports 113 exact of 116 components; only the inline x, width, and height differ because of reference-font metrics. All three glyph-Y checks pass.

## Inputs

- [`shorthand.html`](input/shorthand.html) — independent full/side shorthands, nested inheritance, and inline text.
- [`shorthand.css`](input/shorthand.css) — reset forms, reordered components, cascade priorities, inheritance, and invalid declarations.
- [`shorthand.athbake`](input/shorthand.athbake) — HTML5 document, CSS1 profile, and the `css1-border-shorthand` directive.
- [`browser-shorthand.json`](golden/browser-shorthand.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-shorthand.png`](golden/browser-shorthand.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`shorthand-v1.athb`](golden/shorthand-v1.athb) — deterministic 37,376-byte package with 30 sections.
- [`shorthand-v1.rgba`](golden/shorthand-v1.rgba) — Athena 640×900 reference RGBA output.
- [`shorthand-v1.json`](golden/shorthand-v1.json) and [`shorthand-manifest.txt`](golden/shorthand-manifest.txt) — reproducible evidence and identities.

The normative references are CSS1 [`border-top`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#border-top) and [`border`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#border).

## Expected behavior

Each shorthand resets its affected width, style, and color to medium, `none`, and `currentColor` before applying present components. The full shorthand updates all twelve per-side longhand priorities; a side shorthand updates only its three priorities. Later valid longhands and `!important` follow the same cascade rules. Invalid declarations have no partial effect.

`inherit` copies the parent's computed values and current-color flags. Omitted color and explicit `currentColor` resolve after the complete cascade. The twelve-byte `currentColor` lookup and longhand document-detector lengths are covered explicitly, including declarations without a masking shorthand.

The output contains 607 commands in four batches and four draw calls. Fragment-center sampling matches Brave for 388 of 604 fragments. The remaining 216 samples are dashed-phase and 1px dotted corner-distribution deltas on shorter sides, recorded per ID in the JSON evidence. All 31 empty-side samples match. Full browser corner rasterization and complete CSS1 are outside this case's support claim.

## Pass criteria

- All 228 style/color components and all 85 nonzero used widths match.
- Local geometry reports 113 exact and three inline font-metric deltas; all three glyph-Y checks pass.
- Fragment pixels report 388 exact and 216 documented deltas; all 31 empty-side samples pass.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates every computed record and fragment, two reads, and extended runtime switching. Compile-disabled feature 65 rejects the runtime profile while the precomputed binary remains renderable.
- `tools/css1_border_shorthand_evidence.py --bake <athena_bake> --smoke <athena_css1_border_shorthand_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_border_shorthand_smoke athena_css1_border_shorthand_disabled_smoke -j 4
py -3 tools/css1_border_shorthand_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_border_shorthand_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_border_shorthand_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
