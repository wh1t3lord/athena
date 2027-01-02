# 001293 — CSS Grid Level 1 automatic margins

## What is tested

This case covers inline and block automatic margins, single and paired margins, precedence over self alignment, stretch suppression, spanning, and negative free space. The normative references are [automatic margins](https://www.w3.org/TR/css-grid-1/#auto-margins) and [item alignment](https://www.w3.org/TR/css-grid-1/#item-align).

Four containers exercise horizontal and vertical margins, a two-column span, an empty auto-width item, and an item wider than its grid area. Every rectangle is also compared with Brave 159.1.101.68 at 640×480, DPR 1.

## Inputs

- [`margins.html`](input/margins.html), [`margins.css`](input/margins.css), and [`margins.athbake`](input/margins.athbake) — four containers, fourteen tracks, and ten items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`margins-v1.athb`](golden/margins-v1.athb), [`margins-v1.rgba`](golden/margins-v1.rgba), [`margins-v1.json`](golden/margins-v1.json), and [`margins-manifest.txt`](golden/margins-manifest.txt) — deterministic executable evidence.
- [`browser-margins.json`](golden/browser-margins.json) and [`browser-margins.png`](golden/browser-margins.png) — Brave capture with computed rectangles.

## Expected behavior

The package has **10,112 bytes**, 36 sections, four containers, fourteen tracks, ten items, and nine ordered clips/commands/batches/draw calls. Package FNV-1a is `0x134E0F13`, RGBA FNV-1a is `0x6310CDC5`, and loading performs two sequential reads. Used margins are stored in existing layout boxes; no additional records are required.

A single left/top margin consumes all positive free space. Opposing automatic margins split it equally. `margin-right:auto` leaves the item at the start even with `justify-self:center`. An automatic margin disables stretch on that axis: the empty auto-width item has zero width and a 40px left margin. A span distributes free space across its full area, and negative free space clamps automatic margins to zero.

Brave confirms all **14 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All fourteen rectangles and all used margin values match the expected model and Brave geometry.
- Self-alignment precedence, stretch suppression, spanning, and negative-free-space behavior pass.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_auto_margins_smoke athena_css3_grid_auto_margins_d3d11_smoke --parallel 8
py -3 tools/grid1_auto_margins_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_auto_margins_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_auto_margins_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_auto_margins" --output-on-failure
```

Baseline alignment, writing-mode-aware logical alignment, and complete CSS Grid/WPT are subsequent work. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
