# 001281 — CSS Flexible Box Level 1 vertical intrinsic sizing

## What is tested

This case covers min/max-content in `vertical-lr` and `vertical-rl` writing modes for both row and column flex containers. It checks intrinsic main sizes and physical glyph placement after the Writing Modes transform. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/#intrinsic-sizes), [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/#intrinsic-sizes), and [CSS Writing Modes Level 3](https://www.w3.org/TR/css-writing-modes-3/).

Every item contains `AB CD`. In vertical rows, min-content produces 32px height and max-content produces 80px height. In vertical columns, both items stretch to 32px width and 60px height. This covers different physical main axes without changing the existing item record layout.

## Inputs

- [`vertical.html`](input/vertical.html), [`vertical.css`](input/vertical.css), and [`vertical.athbake`](input/vertical.athbake) — six vertical containers/items with embedded Ahem resources.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`vertical-v1.athb`](golden/vertical-v1.athb), [`vertical-v1.rgba`](golden/vertical-v1.rgba), [`vertical-v1.json`](golden/vertical-v1.json), and [`vertical-manifest.txt`](golden/vertical-manifest.txt) — deterministic executable evidence.
- [`browser-vertical.json`](golden/browser-vertical.json) and [`browser-vertical.png`](golden/browser-vertical.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed styles and per-character metrics.

## Expected behavior

The package has **32,512 bytes**, 38 sections, six containers/items, six ordered clips, 18 text runs, and 30 glyphs. It contains 24 commands and 12 batches/draw calls. Package FNV-1a is `0x27857940`, RGBA FNV-1a is `0x1D57BDC5`, and loading performs two sequential reads.

Vertical-lr rows place glyphs in increasing X columns. Vertical-rl rows use the physical right edge: the first three glyphs are at X=224 or X=324, and the next two are at X=208 or X=324 respectively. A pre-transform X adjustment was rejected because it changed the final Y; the final implementation applies the scoped correction after the Writing Modes transform.

Brave confirms all **12 named DOMRects**, **30/30 glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, embedded Ahem resources remain unchanged, and both invalid manifests are rejected.

## Pass criteria

- All 12 rectangles, 30 glyphs, basis kinds, zero numeric fields, and ordered clips match.
- Vertical-lr/rl row and column main sizes and physical glyph coordinates match the browser.
- Package and RGBA identities reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches the reference backend.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_vertical_intrinsic_smoke athena_css3_flex_vertical_intrinsic_d3d11_smoke --parallel 8
py -3 tools/flexbox1_vertical_intrinsic_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_vertical_intrinsic_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_vertical_intrinsic_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_vertical_intrinsic" --output-on-failure
```

Nested vertical intrinsic contributions, vertical static positioning, deep inline sequences, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
