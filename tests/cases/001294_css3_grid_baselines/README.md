# 001294 — CSS Grid Level 1 baseline alignment

## What is tested

This case covers first and last baseline sets, shared baselines, baseline-driven track growth, last-group end alignment, and subsequent AUTO track stretching. The normative references are [baseline alignment](https://www.w3.org/TR/css-grid-1/#baseline-alignment) and [track stretching](https://www.w3.org/TR/css-grid-1/#algo-stretch).

The first container aligns 20px, 25px, and 15px Ahem items to a 20px baseline. The last container uses a two-line 20px item, a one-line 15px item, and a one-line 25px item. Its baseline group is 41px high and is placed at the end of a 100px stretched row.

## Inputs

- [`baselines.html`](input/baselines.html), [`baselines.css`](input/baselines.css), and [`baselines.athbake`](input/baselines.athbake) — two containers, eight tracks, six items, and eight glyphs.
- [`ahem.css`](input/ahem.css) and [`Ahem.ttf`](input/Ahem.ttf) — embedded font resources; transparent glyphs isolate baseline geometry.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`baselines-v1.athb`](golden/baselines-v1.athb), [`baselines-v1.rgba`](golden/baselines-v1.rgba), [`baselines-v1.json`](golden/baselines-v1.json), and [`baselines-manifest.txt`](golden/baselines-manifest.txt) — deterministic evidence.
- [`browser-baselines.json`](golden/browser-baselines.json) and [`browser-baselines.png`](golden/browser-baselines.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.

## Expected behavior

The package has **29,696 bytes**, 39 sections, two containers, eight tracks, six items, six clips, eight text runs, eight glyphs, fourteen commands, and twelve batches/draw calls. Package FNV-1a is `0x7E5D1F54`, RGBA FNV-1a is `0x1B3A0CE5`, and loading performs two sequential reads.

First-baseline items are positioned at Y=4, 0, and 8. Last-baseline items are positioned at Y=59, 83, and 75, with two-line glyphs at Y=59 and 79. `ATHENA_CSS3_GRID_ALIGNMENT_BASELINE` is 15 and `ATHENA_CSS3_GRID_ALIGNMENT_LAST_BASELINE` is 16; existing alignment record strides are unchanged.

Brave confirms all **8 named DOMRects**, **8/8 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All eight rectangles, eight glyphs, baseline modes, and resolved track sizes match.
- Baseline-driven growth, last-group end alignment, and AUTO stretching match Brave.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_baselines_smoke athena_css3_grid_baselines_d3d11_smoke --parallel 8
py -3 tools/grid1_baselines_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_baselines_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_baselines_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_baselines" --output-on-failure
```

Inline-axis baseline and writing-mode-aware logical alignment are subsequent work. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
