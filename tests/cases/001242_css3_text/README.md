# 001242 — CSS Text Level 3

## What is tested

This case covers `overflow-wrap`, `word-wrap`, `word-break`, `line-break`, and `tab-size`: inheritance and CSS-wide keywords, bounded whole-word and emergency glyph wrapping, nowrap suppression, inline block-container constraints, numeric/absolute/zero tab stops, and invalid-value suppression.

Feature 96 adds 16-byte computed records in section 93 and 8-byte soft-wrap records in section 94. Each break record points to a real glyph carrying `ATHENA_LAYOUT_GLYPH_LINE_BREAK`. Forced `<br>` handling is separate from soft wrapping. Lookup uses validated linear records without parsing or allocation.

## Inputs

- [`text.html`](input/text.html) and [`text.css`](input/text.css) — 17 targets covering normal, keep-all, break-all, break-word, anywhere, nowrap, initial, unset, alias, legacy word-break, and six tab variants.
- [`text.athbake`](input/text.athbake) — deterministic Text3 manifest.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected manifest configurations.
- [`wpt/`](input/wpt/) — byte-exact `tab-size-integer-001.html`, `overflow-wrap-002.html`, and `word-break-break-all-inline-001.html` inputs.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 3,236 `css/css-text` blobs with supported/pending/excluded status and Git identities.
- [`text-v1.athb`](golden/text-v1.athb) and [`text-v1.rgba`](golden/text-v1.rgba) — the 12,160-byte package and reference raster.
- [`upstream-tab-v1.athb`](golden/upstream-tab-v1.athb), [`upstream-nowrap-v1.athb`](golden/upstream-nowrap-v1.athb), and [`upstream-inline-v1.athb`](golden/upstream-inline-v1.athb) — upstream packages.
- [`browser-text.json`](golden/browser-text.json) and [`browser-text.png`](golden/browser-text.png) — real Brave capture at 640×480 and DPR 1.
- [`text-v1.json`](golden/text-v1.json) and [`text-manifest.txt`](golden/text-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The package contains 17 computed records, nine soft breaks, and 165 glyphs. Normal/keep-all content wraps at spaces without splitting a Latin word. `break-all`, `break-word`, and `anywhere` permit emergency glyph wrapping only when white-space allows it. `nowrap` creates no break record.

Tab tests produce following-B positions of 32px, 20px, 8px, 32px, 32px, and 32px for number 4, length 20px, zero, inherit, invalid declarations, and 2em respectively. A zero-sized tab has no advance. The upstream inline input places six glyphs on the first line and four on the second; its explicit `<br>` does not create a soft-break record.

## Environment and references

The normative source is [CSS Text Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-text-3/Overview.html), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-text`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-text), tree `098812c1928522272ee644e30dbcb3a2684c8544`. Three inputs execute; 2,039 remain pending and 1,194 are excluded with reasons. Inventory FNV-1a is `0xEA56EBF0`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All 17 computed profiles match. Three geometry records and two absolute tab-stop X positions match exactly; 14 line/auto-height and four font-advance deltas are explicit. The full-raster difference is 32,973 channel bytes.

The implementation uses a bounded Latin-word profile and baked 0.5em space advance. Complete UAX#14, grapheme-cluster shaping, min-content intrinsic sizing, full WPT execution, and browser-identical text rasterization are not claimed.

## Pass criteria

- All 17 computed records and nine break links validate values, owners, flags, ordering, and C99 lookup.
- Normal/keep-all, emergency, inline, nowrap, and six tab geometries match the executable expectations.
- All three upstream packages pass their computed and glyph behavior assertions.
- Repeated bakes are byte-identical; both invalid manifests fail without output; malformed records are rejected.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/text3_evidence.py --bake <athena_bake> --smoke <athena_css3_text_smoke> --upstream-smoke <athena_css3_text_upstream_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_text_smoke athena_css3_text_disabled_smoke athena_css3_text_upstream_smoke --parallel 8
py -3 tools/text3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_text_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_text_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_text" --output-on-failure
```
