# 001201 — CSS1 margins

## What is tested

This case validates all four margin longhands and the shorthand across 27 targets in isolated 200px containers. It covers zero, positive and negative lengths, `em`, `ex`, `pt`, `pc`, percentages on every side, horizontal `auto`, one-to-four-component shorthand expansion, longhand override, invalid suppression, explicit inheritance, default non-inheritance, sibling collapsing, and inline margins.

Optional section 50 version 1 contains 52 twelve-byte records. Each stores a node index, four signed Q4 values, per-side percentage/auto flags, and zero reserved byte. Specified values remain in the record; resolved values are stored in layout boxes.

Brave Browser 159.1.101.68 supplies computed margins, rectangles, and per-character Range geometry at 640×900, DPR 1. Of 108 computed components, 100 match exactly. The eight deltas are four `ex` components at 8px versus 7.84375px and four Q4 `pt` components at 1.3125px versus computed 1.33333px/Range 1.328125px.

Local box geometry reports 101 exact of 108 components. The other seven comprise two `ex`, two `pt`, and three inline font-metric components. Local glyph Y reports 27 exact of 29 with the two Q4 deltas. All 29 DOM-order/codepoint checks pass. The negative-left case has one fully clipped glyph; the other 28 glyphs are visible.

## Inputs

- [`margins.html`](input/margins.html) — isolated blocks, auto sizing, nested inheritance, three sibling-collapsing cases, and inline text.
- [`margins.css`](input/margins.css) — longhands, shorthand, signed units, percentages, `auto`, inheritance, and invalid declarations.
- [`margins.athbake`](input/margins.athbake) — HTML5 document, CSS1 profile, and `css1-margin` directive.
- [`browser-margins.json`](golden/browser-margins.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-margins.png`](golden/browser-margins.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`margins-v1.athb`](golden/margins-v1.athb) — deterministic 16,640-byte package with 27 sections.
- [`margins-v1.rgba`](golden/margins-v1.rgba) — Athena 640×900 reference RGBA output.
- [`margins-v1.json`](golden/margins-v1.json) and [`margins-manifest.txt`](golden/margins-manifest.txt) — reproducible evidence and identities.

The normative reference is CSS1 [`margin-properties`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#margin-properties).

## Expected behavior

Percentages resolve against the containing block's content width, including vertical percentages. Padding is added outside specified content width. Horizontal `auto` margins share positive remaining space. Two positive sibling margins use the larger value, two negative values use the more negative value, and mixed values are added.

Inline vertical margins have no layout effect, while horizontal margins move following text. Explicit `inherit` copies specified values and flags; a default child has zero margins. Invalid shorthand does not partially modify any side. Runtime feature 60 rejects section 50 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. A legacy length-only bake without the directive omits section 50.

## Pass criteria

- Computed comparison reports 100 exact and eight documented deltas; local geometry reports 101 exact and seven deltas; local glyph Y reports 27 exact and two deltas.
- Auto margins resolve to 60/60 and 110, inherited child percentages resolve to 8px, and sibling gaps resolve to 24, −8, and 12px.
- Output contains 29 commands in one batch and one draw call; 28 glyphs are visible and the negative-left glyph is fully clipped.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates physical feature removal.
- `tools/css1_margin_evidence.py --bake <athena_bake> --smoke <athena_css1_margin_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_margin_smoke athena_css1_margin_disabled_smoke -j 4
py -3 tools/css1_margin_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_margin_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_margin_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Parent/child margin collapsing, full browser font metrics, and complete CSS1 are outside this case's support claim.
