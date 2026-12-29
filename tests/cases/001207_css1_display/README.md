# 001207 — CSS1 display

## What is tested

This case validates `block`, `inline`, `list-item`, and `none`, including explicit `inherit`, default non-inheritance, invalid suppression, UA list defaults, hidden descendants, unordered bullet markers, and ordered decimal markers.

Optional section 56 version 1 contains 28 four-byte `{node_index, display, reserved}` records. Optional section 54 advertises extended feature 66 with optional word `0x0004`. Layout boxes use the new `ATHENA_LAYOUT_DISPLAY_LIST_ITEM` flag, and marker runs use `ATHENA_LAYOUT_TEXT_LIST_MARKER` with no fictitious DOM nodes.

Brave Browser 159.1.101.68 supplies computed display values, rectangles, and per-character Range geometry at 640×900, DPR 1. All 25 computed display values match. Absolute box geometry reports 85 exact of 88 components: one 16-pixel root list-margin delta and two inline font-metric deltas. All 43 normal glyph-Y checks match, and all 11 marker glyphs have the expected codepoints and owners.

## Inputs

- [`display.html`](input/display.html) — block/inline/none, inheritance, UL/OL lists, and suppressed descendants.
- [`display.css`](input/display.css) — all four supported display values, inheritance, and invalid declarations.
- [`display.athbake`](input/display.athbake) — HTML5 document, CSS1 profile, and the `css1-display` directive.
- [`browser-display.json`](golden/browser-display.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-display.png`](golden/browser-display.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`display-v1.athb`](golden/display-v1.athb) — deterministic 8,896-byte package with 28 sections.
- [`display-v1.rgba`](golden/display-v1.rgba) — Athena 640×900 reference RGBA output.
- [`display-v1.json`](golden/display-v1.json) and [`display-manifest.txt`](golden/display-manifest.txt) — reproducible evidence and identities.

The normative reference is CSS1 [`display`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#display).

## Expected behavior

`block` and `list-item` use block-level line generation; `inline` retains inline boxes. Explicit `inherit` copies the parent's display, while the property does not otherwise inherit. Invalid declarations preserve the previous valid value.

`display:none` and all its descendants receive computed display records without boxes, text runs, glyphs, or paint commands. A hidden range tracks the subtree during baking, so descendant inspection does not re-enable layout.

`ul` receives block layout and the default 16-pixel vertical margins and 40-pixel left padding. Its children produce U+2022 bullet glyphs. `ol` produces `1.`, `2.`, and `3.` markers in sibling order. Marker runs point to their list-item owner, use an invalid text ID only with the marker flag, and sit outside the content origin without advancing it. The reference bullet shape is a fallback rasterization; identical browser bullet contours are not claimed.

The output contains 19 commands in one batch and one draw call. C99 smoke validates all display records, eight marker runs, 54 glyphs, hidden subtrees, malformed records, two reads, and runtime switching. Compile-disabled feature 66 returns `NOT_COMPILED` and rejects section 56.

## Pass criteria

- All 25 computed display values and all 43 normal glyph-Y checks match.
- Geometry reports 85 exact and three documented deltas; all 11 marker glyphs have exact codepoints and owners.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- No hidden node receives a box or marker, and no marker advances list-item content.
- `tools/css1_display_evidence.py --bake <athena_bake> --smoke <athena_css1_display_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_display_smoke athena_css1_display_disabled_smoke -j 4
py -3 tools/css1_display_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_display_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_display_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
