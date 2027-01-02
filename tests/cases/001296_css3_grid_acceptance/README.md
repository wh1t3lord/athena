# 001296 — CSS Grid Level 1 integrated acceptance

## What is tested

This case combines nested Grid layout, explicit nested track contributions, min-content and AUTO tracks, repeated fractional minmax tracks, spanning, auto margins, and order-modified overlap. The normative references are [track sizing](https://www.w3.org/TR/css-grid-1/#track-sizing-algorithm), [intrinsic contributions](https://www.w3.org/TR/css-grid-1/#intrinsic-contributions), and [order-modified painting](https://www.w3.org/TR/css-grid-1/#order-property).

The outer container uses two `minmax(40px,1fr)` columns and `auto 40px` rows with a 4px gap and `space-between`. Its nested 80px grid uses `min-content 1fr` and two AUTO rows. A definite overlay has `order:2`, while a two-column item is centered by automatic margins.

## Inputs

- [`acceptance.html`](input/acceptance.html), [`acceptance.css`](input/acceptance.css), and [`acceptance.athbake`](input/acceptance.athbake) — two nested containers, eight tracks, five items, and six glyphs.
- [`ahem.css`](input/ahem.css) and [`Ahem.ttf`](input/Ahem.ttf) — embedded font resources; transparent glyphs isolate layout and painting order.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`acceptance-v1.athb`](golden/acceptance-v1.athb), [`acceptance-v1.rgba`](golden/acceptance-v1.rgba), [`acceptance-v1.json`](golden/acceptance-v1.json), and [`acceptance-manifest.txt`](golden/acceptance-manifest.txt) — deterministic evidence.
- [`browser-acceptance.json`](golden/browser-acceptance.json) and [`browser-acceptance.png`](golden/browser-acceptance.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed track lists.

## Expected behavior

The package has **28,544 bytes**, 39 sections, two containers, eight tracks, five items, four clips, four text runs, six glyphs, eight commands, and six batches/draw calls. Package FNV-1a is `0x241D37DE`, RGBA FNV-1a is `0xFCA13005`, and loading performs two sequential reads.

Outer columns resolve to 158px each; outer rows resolve to 80px and 40px. Inner columns resolve to 32px and 126px; inner rows resolve to 48px and 32px. The nested item's explicit 80px height contributes to the outer AUTO row rather than being replaced by its text height. The bottom item is centered at (140,150), and the order-2 overlay paints over the nested top-left item.

Brave confirms all **6 named DOMRects**, **6/6 glyph positions**, computed track lists, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All six rectangles, six glyphs, resolved track sizes, and order records match.
- Explicit nested contributions, AUTO stretching, spanning, auto margins, and overlap match Brave.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_acceptance_smoke athena_css3_grid_acceptance_d3d11_smoke --parallel 8
py -3 tools/grid1_acceptance_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_acceptance_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_acceptance_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_acceptance" --output-on-failure
```

Upstream WPT inventory, vertical text intrinsic measurement, inline-axis baseline, and complete CSS Grid/WPT are subsequent work. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
