# 001202 — CSS1 padding

## What is tested

This case validates all four padding longhands and the shorthand across 20 targets. It covers zero, positive lengths, `em`, `ex`, `pt`, `pc`, percentages on every side, one-to-four-component shorthand expansion, longhand override, negative/`auto` rejection, explicit inheritance, default non-inheritance, content-box sizing, auto width, nested boxes, and inline padding.

Optional section 51 version 1 contains 41 twelve-byte records. Each stores a node index, four signed Q4 values constrained to non-negative input, four percentage flags, and zero reserved byte. Specified values remain in the record; resolved values are stored in layout boxes.

Brave Browser 159.1.101.68 supplies computed padding, rectangles, and per-character Range geometry at 640×900, DPR 1. Of 80 computed components, 72 match exactly. The eight deltas are four `ex` components at 8px versus 7.84375px and four Q4 `pt` components at 1.3125px versus computed 1.33333px/Range 1.328125px.

Local box geometry reports 73 exact of 80 components. The other seven comprise two `ex`, two `pt`, and three inline font-metric components. Local glyph Y reports 20 exact of 22 with the two Q4 deltas. All 22 DOM-order/codepoint checks pass, all 22 glyphs are visible, and inline baseline is preserved.

## Inputs

- [`padding.html`](input/padding.html) — independent content boxes, nested inheritance, auto width, and padded inline text.
- [`padding.css`](input/padding.css) — longhands, shorthand, units, percentages, inheritance, and invalid negative/`auto` declarations.
- [`padding.athbake`](input/padding.athbake) — HTML5 document, CSS1 profile, and `css1-padding` directive.
- [`browser-padding.json`](golden/browser-padding.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-padding.png`](golden/browser-padding.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`padding-v1.athb`](golden/padding-v1.athb) — deterministic 13,248-byte package with 27 sections.
- [`padding-v1.rgba`](golden/padding-v1.rgba) — Athena 640×900 reference RGBA output.
- [`padding-v1.json`](golden/padding-v1.json) and [`padding-manifest.txt`](golden/padding-manifest.txt) — reproducible evidence and identities.

The normative reference is CSS1 [`padding-properties`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#padding-properties).

## Expected behavior

Percentages resolve against the containing block's content width, including vertical percentages. Padding is added outside specified content width and height. Auto width fills the available containing width after margins. An inherited 10% child padding resolves to 8px from its parent's 80px content width.

Inline vertical padding expands the outer inline box without moving text baseline or growing the line box; horizontal padding advances following text. Explicit `inherit` copies specified values and flags; a default child has zero padding. Negative values and `auto` suppress the entire new declaration without partially changing earlier valid padding.

Runtime feature 61 rejects section 51 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. A legacy length-only bake without the directive omits section 51.

## Pass criteria

- Computed comparison reports 72 exact and eight documented deltas; local geometry reports 73 exact and seven deltas; local glyph Y reports 20 exact and two deltas.
- Content-box sizes, auto width, nested percentages, inline advance, and baseline preservation pass.
- Output contains 22 commands in one batch and one draw call; all 22 glyphs are visible.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates physical feature removal.
- `tools/css1_padding_evidence.py --bake <athena_bake> --smoke <athena_css1_padding_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_padding_smoke athena_css1_padding_disabled_smoke -j 4
py -3 tools/css1_padding_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_padding_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_padding_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Full browser font metrics and complete CSS1 are outside this case's support claim.
