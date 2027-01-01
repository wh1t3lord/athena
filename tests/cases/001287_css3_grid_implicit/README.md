# 001287 — CSS Grid Level 1 fixed implicit tracks

## What is tested

This case covers positive out-of-range row/column placement, fixed `grid-auto-columns` and `grid-auto-rows`, automatic creation of implicit rows in row flow, contiguous expanded track records, and independent fully-automatic placement cursors. The normative references are [CSS Grid implicit grids](https://www.w3.org/TR/css-grid-1/#implicit-grids) and [automatic placement](https://www.w3.org/TR/css-grid-1/#auto-placement-algo).

Three containers exercise rows 4–5, columns 4–5, a two-column definite row, and five fully automatic items in a three-column single-row grid. Implicit rows are 15px high and implicit columns are 35px wide.

## Inputs

- [`implicit.html`](input/implicit.html), [`implicit.css`](input/implicit.css), and [`implicit.athbake`](input/implicit.athbake) — three containers, 22 expanded tracks, and twelve items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`implicit-v1.athb`](golden/implicit-v1.athb), [`implicit-v1.rgba`](golden/implicit-v1.rgba), [`implicit-v1.json`](golden/implicit-v1.json), and [`implicit-manifest.txt`](golden/implicit-manifest.txt) — deterministic executable evidence.
- [`browser-implicit.json`](golden/browser-implicit.json) and [`browser-implicit.png`](golden/browser-implicit.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed rectangles.

## Expected behavior

The package has **9,472 bytes**, 35 sections, three containers, 22 tracks, twelve items, and twelve ordered clips/commands/batches/draw calls. Package FNV-1a is `0xE26DB7C5`, RGBA FNV-1a is `0x5E931AFD`, and loading performs two sequential reads.

`overflow-a/b` occupy implicit rows 4–5 at Y=75 and Y=90. `implicit-a` is 35×20px at `(360,0)`, `implicit-b` is 35×15px at `(395,75)`, and `implicit-c` takes two columns in row 3 at 70×30px. `implicit-d` independently starts automatic placement in the first cell at 30×20px. In the flow container, the first three items occupy the explicit row; the fourth and fifth create a second 15px row.

Track records remain 12 bytes and use `ATHENA_CSS3_GRID_TRACK_IMPLICIT` for appended tracks. Every container stores all explicit and implicit columns before all explicit and implicit rows. C99 indexed and lookup APIs validate this contiguous ordering. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Brave confirms all **15 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly.

## Pass criteria

- Out-of-range items create the correct fixed implicit tracks and all 15 rectangles match Brave.
- Fully automatic items do not inherit a partially-positioned item's cursor and implicit rows are created when required.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_implicit_smoke athena_css3_grid_implicit_d3d11_smoke --parallel 8
py -3 tools/grid1_implicit_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_implicit_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_implicit_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_implicit" --output-on-failure
```

Intrinsic `auto` tracks, order-modified placement, and complete CSS Grid/WPT are not claimed. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
