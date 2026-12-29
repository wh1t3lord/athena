# 001203 — CSS1 border-width

## What is tested

This case validates all four border-width longhands and the shorthand across 24 targets. It covers zero, `thin`, `medium`, `thick`, positive lengths, `em`, `ex`, `pt`, `pc`, one-to-four-component shorthand expansion, longhand override, negative/percentage/`auto` rejection, explicit inheritance, initial medium width with solid style, content boxes, auto width, and inline borders.

Optional section 52 version 1 contains 49 twelve-byte records. Each stores a node index, four non-negative Q4 widths, four solid-side flags, and zero reserved byte. Specified values remain in the record; layout and paint truncate them to whole CSS pixels.

Brave Browser 159.1.101.68 supplies computed widths, rectangles, and per-character Range geometry at 640×900, DPR 1. Of 96 computed components, 92 match exactly. The four deltas are the `1ex` sides: Athena uses 8px from Q4, while Brave uses 7px from the pre-quantized 7.84375px. Stored `1pt` is 1.3125px, but both used values are 1px.

Local geometry reports 91 exact of 96 components. The other five comprise two `ex` and three inline font-metric components. All four glyph-Y comparisons and all 96 side pixel samples match. The zero-width case has no border commands; every other target has four solid-side commands.

## Inputs

- [`border.html`](input/border.html) — empty bordered boxes, nested inheritance, auto width, one content box, and padded inline text.
- [`border.css`](input/border.css) — longhands, shorthand, keywords, units, inheritance, solid composition, and invalid declarations.
- [`border.athbake`](input/border.athbake) — HTML5 document, CSS1 profile, and `css1-border-width` directive.
- [`browser-border.json`](golden/browser-border.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-border.png`](golden/browser-border.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`border-v1.athb`](golden/border-v1.athb) — deterministic 16,448-byte package with 27 sections.
- [`border-v1.rgba`](golden/border-v1.rgba) — Athena 640×900 reference RGBA output.
- [`border-v1.json`](golden/border-v1.json) and [`border-manifest.txt`](golden/border-manifest.txt) — reproducible evidence and identities.

The normative reference is CSS1 [`border-width`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#border-width).

## Expected behavior

`thin`, `medium`, and `thick` resolve to 1px, 3px, and 5px. Used widths are whole CSS pixels. Border and padding are added outside specified content width and height; auto width fills the containing width after subtracting horizontal borders.

Top and bottom commands include corners; left and right commands cover the middle height. Inline vertical borders expand the outer box without moving baseline. Explicit `inherit` copies specified widths and style flags; a default child has initial medium width only when its own solid style is active. Invalid declarations preserve the previous valid width.

Runtime feature 62 rejects section 52 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. A legacy length-only bake without the directive omits section 52.

## Pass criteria

- Computed comparison reports 92 exact and four documented deltas; local geometry reports 91 exact and five deltas; all four glyph-Y checks pass.
- All 96 border pixel samples match, output contains 96 commands in four batches and four draw calls, and all four glyphs are visible.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates physical feature removal.
- `tools/css1_border_evidence.py --bake <athena_bake> --smoke <athena_css1_border_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_border_smoke athena_css1_border_disabled_smoke -j 4
py -3 tools/css1_border_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_border_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_border_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Other border styles, the complete border shorthand, full browser font metrics, and complete CSS1 are outside this case's support claim.
