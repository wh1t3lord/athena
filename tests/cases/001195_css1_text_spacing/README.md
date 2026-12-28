# 001195 — CSS1 word-spacing and letter-spacing

## What is tested

This case validates 14 elements, 16 records in optional section 44 version 1, 42 one-glyph text runs, and 42 paint commands. It covers `normal`, unitless zero, positive and negative lengths, `em`, `ex`, `pt`, `pc`, explicit and default inheritance, reset in a child, and invalid declaration suppression.

Each eight-byte spacing record stores the node index and signed word/letter values in 1/16 CSS pixels. The existing 28-byte layout text record stores the run advance width in its former reserved field only when section 44 is present; old packages retain zero and the legacy width formula. Glyph positions, run widths, and paint command widths use the same baked advances.

Brave Browser 159.1.101.68 supplies computed styles and per-character Range rectangles at 640×480, DPR 1. Twenty-six of 28 computed values match exactly. The two documented deltas are Athena's bounded `1ex = 0.5em = 8px` fallback versus Chromium's 7.84375px font metric, and Q4 storage of 1pt as 1.3125px versus the computed 1.33333px. After removing the fixed-font advance delta, 39 of 42 glyph offsets match exactly and the remaining three belong to those two cases.

The reference renderer emits 42 commands in one batch and one draw call. C99 smoke checks 28 visible non-space glyphs and deterministic RGBA. Browser and Athena PNGs use different font rasterizers, so rendering conformance is measured through Range geometry rather than claimed pixel-identical typography.

## Inputs

- [`spacing.html`](input/spacing.html) — standards-mode document with stable IDs and three-character direct text nodes.
- [`spacing.css`](input/spacing.css) — spacing values, inheritance, reset, physical units, and an invalid overriding declaration.
- [`spacing.athbake`](input/spacing.athbake) — HTML5 document, CSS1 profile, and `css1-spacing` directive.
- [`browser-spacing.json`](golden/browser-spacing.json) — real Brave computed styles, DOMRects, and per-character Range metrics.
- [`browser-spacing.png`](golden/browser-spacing.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`spacing-v1.athb`](golden/spacing-v1.athb) — deterministic 8,704-byte package with 27 sections.
- [`spacing-v1.rgba`](golden/spacing-v1.rgba) — Athena reference RGBA output.
- [`spacing-v1.json`](golden/spacing-v1.json) and [`spacing-manifest.txt`](golden/spacing-manifest.txt) — reproducible evidence and package identities.

The normative references are CSS1 [`word-spacing`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#word-spacing) and [`letter-spacing`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#letter-spacing).

## Expected behavior

`normal` and unitless zero produce zero additional spacing. Word spacing is added to whitespace advance; letter spacing is added to every glyph advance. Negative values reduce advances. Both properties inherit by default, `inherit` copies the parent computed value, and `normal` resets an inherited value. Invalid declarations leave the prior valid value intact.

Lengths accept the existing bounded CSS1 `px/pt/pc/mm/cm/in/em/ex` profile and are stored as signed Q4 values. The binary loader performs two sequential reads. Runtime feature 54 rejects section 44 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`. A bake without `css1-spacing` omits section 44 and preserves legacy layout bytes.

## Pass criteria

- All 14 record/layout cases match the CSS1 oracle with zero unexpected differences.
- Computed comparison reports 26 exact values and two recorded deltas; Range comparison reports 39 exact offsets and three recorded deltas.
- Every glyph position, run width, and paint width matches its expected Q4 advance.
- The package contains 42 text commands in one batch and one draw call; all 28 visible-glyph checks pass.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed reserved/duplicate/owner records, two reads, and runtime switching; compile-disabled smoke validates feature removal.
- `tools/css1_spacing_evidence.py --bake <athena_bake> --smoke <athena_css1_spacing_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_spacing_smoke athena_css1_spacing_disabled_smoke -j 4
py -3 tools/css1_spacing_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_spacing_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_spacing_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Full browser font shaping, line breaking, and complete CSS1 are outside this case's support claim.
