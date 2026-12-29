# 001216 — CSS2 fonts, shadows, and international text

## What is tested

This case validates CSS2 `font-size-adjust`, absolute and relative `font-stretch`, `text-shadow`, `direction`, and `unicode-bidi`, including inherited values, non-inherited `unicode-bidi`, explicit `inherit`, color-before/after-length shadow grammar, two-shadow lists, negative-blur rejection, right alignment, and bounded whole-word override.

Stable feature 75, `ATHENA_FEATURE_CSS_2_TEXT`, is controlled by default-on `ATHENA_CSS2_TEXT_ENABLED` and an independent extended runtime switch. Section 54 advertises optional word `0x0800`. Section 65 version 1 stores 21 8-byte text-style records; section 66 version 1 stores six 16-byte shadow records with signed Q4 offsets and blur.

## Inputs

- [`text.html`](input/text.html) — seventeen direct text targets, including nested stretch and bidi children.
- [`text.css`](input/text.css) — CSS2 declarations, inheritance, shadow syntax, and an invalid negative blur.
- [`text.athbake`](input/text.athbake) — CSS2 profile and `css2-text` opt-in.
- [`invalid.athbake`](input/invalid.athbake) — rejected feature directive with an unexpected argument.
- [`text-v1.athb`](golden/text-v1.athb) — 8,576-byte package with 26 sections and FNV-1a `0x78EEB498`.
- [`browser-text.json`](golden/browser-text.json) and [`browser-text.png`](golden/browser-text.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`, with computed styles and per-character Range metrics.
- [`text-v1.rgba`](golden/text-v1.rgba) — deterministic reference output with FNV-1a `0x69E56AC5`.
- [`text-v1.json`](golden/text-v1.json) and [`text-manifest.txt`](golden/text-manifest.txt) — aggregate evidence and identities.

Normative references are CSS2 [`font-size-adjust`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-font-size-adjust), [`font-stretch`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-font-stretch), [`text-shadow`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-text-shadow), [`direction`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-direction), and [`unicode-bidi`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-unicode-bidi).

## Expected behavior

`font-size-adjust: 0.5` is stored as Q8 `128`. Expanded inherits as level 6; `narrower` computes to semi-expanded level 5. Ultra-condensed is level 1 and its `wider` child computes to extra-condensed level 2. From normal, `narrower` computes to semi-condensed level 4 and `wider` to semi-expanded level 5 through ordered lookup tables. Text shadows preserve their colors, signed offsets, list indices, and inherited records. A negative blur declaration is ignored without displacing the preceding valid `none`.

`direction: rtl` moves start-aligned runs to the right edge. CSS2 `unicode-bidi: override` reverses codepoints within the bounded word, while `embed` preserves logical order. A default child resets `unicode-bidi` to normal; an explicit-inherit child receives the parent's override.

Brave 159 computes relative stretch keywords as the inherited modern value and reports `isolate` instead of the CSS2 `normal`/`override` behavior used here. These 20 property results and the two changed outer override codepoints are explicit CSS2 revision deltas. The other 65 computed-style results, all 72 rectangle components, and 19 normalized glyph-Y/codepoint checks match. Every text run has a 2px Range-to-line-box offset.

The package has 54 DOM nodes, 18 rules, 20 boxes, 17 text runs, 21 glyphs, 31 paint commands, one batch, and one draw call. Fourteen commands paint shadows; positive blur uses a documented 3×3 repeated-glyph approximation. Raster comparison reports 4,032 different pixels and does not claim browser-identical font contours, Gaussian blur, or the full Unicode bidirectional algorithm.

## Pass criteria

- All seventeen style lookups and six shadow lookups match, including relative stretch, bidi inheritance, colors, signed Q4 offsets, and command order.
- Sixty-five computed-style values match Brave; exactly 20 documented revision deltas and two logical override codepoint deltas remain. All 72 geometry components match and 19 glyph checks pass.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- Invalid directive input fails without output; legacy manifests omit sections 54, 65, and 66.
- C99 default and compile-disabled smoke cover malformed records, runtime switching, two sequential reads, strict paint validation, and `NOT_COMPILED` behavior.
- `tools/css2_text_evidence.py --bake <athena_bake> --smoke <athena_css2_text_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_text_smoke athena_css2_text_disabled_smoke -j 4
py -3 tools/css2_text_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_text_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_text_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
