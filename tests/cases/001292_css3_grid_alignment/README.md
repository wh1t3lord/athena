# 001292 — CSS Grid Level 1 alignment

## What is tested

This case covers `justify-content`, `align-content`, `justify-items`, `align-items`, `justify-self`, and `align-self`, including normal/stretch, start/end/center, flex aliases, and all three space-distribution modes. It also verifies automatic-track free-space growth and default item stretching. The normative references are [grid container alignment](https://www.w3.org/TR/css-grid-1/#grid-align), [track distribution](https://www.w3.org/TR/css-grid-1/#algo-stretch), and [item alignment](https://www.w3.org/TR/css-grid-1/#item-align).

Five containers exercise centered content, `space-between`, `space-around`, `space-evenly`, flex-start/flex-end aliases, item/self overrides, and two automatic tracks in each axis. Embedded Ahem contributes 16px and 32px base widths before the remaining inline space is distributed equally.

## Inputs

- [`alignment.html`](input/alignment.html), [`alignment.css`](input/alignment.css), and [`alignment.athbake`](input/alignment.athbake) — five containers, 21 tracks, eleven items, and five content-alignment profiles.
- [`ahem.css`](input/ahem.css) and [`Ahem.ttf`](input/Ahem.ttf) — embedded font resources; transparent glyphs isolate alignment from font raster coverage.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`alignment-v1.athb`](golden/alignment-v1.athb), [`alignment-v1.rgba`](golden/alignment-v1.rgba), [`alignment-v1.json`](golden/alignment-v1.json), and [`alignment-manifest.txt`](golden/alignment-manifest.txt) — deterministic executable evidence.
- [`browser-alignment.json`](golden/browser-alignment.json) and [`browser-alignment.png`](golden/browser-alignment.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed rectangles and per-character metrics.

## Expected behavior

The package has **33,216 bytes**, 39 sections, five containers, 21 tracks, eleven items, eleven ordered clips, two text runs, and three glyphs. It contains thirteen commands and thirteen batches/draw calls. Package FNV-1a is `0x7B32B1BB`, RGBA FNV-1a is `0x52710745`, and loading performs two sequential reads.

Optional section 122 stores five 10-byte container records; optional section 123 stores eleven 8-byte item records. The fields contain resolved alignment modes and a representative declaration ID. Both sections are emitted only when at least one alignment declaration is present, so packages for earlier cases remain byte-identical. Default values still participate in baking without requiring new sections.

The centered container places its two tracks at X=75 and X=95; `space-between` places its second row at Y=100. The spacing container resolves 40px distribution intervals and positions its items at (260,40) and (380,100). Item defaults produce end/center placement, while self overrides produce start/end and center/start placement. Flex aliases place the end container tracks at X=60/80 with no row offset.

The automatic container grows its 16px and 32px column bases to 72px and 88px. Both row bases grow from 16px to 40px. Resolved AUTO records retain these stretched Q4 sizes, and the items stretch to their complete areas.

Brave confirms all **16 named DOMRects**, **3/3 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, embedded resources remain unchanged, and both invalid manifests are rejected.

## Pass criteria

- All 16 rectangles, three glyphs, container/item records, and resolved track sizes match.
- Content distribution, item/self alignment, flex aliases, and automatic-track growth match Brave.
- Package and RGBA identities reproduce byte-for-byte; D3D11 matches reference and earlier packages remain unchanged.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_alignment_smoke athena_css3_grid_alignment_d3d11_smoke --parallel 8
py -3 tools/grid1_alignment_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_alignment_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_alignment_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_alignment" --output-on-failure
```

Automatic margins are covered by `001293`; baseline alignment, writing-mode-aware logical alignment, and complete CSS Grid/WPT are subsequent work. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
