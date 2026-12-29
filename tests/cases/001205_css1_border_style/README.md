# 001205 — CSS1 border-style

## What is tested

This case validates all four border-style longhands and the shorthand across 26 targets. It covers initial `none`, `hidden`, `dotted`, `dashed`, `solid`, `double`, `groove`, `ridge`, `inset`, and `outset`, one-to-four-component expansion, longhand override, invalid suppression, explicit inheritance, default non-inheritance, initial medium width, zero width, and mixed inline borders.

Optional section 55 version 1 contains 53 eight-byte records `{node_index, styles[4], reserved[2]}`. Optional section 54 version 1 contains one sixteen-byte required/optional feature-extension record. Stable feature 64 is the first ID outside the original four-word bitmap; its compile and runtime switches are independent.

Brave Browser 159.1.101.68 supplies computed styles, rectangles, and per-character Range geometry at 640×900, DPR 1. All 204 computed components match exactly. Local geometry reports 101 exact of 104 components; only the inline x, width, and height differ because of reference-font metrics. All three glyph-Y checks pass.

## Inputs

- [`styles.html`](input/styles.html) — independent boxes, nested inheritance, zero-width cases, and padded inline text.
- [`styles.css`](input/styles.css) — all keywords, longhands, shorthand, inheritance, and invalid declarations.
- [`styles.athbake`](input/styles.athbake) — HTML5 document, CSS1 profile, and independent border-width/color/style directives.
- [`browser-styles.json`](golden/browser-styles.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-styles.png`](golden/browser-styles.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`styles-v1.athb`](golden/styles-v1.athb) — deterministic 27,264-byte package with 30 sections.
- [`styles-v1.rgba`](golden/styles-v1.rgba) — Athena 640×900 reference RGBA output.
- [`styles-v1.json`](golden/styles-v1.json) and [`styles-manifest.txt`](golden/styles-manifest.txt) — reproducible evidence and identities.

The normative reference is CSS1 [`border-style`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#border-style). `hidden` is also checked against the implemented Chromium behavior.

## Expected behavior

`none` and `hidden` suppress used border width and paint. Other styles retain whole-pixel used widths. Explicit `inherit` copies the parent's four styles; a default child starts with `none`. Invalid declarations preserve previous valid values.

The shared C99 fragment iterator expands solid, double, 3D, dotted, and dashed sides into deterministic rect commands. Horizontal dots use distributed endpoint spacing; vertical dots leave corner dots to horizontal sides. Dashes use a centered 2w/1w pattern with clipped ends. Three-dimensional shades use integer channel lookup arithmetic. The baker and runtime validator call the same iterator, so no second rasterization algorithm or runtime style cache exists.

The output contains 356 commands in four batches and four draw calls. Fragment sampling matches Brave for 345 of 353 centers; four inline font/corner samples and four 32-pixel vertical dash-phase samples are explicit deltas. All 20 empty-side samples match. Full circular-dot anti-aliasing and complete CSS1 are outside this case's support claim.

## Pass criteria

- All 204 computed components and all three glyph-Y checks match.
- Local geometry reports 101 exact and three inline font-metric deltas.
- Fragment pixels report 345 exact and eight documented deltas; all 20 empty-side samples pass.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates every fragment, malformed records, two reads, legacy compatibility, and extended runtime switching; compile-disabled smoke validates physical feature removal.
- `tools/css1_border_style_evidence.py --bake <athena_bake> --smoke <athena_css1_border_style_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_border_style_smoke athena_css1_border_style_disabled_smoke -j 4
py -3 tools/css1_border_style_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_border_style_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_border_style_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
