# 001285 — CSS Grid Level 1 numeric placement and spanning

## What is tested

This case covers `grid-column`/`grid-row`, start/end longhands, `span N`, negative numeric lines, shorthand/longhand cascade, occupied-range avoidance, and sizing across multiple tracks. The normative reference is [CSS Grid Layout Level 1: placing items](https://www.w3.org/TR/css-grid-1/#placement).

Two 120×75px containers have 30px/40px/50px columns and 20px/25px/30px rows. The fixture includes a two-column shorthand span, definite longhands with negative row lines, an automatic two-column range, a start-span/end-line combination, and an automatic item placed after spanning siblings.

## Inputs

- [`spanning.html`](input/spanning.html), [`spanning.css`](input/spanning.css), and [`spanning.athbake`](input/spanning.athbake) — two containers, twelve tracks, and six items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`spanning-v1.athb`](golden/spanning-v1.athb), [`spanning-v1.rgba`](golden/spanning-v1.rgba), [`spanning-v1.json`](golden/spanning-v1.json), and [`spanning-manifest.txt`](golden/spanning-manifest.txt) — deterministic executable evidence.
- [`browser-spanning.json`](golden/browser-spanning.json) and [`browser-spanning.png`](golden/browser-spanning.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed rectangles.

## Expected behavior

The package has **6,464 bytes**, 34 sections, two grid containers, twelve tracks, six items, and six ordered clips/commands/batches/draw calls. Package FNV-1a is `0xAFB22D4B`, RGBA FNV-1a is `0x5E8AD4B5`, and loading performs two sequential reads.

`mixed-a` is 70×20px at `(0,0)`. `mixed-b` resolves negative row lines `-2/-1` to the last row and is 50×30px at `(70,45)`. `mixed-c` automatically takes the first two columns in row 2 and is 70×25px at `(0,20)`. `negative-a` resolves start `span 2` and end `-1` to columns 2–3 and is 90×45px at `(270,0)`. `negative-b` occupies two rows in column 1, leaving `negative-c` at `(240,45)`.

The binary item records retain their existing 12-byte layout and store resolved positive lines and spans. C99 lookup rejects an item whose `line + span` exceeds the explicit grid. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Brave confirms all **8 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly.

## Pass criteria

- All positive/negative lines, spans, placement flags, and eight rectangles match Brave.
- Automatic placement avoids every occupied range and area dimensions sum all spanned tracks.
- Package and RGBA identities reproduce byte-for-byte, malformed spans are rejected, and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_spanning_smoke athena_css3_grid_spanning_d3d11_smoke --parallel 8
py -3 tools/grid1_spanning_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_spanning_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_spanning_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_spanning" --output-on-failure
```

Named lines/areas, order-modified placement, implicit tracks, and complete CSS Grid/WPT are not claimed. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
