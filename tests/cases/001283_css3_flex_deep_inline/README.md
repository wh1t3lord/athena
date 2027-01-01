# 001283 — CSS Flexible Box Level 1 deep inline interactions

## What is tested

This case covers nested inline-block contributions to flex `min-content` and `max-content` sizes, nested padding/border, trailing-space accounting, baseline placement, shrink-to-fit wrapping, and nested block text in vertical writing mode. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/#intrinsic-sizes), [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/#intrinsic-sizes), [CSS Inline Layout Level 3](https://www.w3.org/TR/css-inline-3/), and [CSS Writing Modes Level 3](https://www.w3.org/TR/css-writing-modes-3/).

The horizontal max-content item is 150px wide. Its padded outer inline-block is 70×22px and contains a 32×16px nested inline-block. The min-content item is 38px wide; its outer inline-block wraps to 38×38px and the following sibling starts at Y=54. Vertical nested max/min-content items are 86px and 38px high, including the child's padding and border.

## Inputs

- [`deep.html`](input/deep.html), [`deep.css`](input/deep.css), and [`deep.athbake`](input/deep.athbake) — two deep inline sequences and two nested vertical items with embedded Ahem resources.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`deep-v1.athb`](golden/deep-v1.athb), [`deep-v1.rgba`](golden/deep-v1.rgba), [`deep-v1.json`](golden/deep-v1.json), and [`deep-manifest.txt`](golden/deep-manifest.txt) — deterministic executable evidence.
- [`browser-deep.json`](golden/browser-deep.json) and [`browser-deep.png`](golden/browser-deep.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed styles and per-character metrics.

## Expected behavior

The package has **34,176 bytes**, 39 sections, four containers/items, eight ordered clips, 16 text runs, and 28 glyphs. It contains 32 commands and 26 batches/draw calls. Package FNV-1a is `0x13DCA029`, RGBA FNV-1a is `0xB06B3545`, and loading performs two sequential reads.

The baker measures nested inline sequences bottom-up over the preorder DOM range, resolves shrink-to-fit widths and auto heights, and then performs preorder placement. It uses existing layout records and no recursion, secondary layout tree, persistent cache, or binary record extension. A trailing whitespace run is counted once even when the text builder associates it with the preceding inline-block.

Brave confirms all **16 named DOMRects**, **20/20 non-whitespace glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. Eight whitespace records, including one collapsed zero-area record, are reviewed separately. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All 16 rectangles, 28 deterministic glyph positions, four basis kinds, ordered clips, and inline-sequence flags match.
- Nested min/max-content contributions include text, padding, and border exactly once; vertical nested heights are 86px and 38px.
- Package and RGBA identities reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches the reference backend.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_deep_inline_smoke athena_css3_flex_deep_inline_d3d11_smoke --parallel 8
py -3 tools/flexbox1_deep_inline_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_deep_inline_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_deep_inline_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_deep_inline" --output-on-failure
```

This is an executable acceptance case for the bounded deep-inline and nested-vertical profile. General writing-mode inline layout, full Flexbox Level 1, and full WPT are not claimed. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
