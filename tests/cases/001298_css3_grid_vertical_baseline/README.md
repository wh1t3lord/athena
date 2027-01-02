# 001298 — CSS Grid Level 1 vertical intrinsic sizing and baseline groups

## What is tested

This case executes the behavior of pinned WPT [`grid-align-baseline-001.html`](https://github.com/web-platform-tests/wpt/blob/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-grid/alignment/grid-align-baseline-001.html) at revision `4ad746aa56904f76f7ae069c404c66de1e30564d`. The unmodified upstream source is retained in `001297_css3_grid_upstream/input/upstream`. The localized fixture moves its rules into the shared CSS pipeline, assigns deterministic IDs, uses equivalent hex colors, and makes glyph ink transparent so the raster gate measures backgrounds and the border independently of font rasterization.

The test covers `grid-auto-flow: column`, vertical text intrinsic contributions, automatic inline container extent, mixed `vertical-lr`/`vertical-rl` items, first/last baseline preferences, compatible baseline-sharing groups, physical fallback alignment, margins, and padding.

## Inputs

- [`baseline.html`](input/baseline.html), [`baseline.css`](input/baseline.css), and [`baseline.athbake`](input/baseline.athbake) — localized executable input.
- [`ahem.css`](input/ahem.css) and [`Ahem.ttf`](input/Ahem.ttf) — deterministic font metrics for geometry checks.
- [`browser-baseline.json`](golden/browser-baseline.json) and [`browser-baseline.png`](golden/browser-baseline.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.
- [`baseline-v1.athb`](golden/baseline-v1.athb), [`baseline-v1.rgba`](golden/baseline-v1.rgba), [`baseline-v1.json`](golden/baseline-v1.json), and [`baseline-manifest.txt`](golden/baseline-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

The target is **206×666** and has one 200px row with columns **100, 150, 80, 100, 150, 80px**. Item rectangles are `(123,3,60,100)`, `(108,103,60,150)`, `(129,253,32,80)`, `(23,333,60,100)`, `(38,433,60,150)`, and `(45,583,32,80)`. All seven DOMRects and all 60 glyph positions match Brave.

Items 0–2 form a compatible physical-end baseline-sharing group; items 3–5 form a physical-start group. Opposite block-flow directions participate together when their first/last preferences are opposite. The resulting upstream relative X offsets are exactly **120, 105, 126, 20, 35, 42px**.

The package has **31,936 bytes**, 41 sections, one container, seven tracks, six items, twelve text runs, 60 glyphs, nineteen commands, thirteen batches, and eleven visible draw calls. Loading performs two sequential reads. Package FNV-1a is `0xC2506FA8`; RGBA FNV-1a is `0xEA490625`. Brave confirms **0 differing pixels / 307,200** for transparent-glyph backgrounds and the border. D3D11 and reference RGBA/statistics match exactly. Visible glyph rasterization is outside this case's raster scope; glyph geometry is checked explicitly.

## Pass criteria

- Container flow, placement, track sizes, item alignment records, all DOMRects, and all glyph positions match the values above.
- Repeated, reversed-source-order, and CRLF bakes are byte-identical; both invalid manifests are rejected.
- Package/RGBA identities reproduce, browser pixels are exact within the documented raster scope, and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_vertical_baseline_smoke athena_css3_grid_vertical_baseline_d3d11_smoke --parallel 8
py -3 tools/grid1_vertical_baseline_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_vertical_baseline_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_vertical_baseline_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_vertical_baseline" --output-on-failure
```

Complete CSS Grid/WPT and general visible-font raster parity remain subsequent work. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
