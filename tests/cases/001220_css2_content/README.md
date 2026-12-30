# 001220 — CSS2 generated content and counters

## What is tested

This case validates CSS2 `:before`/`:after`, string literals and escapes, `attr()`, `counter()`, `counters()`, `counter-reset`, `counter-increment`, all four quote keywords, `none`, `normal`, `inherit`, and `display:marker` with `marker-offset`. It also checks selector specificity, nested counter scopes, after-pass increments, suppression, physical preorder, malformed records, and independent compile/runtime switches.

Stable feature 79, `ATHENA_FEATURE_CSS_2_CONTENT`, is controlled by default-on `ATHENA_CSS2_CONTENT_ENABLED` and an extended runtime switch. Section 54 advertises optional word `0x8000`. Section 71 version 1 stores 13 20-byte content records; section 72 version 1 stores nine 16-byte counter snapshots. Generated strings are resolved during baking into existing text/glyph sections, so matched loading performs no pseudo-DOM construction or content parsing.

## Inputs

- [`content.html`](input/content.html) — ordered list items, attributes, quote and inheritance targets, and a marker list item.
- [`content.css`](input/content.css) — generated strings, attributes, counters, quote pairs, suppression, inheritance, and marker declarations.
- [`content.athbake`](input/content.athbake) — CSS2 content opt-in for a 640×480 semantic/layout/paint package.
- [`invalid.athbake`](input/invalid.athbake) — rejected feature directive with an unexpected argument.
- [`content-v1.athb`](golden/content-v1.athb) — 9,408-byte package with 26 sections and FNV-1a `0xA8E13BBB`.
- [`browser-content.json`](golden/browser-content.json) and [`browser-content.png`](golden/browser-content.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`, with pseudo computed content and Range metrics.
- [`content-v1.rgba`](golden/content-v1.rgba) — deterministic reference output with FNV-1a `0x89F5FCE5`.
- [`content-v1.json`](golden/content-v1.json) and [`content-manifest.txt`](golden/content-manifest.txt) — aggregate evidence and identities.

Normative references are CSS2 [`content`](https://www.w3.org/TR/1998/REC-CSS2-19980512/generate.html#propdef-content), [`counter-reset`](https://www.w3.org/TR/1998/REC-CSS2-19980512/generate.html#propdef-counter-reset), [`counter-increment`](https://www.w3.org/TR/1998/REC-CSS2-19980512/generate.html#propdef-counter-increment), [`quotes`](https://www.w3.org/TR/1998/REC-CSS2-19980512/generate.html#propdef-quotes), and [`marker-offset`](https://www.w3.org/TR/1998/REC-CSS2-19980512/generate.html#propdef-marker-offset).

## Expected behavior

The first three items generate `1:-2:First[4.2]A!`, `3:-2:Second[4]B!`, and `4:-2:Third[4]C!`. The first after-pass increments `item`, so its final value is 2. The nested counter is 2 inside the first item and 4 in the following items. A later list item starts a fresh scope with `item=1` after the original list scope ends.

The quote sequence is `<Q<<N>>>Q`, covering open, close, no-open, and no-close quote keywords. `none` and `normal` produce suppressed records without runs. Pseudo `content:inherit` resolves against the parent's ordinary `content` value, not the parent's `::before`; the child is therefore suppressed, matching Chromium. The marker `*` is placed 8px before the principal text at `x=-16`, producing `*M!` in visual order.

The complete sequence is 63 codepoints in 43 text runs and 43 commands in one draw call. Brave matches all 13 computed content values, 10 counter reset/increment values, one quote list, 44 owner-rectangle components, and all 63 codepoints. `marker-offset` has one documented delta because Chromium omits the property. Two direct glyph-X positions match and five differ; seven direct glyph-Y positions differ because of fallback font and Range metrics. Raster comparison reports 4,679 different pixels and does not claim identical contours.

## Pass criteria

- All content records reference valid declaration/rule/pseudo ranges and all generated text has a valid owner and precomputed run range.
- Counter snapshots preserve source-order reset/increment values, nested scopes, after-pass behavior, and scope expiration.
- Repeated bakes are byte-identical; invalid directive input fails without output; legacy manifests omit sections 54, 71, and 72.
- C99 default and compile-disabled smoke cover malformed content/counter records, runtime switching, two sequential reads, and `NOT_COMPILED` behavior.
- `tools/css2_content_evidence.py --bake <athena_bake> --smoke <athena_css2_content_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_content_smoke athena_css2_content_disabled_smoke -j 4
py -3 tools/css2_content_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_content_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_content_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
