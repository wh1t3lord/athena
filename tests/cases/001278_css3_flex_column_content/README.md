# 001278 — CSS Flexible Box Level 1 column intrinsic block size

## What is tested

This case covers `flex-basis: min-content` and `flex-basis: max-content` in column flex containers, specified-height independence, explicit min/max clamps, block extent across soft-wrapped text runs, and final glyph reflow. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/#flex-basis-property) and [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/#intrinsic-sizes).

Every item contains `AB CD` in a 40px-wide stretched item. Both intrinsic block sizes are 32px in this profile: the text occupies two 16px lines. This distinguishes block sizing from the horizontal 32px min-content and 80px max-content widths covered by case `001277`.

## Inputs

- [`column.html`](input/column.html), [`column.css`](input/column.css), and [`column.athbake`](input/column.athbake) — six column containers/items with embedded Ahem resources.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`column-v1.athb`](golden/column-v1.athb), [`column-v1.rgba`](golden/column-v1.rgba), [`column-v1.json`](golden/column-v1.json), and [`column-manifest.txt`](golden/column-manifest.txt) — deterministic executable evidence.
- [`browser-column.json`](golden/browser-column.json) and [`browser-column.png`](golden/browser-column.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed styles and per-character metrics.

## Expected behavior

The package has **32,064 bytes**, 37 sections, six containers/items, six ordered clips, 18 text runs, and 30 glyphs. It contains 24 commands and 12 batches/draw calls. Package FNV-1a is `0x26349C5B`, RGBA FNV-1a is `0xA1156A85`, and loading performs two sequential reads.

Min-content and max-content items are **40×32px**. A specified `height:10px` does not replace either intrinsic basis. An explicit minimum raises min-content to **48px**, and an explicit maximum clamps max-content to **12px**. All items remain 40px wide through cross-axis stretch.

Block extent is measured from the top of the first text run to the bottom of the last run. A standalone whitespace run on the same line does not create a third line; the previous implementation incorrectly produced 48px for the basic items.

Brave confirms all **12 named DOMRects**, **30/30 glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, embedded Ahem resources remain unchanged, and both invalid manifests are rejected.

## Pass criteria

- All 12 rectangles, 30 glyphs, basis kinds, zero numeric fields, and ordered clips match.
- Column min/max-content, specified-height independence, and both clamp directions produce the exact expected sizes.
- Package and RGBA identities reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches the reference backend.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_column_content_smoke athena_css3_flex_column_content_d3d11_smoke --parallel 8
py -3 tools/flexbox1_column_content_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_column_content_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_column_content_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_column_content" --output-on-failure
```

Nested intrinsic contributions, general vertical writing modes, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
