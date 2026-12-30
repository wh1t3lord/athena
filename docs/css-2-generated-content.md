# CSS2 generated content and counters

## Feature and binary model

Stable feature 79, `ATHENA_FEATURE_CSS_2_CONTENT`, is controlled by default-on `ATHENA_CSS2_CONTENT_ENABLED` and an independent extended runtime switch. The `css2-content` manifest directive requires `css-profile css2`; section 54 advertises optional word `0x8000`.

Section 71 version 1 stores 20-byte records with owner, declaration, rule, pseudo flags, first/count text and glyph ranges, signed-Q4 marker offset, and reserved data. Section 72 version 1 stores 16-byte counter snapshots with update node, declaration, scope node, signed value, declaration-relative name range, flags, and reserved data. Names remain byte ranges in existing strings, so baking does not intern additional strings.

C99 `athena_css2_content` validates declaration/rule/pseudo and run ranges. `athena_css2_counter` matches a caller name against declaration byte ranges and selects the latest value in the nearest active scope. Compile-disabled lookups return `NOT_COMPILED`; compile-disabled semantic/layout opening rejects both sections.

## Baking and counter scopes

Single- and double-colon before/after selectors are supported. Pseudo declarations do not leak into the originating element's ordinary style; the winning content declaration uses the existing specificity/origin priority. Strings and escapes, `attr()`, `counter()`, `counters()`, quote keywords, `none`, `normal`, and `inherit` are resolved offline into existing text/glyph arrays.

Counter processing is one iterative preorder pass. Reset creates or replaces a counter at the current scope, increment updates the nearest active counter, and entering a subsequent node after a subtree ends expires that scope. Only changed snapshots are serialized. `counter()` uses the nearest matching value; `counters()` walks active scopes from outer to inner and inserts the requested separator.

`content:inherit` follows the parent's ordinary `content` declaration. It does not inherit the parent's `::before` pseudo declaration; with no ordinary declaration the generated content is suppressed, matching Chromium. `display:marker` and signed-Q4 `marker-offset` position generated marker runs without a separate pseudo-DOM.

## Evidence and limits

Case `001220_css2_content` contains 33 DOM nodes, 17 rules, 13 boxes, 43 text runs, 63 glyphs, and 43 commands in one batch/draw call. The 9,408-byte, 26-section package has FNV-1a `0xA8E13BBB`; reference RGBA is `0x89F5FCE5`.

Brave 159.1.101.68 matches all 13 computed content values, 10 counter reset/increment values, one quote list, 44 owner-rectangle components, and all 63 codepoints. Marker offset has one documented delta. Two direct glyph-X positions match and five differ; seven direct glyph-Y positions differ due to fallback font and Range metrics. Raster comparison reports 4,679 pixel deltas.

Decimal is the only generated counter style in this stage. Independent pseudo font/style cascade, other counter styles, full CSS2 acceptance, and browser-identical typography are outside the scoped claim.

```sh
py -3 tools/css2_content_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_content_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_content_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Five CSS2.0 property rows (`content`, `counter-increment`, `counter-reset`, `quotes`, `marker-offset`) and three behavior rows (`generated-content`, `counters`, `quotes`) link to this evidence.
