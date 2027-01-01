# 001279 — CSS Flexible Box Level 1 nested intrinsic contributions

## What is tested

This case covers nested min/max-content contributions, child padding and border, specified siblings, a nested maximum size, column contribution sums, final child relayout, and inherited text clips. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/#intrinsic-sizes) and [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/#intrinsic-sizes).

Each text child contains `AB CD`, has 4px padding, and a 2px green border. Its intrinsic content widths are 32px min-content and 80px max-content; the box-model contribution adds 12px on each axis. A 70px fixed sibling checks specified contributions, `max-width: 40px` checks clamping, and two column children check block-size summation.

## Inputs

- [`nested.html`](input/nested.html), [`nested.css`](input/nested.css), and [`nested.athbake`](input/nested.athbake) — six containers/items and their nested children with embedded Ahem resources.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`nested-v1.athb`](golden/nested-v1.athb), [`nested-v1.rgba`](golden/nested-v1.rgba), [`nested-v1.json`](golden/nested-v1.json), and [`nested-manifest.txt`](golden/nested-manifest.txt) — deterministic executable evidence.
- [`browser-nested.json`](golden/browser-nested.json) and [`browser-nested.png`](golden/browser-nested.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed styles and per-character metrics.

## Expected behavior

The package has **35,520 bytes**, 38 sections, six containers/items, eight ordered clips, 19 text runs, and 31 glyphs. It contains 34 commands and 22 batches/draw calls. Package FNV-1a is `0x307A431A`, RGBA FNV-1a is `0x3DB29285`, and loading performs two sequential reads.

The single-child min/max items are **44px** and **92px** wide. A 70px specified sibling raises the min-multi item to **70px**, while max-multi remains **92px**. The nested `max-width: 40px` produces a **52px** border-box item. The column item is **40×72px**, with child rectangles **40×28** and **40×44** at Y=150 and Y=178.

Nested children are resized and reflowed after flex sizing. Padding/border contributes exactly once through the sizing clamp. A following specified sibling is positioned after the actual child height. Parent reflow does not overwrite child glyph coordinates, and every text command inherits the nearest ancestor clip consistently with its batch key.

Brave confirms all **21 named DOMRects**, **31/31 glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, embedded Ahem resources remain unchanged, and both invalid manifests are rejected.

## Pass criteria

- All 21 rectangles, 31 glyphs, basis kinds, zero numeric fields, ordered clips, and inherited text clips match.
- Child box model, specified siblings, nested clamp, and column sums produce the exact expected geometry.
- Package and RGBA identities reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches the reference backend.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_nested_content_smoke athena_css3_flex_nested_content_d3d11_smoke --parallel 8
py -3 tools/flexbox1_nested_content_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_nested_content_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_nested_content_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_nested_content" --output-on-failure
```

Deep inline sequences, general vertical writing modes, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
