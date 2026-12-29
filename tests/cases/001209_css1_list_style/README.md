# 001209 — CSS1 list-style

## What is tested

This case validates all CSS1 `list-style-type` values (`disc`, `circle`, `square`, `decimal`, `lower-roman`, `upper-roman`, `lower-alpha`, `upper-alpha`, and `none`), embedded and missing `list-style-image`, `inside`/`outside` positioning, shorthand reset and ordering, invalid declaration suppression, explicit inheritance, and default inheritance.

Optional section 58 version 1 contains 61 eight-byte `{node_index, image_id, image_resource, type, position}` records. Optional section 54 advertises display feature 66 and list-style feature 68 with optional word `0x0014`. The record preserves the URL string and resolved resource independently, so a missing image falls back to the computed type without reparsing at runtime.

Brave Browser 159.1.101.68 supplies computed values, rectangles, and per-character Range geometry at 640×900, DPR 1. All 58 type values, 58 position values, 58 image values, and all 232 box-geometry components match. All 33 normal glyph-Y checks match; normal glyph X reports 28 exact and five documented text-marker metric deltas. All four 1×1 BMP pixels match exactly.

## Inputs

- [`list.html`](input/list.html) — nine list types, ordinal sequences, images, positioning, shorthand, invalid values, and inheritance.
- [`list.css`](input/list.css) — longhands, shorthand orders/resets, valid `none` combinations, and invalid numeric values.
- [`list.athbake`](input/list.athbake) — HTML5 document, CSS1 profile, display/list-style directives, and embedded BMP dependency.
- [`pixel.bmp`](input/pixel.bmp) — 58-byte uncompressed 24-bit 1×1 BMP with RGBA `0x40C080FF`.
- [`browser-list.json`](golden/browser-list.json) — real Brave computed values, rectangles, and Range geometry.
- [`browser-list.png`](golden/browser-list.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`list-v1.athb`](golden/list-v1.athb) — deterministic 19,904-byte package with 31 sections.
- [`list-v1.rgba`](golden/list-v1.rgba) — Athena 640×900 reference RGBA output.
- [`list-v1.json`](golden/list-v1.json) and [`list-manifest.txt`](golden/list-manifest.txt) — reproducible evidence and identities.

The normative references are CSS1 [`list-style-type`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#list-style-type), [`list-style-image`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#list-style-image), [`list-style-position`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#list-style-position), and [`list-style`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#list-style).

## Expected behavior

Unordered markers use U+2022 disc, U+25E6 circle, and U+25AA square. Decimal markers use `1.`, `2.`; lower/upper alpha use `a.`, `b.` and `A.`, `B.`; lower/upper roman use `i.`, `ii.`, `iii.`, `iv.` and their uppercase equivalents. `none` suppresses the marker when no displayable image exists.

An available image replaces the text marker. A missing URL preserves its string ID but has an invalid resolved resource and falls back to the computed type. `list-style:none url(pixel.bmp)` displays the image despite `none` type; the same declaration with a missing URL emits no marker.

Outside markers preserve the content origin. Inside text markers start at the content origin and include their trailing spacing before content. Inside image markers advance content by the basic marker advance; both inside image cases have exact content X=48 in Athena and Brave.

The shorthand resets omitted values, accepts all component orders and valid `none` combinations, and updates independent longhand priorities. Later longhands override the shorthand. Entire invalid declarations are suppressed. The invalid fixture uses numeric `123` because current Chromium accepts a custom identifier such as `bogus` as a list-type name.

The output contains 25 text marker runs with 54 glyphs, four image commands, and 33 normal text runs: 62 commands in nine batches and nine draw calls. C99 smoke validates all records, codepoints, marker ownership, image coordinates and pixels, malformed records, two reads, and runtime switching. Compile-disabled feature 68 returns `NOT_COMPILED` and rejects section 58.

## Pass criteria

- All 58 computed type, position, and image values match; all 232 geometry components match.
- All 33 normal glyph-Y checks match, with 28 exact and five documented glyph-X deltas.
- All 25 text marker sequences and 54 marker glyphs are exact; all four image pixels match.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- Raster comparison records 5,510 different pixels and does not claim browser-identical fallback marker contours.
- `tools/css1_list_style_evidence.py --bake <athena_bake> --smoke <athena_css1_list_style_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_list_style_smoke athena_css1_list_style_disabled_smoke -j 4
py -3 tools/css1_list_style_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_list_style_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_list_style_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
