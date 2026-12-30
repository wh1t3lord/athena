# CSS2.1 revision-delta profile

## Scope and binary contract

`ATHENA_CSS21_ENABLED` defaults to 1. Feature 84, `ATHENA_FEATURE_CSS_2_1`, also has an independent extended runtime switch. A `css-profile css2.1` manifest opts into revision deltas with `css21`; the shared `css2-*` directives accept both CSS2.0 and CSS2.1 profiles, so each revision uses the same bounded module implementation with revision-specific behavior.

Optional section 78 is version 1 with 12-byte `athena_css21_delta_t` records. Records contain the node, optional system-font keyword ID, inline-block display flag, white-space mode, list type, volume/azimuth keywords, caption-suppression/list-item flags, and zero reserved bytes. `athena_css21_delta` validates sorted unique nodes, string IDs, enum ranges, flags, and reserved bytes. Compile-off returns `ATHENA_STATUS_NOT_COMPILED`; a runtime-disabled feature rejects the section before rendering.

## Implemented revision changes

- `display:inline-block` participates in inline flow with block-container layout. The fixture covers fixed dimensions and the empty-box bottom baseline. The bounded line-box model includes a 3px descent at font-size 16; unrestricted nested atomic-inline and baseline conformance is later work.
- `white-space: pre-wrap` preserves spaces/newlines and permits wrapping. `pre-line` collapses spaces and preserves newlines.
- `decimal-leading-zero`, `lower-greek`, `armenian`, `georgian`, `lower-latin`, and `upper-latin` extend the existing decimal, Roman, and alpha marker paths. Armenian/Georgian values above 9999 fall back to decimal. The full counter-style registry and every possible range are outside this stage.
- `font: caption/icon/menu/message-box/small-caption/status-bar` records the system keyword. Basic family fallback is used; OS-dependent font metrics are not serialized as universal values.
- `azimuth:leftwards/rightwards` and the five `volume` keywords use the shared 40-byte aural record. Volume keywords use the formerly reserved field; CSS2.0 writers keep it zero. CSS2.1 `speak:digits`, `literal-punctuation`, and `no-punctuation` are ignored without replacing the previous valid declaration.
- `caption-side:left/right`, `font-size-adjust`, `font-stretch`, `text-shadow`, `page`, `marker-offset`, `@page size`, and `@page marks` are suppressed only for CSS2.1. CSS2.0 packages preserve their existing records and layout.
- Percentage page margins resolve horizontally against page width and vertically against page height, including pseudo-context merging and auto-width recalculation. Percent and unitless-zero parsing rejects trailing garbage.

Invalid `display` values use declaration suppression instead of aborting CSS2.0 layout. This is required for the same source to demonstrate the CSS2.0/CSS2.1 inline-block revision difference.

## Evidence

Case `001225_css21_delta` produces a deterministic 20,160-byte, 30-section package with FNV-1a `0x3271D142`. It contains 46 delta records, 102 DOM nodes, 37 rules, 45 boxes, 51 runs, 71 glyphs, 53 commands, three batches, and two pages. Default and compile-disabled C99 smoke cover direct rendering, malformed and duplicate records, independent switches, and two opens with two sequential reads each.

Brave 159.1.101.68 at 640×480 and DPR 1 confirms 11 computed values. Thirteen explicit deltas cover three Chromium `speak` extensions, four removed font/page properties, and six host system-font families. Nineteen of 20 print-adjusted geometry components match; content width is the sole geometry delta. Nine normalized glyph-Y comparisons match. Independent RGBA has FNV-1a `0xD62881D5`; 10,099 pixels differ from the screen capture, so no raster-identity claim is made.

The aggregate validator repeats the bake, rejects three invalid manifests, checks the CSS2.0 comparison, validates physical preorder, runs C99 rendering, and compares all committed identities. Full CSS2.1 acceptance, table/generated-content deltas, the complete W3C suite, and full browser layout remain pending.

```sh
py -3 tools/css21_delta_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css21_delta_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css21_delta_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
