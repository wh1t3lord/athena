# 001291 — CSS Grid Level 1 intrinsic tracks

## What is tested

This case covers `auto`, `min-content`, and `max-content` explicit tracks, intrinsic `grid-auto-columns`/`grid-auto-rows`, single-span text contributions, fractional automatic minima, and text wrapping after column resolution. The normative references are [track sizing](https://www.w3.org/TR/css-grid-1/#track-sizing-algorithm), [intrinsic track sizes](https://www.w3.org/TR/css-grid-1/#intrinsic-track-sizes), and [intrinsic contributions](https://www.w3.org/TR/css-grid-1/#intrinsic-contributions).

Three absolutely positioned 120×60 containers use embedded Ahem at 16px with transparent glyphs. The automatic container has `auto 1fr` explicit tracks and an item in an implicit min-content column and max-content row. The minimum and maximum containers distinguish longest-word and unwrapped-line sizing with `AB CD`.

## Inputs

- [`intrinsic.html`](input/intrinsic.html), [`intrinsic.css`](input/intrinsic.css), and [`intrinsic.athbake`](input/intrinsic.athbake) — three containers, fourteen tracks, seven items, and embedded Ahem resources.
- [`ahem.css`](input/ahem.css) and [`Ahem.ttf`](input/Ahem.ttf) — deterministic embedded font inputs; glyph transparency keeps this track-sizing raster independent of font raster coverage.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`intrinsic-v1.athb`](golden/intrinsic-v1.athb), [`intrinsic-v1.rgba`](golden/intrinsic-v1.rgba), [`intrinsic-v1.json`](golden/intrinsic-v1.json), and [`intrinsic-manifest.txt`](golden/intrinsic-manifest.txt) — deterministic executable evidence.
- [`browser-intrinsic.json`](golden/browser-intrinsic.json) and [`browser-intrinsic.png`](golden/browser-intrinsic.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed rectangles and per-character metrics.

## Expected behavior

The package has **30,848 bytes**, 37 sections, three containers, fourteen tracks, seven items, seven ordered clips, eleven text runs, and nineteen glyphs. It contains eighteen commands and twelve batches/draw calls. Package FNV-1a is `0x153E87A7`, RGBA FNV-1a is `0x9417FFC5`, and loading performs two sequential reads.

The automatic container resolves its columns to 32px, 56px, and an implicit 32px. Its explicit rows are 16px each and the implicit max-content row is 32px. The implicit row participates in free-space accounting, while the text-bearing `1fr` row retains its 16px automatic minimum.

The min-content container resolves its first column to the longest-word width of 32px. Text wraps onto two 16px lines, so the first row is 32px and the remaining row is 28px. The max-content container uses the unwrapped 80px contribution, leaving 40px for the fractional column and 44px for the fractional row.

`ATHENA_CSS3_GRID_TRACK_MIN_CONTENT` is 6 and `ATHENA_CSS3_GRID_TRACK_MAX_CONTENT` is 7. AUTO=4, FLEX=5, and the intrinsic kinds preserve their source behavior while storing resolved nonnegative Q4 sizes. Implicit intrinsic tracks retain `ATHENA_CSS3_GRID_TRACK_IMPLICIT`. Existing record strides and section IDs are unchanged.

Brave confirms all **10 named DOMRects**, **19/19 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, embedded resources remain unchanged, and both invalid manifests are rejected.

## Pass criteria

- All ten rectangles, nineteen glyphs, resolved Q4 track sizes, kinds, and implicit flags match.
- Min-content text reflow, max-content measurement, and fractional automatic minima match Brave.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_intrinsic_smoke athena_css3_grid_intrinsic_d3d11_smoke --parallel 8
py -3 tools/grid1_intrinsic_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_intrinsic_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_intrinsic_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_intrinsic" --output-on-failure
```

This profile covers single-span direct-text contributions. Spanned/nested intrinsic distribution, automatic margins, baseline/writing-mode-aware alignment, and complete CSS Grid/WPT are not claimed. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
