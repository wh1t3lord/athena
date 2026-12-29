# 001200 — CSS1 vertical-align

## What is tested

This case validates 24 target elements in 18 independent line boxes. It covers all CSS1 keywords, unitless zero, positive and negative lengths, `em`, `ex`, `pt`, `pc`, positive and negative percentages, explicit inheritance, default non-inheritance, invalid suppression, line-box growth, and nested physical offsets. The `top` and `bottom` rows contain a 12px-raised sibling so their behavior differs observably from baseline.

Optional section 49 version 1 contains 45 eight-byte records. Each stores a node index, signed Q4 offset, kind/percentage bits, and zero reserved field. Percentage offsets resolve against the element's own 20px computed line height. Run, glyph, and paint Y coordinates agree exactly.

Brave Browser 159.1.101.68 supplies computed styles and per-character Range rectangles at 640×480, DPR 1, with body margin zero. Twenty-two computed values and 22 relative target-to-baseline positions match exactly. The explicit deltas are `1ex = 8px` in Athena versus 7.84375px in Chromium, and Q4 `1pt = 1.3125px` versus Chromium's computed 1.33333px/Range 1.328125px. Sixteen of 18 line heights match exactly.

Absolute Y comparison reports 36 exact and 24 delta positions. Those deltas include following lines moved by the two Q4 unit differences; relative comparisons isolate the actual alignment behavior. All 60 DOM-order/horizontal-advance checks pass. Athena's built-in advance is 8px and Brave's monospace advance is 8.796875px.

## Inputs

- [`vertical.html`](input/vertical.html) — independent inline rows, tall-sibling top/bottom cases, and nested inheritance.
- [`vertical.css`](input/vertical.css) — keywords, signed units, percentages, inheritance, and an invalid overriding declaration.
- [`vertical.athbake`](input/vertical.athbake) — HTML5 document, CSS1 profile, and `css1-vertical-align` directive.
- [`browser-vertical.json`](golden/browser-vertical.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-vertical.png`](golden/browser-vertical.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`vertical-v1.athb`](golden/vertical-v1.athb) — deterministic 17,216-byte package with 27 sections.
- [`vertical-v1.rgba`](golden/vertical-v1.rgba) — Athena reference RGBA output.
- [`vertical-v1.json`](golden/vertical-v1.json) and [`vertical-manifest.txt`](golden/vertical-manifest.txt) — reproducible evidence and package identities.

The normative reference is CSS1 [`vertical-align`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#vertical-align).

## Expected behavior

Baseline is the initial value and is not implicitly inherited. Positive lengths/percentages raise glyphs; negative values lower them. Percent values use the element's computed line height. Nested inline boxes compose physical offsets even when a child has the default computed value. Explicit `inherit` copies the parent's stored value, and an invalid declaration preserves the previous valid value.

The line baseline moves for the maximum upward extent, while maximum downward extent grows the bottom. Block height counts each extent once. `top` aligns with the completed line box top and `bottom` with its bottom. Runtime feature 59 rejects section 49 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. A bake without the directive omits section 49 and preserves legacy layout.

## Pass criteria

- Computed and relative comparisons each report 22 exact values and the two documented Q4 deltas; line heights report 16 exact and two deltas.
- Absolute glyph Y reports 36 exact and 24 explained accumulation deltas; all 60 horizontal/DOM-order checks pass.
- Every run, glyph, and paint command has matching Y and unchanged advance; output has 60 commands in one batch and one draw call.
- All 60 visible-glyph checks pass, repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates physical feature removal.
- `tools/css1_vertical_evidence.py --bake <athena_bake> --smoke <athena_css1_vertical_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_vertical_smoke athena_css1_vertical_disabled_smoke -j 4
py -3 tools/css1_vertical_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_vertical_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_vertical_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The keyword metrics describe Athena's built-in reference font. Full platform font metrics, replaced-inline/table-cell alignment, complex inline fragmentation, and complete CSS1 are outside this case's support claim.
