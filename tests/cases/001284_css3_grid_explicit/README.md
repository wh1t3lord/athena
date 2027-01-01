# 001284 — CSS Grid Level 1 explicit tracks and placement

## What is tested

This case covers explicit fixed-length and percentage tracks, row-flow automatic placement, definite numeric grid lines, occupied-cell avoidance, and default stretch sizing. The normative references are [CSS Grid Layout Level 1: explicit grids](https://www.w3.org/TR/css-grid-1/#explicit-grids), [track sizing](https://www.w3.org/TR/css-grid-1/#track-sizing), and [automatic placement](https://www.w3.org/TR/css-grid-1/#auto-placement-algo).

Three 100×50px containers each have two columns and 20px/30px rows. Fixed columns are 40px and 60px; percentage columns resolve to 25px and 75px. In the placement container, `placed-b` reserves column 2, row 2. Automatic items use the remaining cells in DOM order.

## Inputs

- [`explicit.html`](input/explicit.html), [`explicit.css`](input/explicit.css), and [`explicit.athbake`](input/explicit.athbake) — three grid containers, twelve tracks, and eight items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`explicit-v1.athb`](golden/explicit-v1.athb), [`explicit-v1.rgba`](golden/explicit-v1.rgba), [`explicit-v1.json`](golden/explicit-v1.json), and [`explicit-manifest.txt`](golden/explicit-manifest.txt) — deterministic executable evidence.
- [`browser-explicit.json`](golden/browser-explicit.json) and [`browser-explicit.png`](golden/browser-explicit.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed display values and rectangles.

## Expected behavior

The package has **7,104 bytes**, 34 sections, three 12-byte grid container records, twelve 12-byte track records, eight 12-byte item records, and eight ordered clips. It contains eight commands/batches/draw calls. Package FNV-1a is `0xA136812A`, RGBA FNV-1a is `0xC53E191D`, and loading performs two sequential reads.

Sections 119–121 and feature 111 are append-only. Containers reference contiguous column/row tracks by 16-bit offsets and counts. Track dimensions use signed Q4 lengths and percentages. Items store one-based lines, 8-bit spans, and placement bit flags. C99 APIs validate sorted records, track ownership, ranges, flags, strides, and malformed payloads. Runtime disabling returns `UNSUPPORTED_FEATURE`; compiling with `ATHENA_GRID1_ENABLED=0` returns `NOT_COMPILED`.

Brave confirms all **11 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, both invalid manifests are rejected, and a malformed track record is rejected before rendering.

## Pass criteria

- Fixed tracks produce 40px/60px columns; percentage tracks produce 25px/75px columns.
- Automatic items avoid the definite item at column 2, row 2, while default auto dimensions stretch to their grid areas.
- All binary records and 11 rectangles match, package/RGBA identities reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_explicit_smoke athena_css3_grid_disabled_smoke athena_css3_grid_explicit_d3d11_smoke --parallel 8
py -3 tools/grid1_explicit_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_explicit_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_explicit_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid" --output-on-failure
```

Spanning, flexible/intrinsic/implicit tracks, alignment, and complete CSS Grid/WPT are not claimed. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
