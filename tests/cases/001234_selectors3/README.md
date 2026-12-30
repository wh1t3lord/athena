# 001234 — Selectors Level 3

## What is tested

This case covers the implemented Selectors Level 3 profile: structural pseudo-classes, `an+b` notation, substring attribute selectors, negation with simple-selector arguments, `:target`, and the enabled/disabled/checked UI states. It also checks selector-list specificity and the specificity contributed by a `:not()` argument.

Feature 90 adds 16-byte records in section 85. Each record contains rule/part indices, kind and flags, interned name/value IDs, and two signed 16-bit formula arguments. A negation record points to its following auxiliary simple-selector record; no recursive selector tree or runtime parser is used.

## Inputs

- [`selectors.html`](input/selectors.html) and [`selectors.css`](input/selectors.css) — the main fixture covering all 28 implemented record kinds.
- [`selectors.athbake`](input/selectors.athbake) and [`invalid.athbake`](input/invalid.athbake) — valid and invalid manifests; the valid manifest selects `target` as the document fragment.
- [`wpt/`](input/wpt/) — three byte-exact upstream XHTML fixtures at WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 987 `css/CSS2/selectors/` blobs with explicit supported/pending/excluded status and Git identities.
- [`selectors-v1.athb`](golden/selectors-v1.athb) — 9,088-byte, 26-section package with FNV-1a `0xD3A6B1A4`.
- [`selectors-v1.rgba`](golden/selectors-v1.rgba) — reference RGBA with FNV-1a `0xBBF9BCBD`.
- [`browser-selectors.json`](golden/browser-selectors.json) and [`browser-selectors.png`](golden/browser-selectors.png) — real Brave capture at 640×480 and DPR 1 with the `#target` fragment.
- [`selectors-v1.json`](golden/selectors-v1.json) and [`selectors-manifest.txt`](golden/selectors-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The package contains 47 DOM nodes, 32 CSS rules, 37 declarations, 36 selector records, 18 boxes, nine text runs, and nine glyphs. All record kinds from 1 through 28 occur. Pseudo-class-only rules such as `:root` and attribute-only rules must survive parsing; this guards the regression that previously discarded them before layout.

Nine text colors and five box colors match the expected selector winners. Structural tests cover first/last/only child and type variants plus four `an+b` forms. Attribute tests cover presence, exact, includes, dash, prefix, suffix, and substring matching. Negation tests cover universal, type, class, ID, and attribute arguments. The target and three UI-state controls receive their expected colors.

A three-way selector list supplies empty prefix, suffix, and substring values. None may match `#third`; their record part indices must remain 0, 1, and 2 after selector-list rebasing. The C99 smoke also corrupts a negation link into a self-reference and requires binary validation to reject it.

The three upstream inputs produce green target text. Exact `[id=div2]` leaves `div1` black, presence `[id]` matches its target, and `div:first-child` colors only the first `div`.

## Environment and references

The normative source is [Selectors Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/selectors-3/Overview.html), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/CSS2/selectors`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/CSS2/selectors), tree `b390983ed6d7a6cf9064feee4116670169961f77`. Three inputs execute; 553 remain pending and 431 reference/support/metadata files are excluded with reasons.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All nine text and five box computed colors match. The full-raster difference is 16,867 channel bytes, so browser-identical pixels are not claimed.

## Pass criteria

- All 36 section 85 records validate, including five negation argument kinds, four nth formulas, and three empty-substring records with rebased part indices.
- Exact text/box colors, nine commands, one batch, and one draw call are reproduced by the C99 smoke.
- Three WPT inputs execute with exact target and non-target colors.
- Repeated bakes are byte-identical; invalid input fails without output; physical preorder is valid.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/selectors3_evidence.py --bake <athena_bake> --smoke <athena_selectors3_smoke> --check` reports zero changed files.

This case does not claim complete Selectors Level 3, full WPT execution, dynamic state invalidation, or browser-identical rendering.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_selectors3_smoke athena_selectors3_disabled_smoke --parallel 8
py -3 tools/selectors3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_selectors3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_selectors3_(smoke|disabled_smoke|corpus)$" --output-on-failure
```
