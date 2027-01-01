# 001280 — CSS Flexible Box Level 1 mixed inline sequences

## What is tested

This case covers direct text mixed with inline-block children, inline-block box model, trailing collapsed spaces, two inline-block siblings, baseline alignment, wrapping, and visible overflow beyond the parent's bottom edge. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/#intrinsic-sizes), [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/#intrinsic-sizes), and [CSS Overflow Module Level 3](https://www.w3.org/TR/css-overflow-3/#overflow-properties).

The fixtures cover six independent sequences: `AB ` + `CD` + ` EF`, the same sequence with a padded/bordered inline-block, and `AB CD` + `EFGH` inline-block siblings. Every glyph is transparent, so the raster assertion isolates backgrounds and borders while per-owner metrics check text layout independently.

## Inputs

- [`inline.html`](input/inline.html), [`inline.css`](input/inline.css), and [`inline.athbake`](input/inline.athbake) — six containers/items and their inline children with embedded Ahem resources.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`inline-v1.athb`](golden/inline-v1.athb), [`inline-v1.rgba`](golden/inline-v1.rgba), [`inline-v1.json`](golden/inline-v1.json), and [`inline-manifest.txt`](golden/inline-manifest.txt) — deterministic executable evidence.
- [`browser-inline.json`](golden/browser-inline.json) and [`browser-inline.png`](golden/browser-inline.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed styles and per-character metrics.

## Expected behavior

The package has **35,904 bytes**, 38 sections, six containers/items, eight ordered clips, 24 text runs, and 52 glyphs. It contains 40 commands and 32 batches/draw calls. Package FNV-1a is `0xF9C11252`, RGBA FNV-1a is `0xBD79BF85`, and loading performs two sequential reads.

Mixed min/max widths are **32/128px**. Padding and border produce **38/134px**. Inline-block siblings produce **64/160px**. Trailing collapsed whitespace is excluded from an inline-block's shrink-to-fit width but retained as inter-element spacing. Padded inline-block text aligns the direct-text baseline by 3px.

The second min-blocks inline-block extends from Y=132 through Y=148 while the flex item ends at Y=140. `overflow: visible` must leave all 512 pixels in that 64×8 area green. Background-only clips are suppressed for marked inline sequences when both overflow modes are visible; actual overflow clips remain supported.

Brave confirms all **20 named DOMRects**, **40/40 non-whitespace glyph positions** by owner and codepoint, computed basis keywords, and **0 differing pixels / 307,200**. Twelve whitespace records are reviewed separately, including one zero-area collapsed record. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, embedded Ahem resources remain unchanged, and both invalid manifests are rejected.

## Pass criteria

- All 20 rectangles, 40 non-whitespace glyphs, basis kinds, layout flags, and ordered clips match.
- Inline sums, trailing-space contribution, baseline, wrapping, and visible overflow produce the exact expected geometry and pixels.
- Package and RGBA identities reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches the reference backend.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_inline_sequence_smoke athena_css3_flex_inline_sequence_d3d11_smoke --parallel 8
py -3 tools/flexbox1_inline_sequence_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_inline_sequence_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_inline_sequence_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_inline_sequence" --output-on-failure
```

Deep nested inline sequences, general vertical writing modes, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
