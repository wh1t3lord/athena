# 001204 — CSS1 border-color

## What is tested

This case validates all four border-color longhands and the shorthand across 20 targets. It covers initial `currentColor`, named colors, three- and six-digit hex, integer/percentage `rgb()`, clamping, one-to-four-component shorthand expansion, longhand override, invalid suppression, explicit inheritance, default non-inheritance, transparent borders, and per-side inline colors.

Optional section 53 version 1 contains 41 twenty-byte records. Each stores a node index, zero reserved field, and four computed RGBA values. The reserved field precedes the array to preserve natural alignment. Computed colors are baked, so no runtime string lookup is needed.

Brave Browser 159.1.101.68 supplies computed colors, rectangles, and per-character Range geometry at 640×900, DPR 1. All 80 computed components match exactly. Local geometry reports 77 exact of 80 components; only the inline x, width, and height differ because of reference-font metrics. All three glyph-Y checks and all 80 side color samples match.

## Inputs

- [`colors.html`](input/colors.html) — independent bordered boxes, nested inheritance, transparency, and padded inline text.
- [`colors.css`](input/colors.css) — longhands, shorthand, named/hex/RGB colors, currentColor, inheritance, and invalid declarations.
- [`colors.athbake`](input/colors.athbake) — HTML5 document, CSS1 profile, and independent border-width/color directives.
- [`browser-colors.json`](golden/browser-colors.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-colors.png`](golden/browser-colors.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`colors-v1.athb`](golden/colors-v1.athb) — deterministic 15,232-byte package with 28 sections.
- [`colors-v1.rgba`](golden/colors-v1.rgba) — Athena 640×900 reference RGBA output.
- [`colors-v1.json`](golden/colors-v1.json) and [`colors-manifest.txt`](golden/colors-manifest.txt) — reproducible evidence and identities.

The normative reference is CSS1 [`border-color`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#border-color).

## Expected behavior

`currentColor` resolves after the complete cascade. Explicit `inherit` copies the parent's computed border colors, while a default child uses its own text color. Shorthand components expand in the usual one-, two-, three-, and four-value forms. Invalid declarations preserve the previous valid colors.

Each border command uses its side's computed RGBA. Transparent commands retain geometry but produce white output over the white target. Inline vertical borders expand the outer box without moving baseline. Runtime feature 63 rejects section 53 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. A bake without the directives omits sections 52 and 53.

## Pass criteria

- All 80 computed color components and all 80 side pixel samples match.
- Local geometry reports 77 exact and three inline font-metric deltas; all three glyph-Y checks pass.
- Output contains 83 commands in four batches and four draw calls, and all three glyphs are visible.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates physical feature removal.
- `tools/css1_border_color_evidence.py --bake <athena_bake> --smoke <athena_css1_border_color_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_border_color_smoke athena_css1_border_color_disabled_smoke -j 4
py -3 tools/css1_border_color_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_border_color_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_border_color_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Other border styles, the complete border shorthand, full browser font metrics, and complete CSS1 are outside this case's support claim.
