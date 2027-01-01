# 001286 — CSS Grid Level 1 named lines and areas

## What is tested

This case covers bracket line names in explicit track lists, named line use through axis shorthands and longhands, `grid-template-areas`, single-name `grid-area`, empty area cells, rectangular spans, and automatic placement after named items. The normative references are [CSS Grid named lines](https://www.w3.org/TR/css-grid-1/#named-lines) and [named areas](https://www.w3.org/TR/css-grid-1/#grid-template-areas).

Two 120×75px containers have 30px/40px/50px columns and 20px/25px/30px rows. The first uses `[left]`, `[middle]`, `[right]`, and `[edge]`. The second uses three cells per template row: `"head head ."`, `"main . rail"`, and `"foot . rail"`.

## Inputs

- [`named.html`](input/named.html), [`named.css`](input/named.css), and [`named.athbake`](input/named.athbake) — two containers, twelve tracks, and eight items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`named-v1.athb`](golden/named-v1.athb), [`named-v1.rgba`](golden/named-v1.rgba), [`named-v1.json`](golden/named-v1.json), and [`named-manifest.txt`](golden/named-manifest.txt) — deterministic executable evidence.
- [`browser-named.json`](golden/browser-named.json) and [`browser-named.png`](golden/browser-named.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed rectangles.

## Expected behavior

The package has **7,552 bytes**, 34 sections, two containers, twelve tracks, eight items, and eight ordered clips/commands/batches/draw calls. Package FNV-1a is `0x94DBC5BD`, RGBA FNV-1a is `0x72447361`, and loading performs two sequential reads.

`lines-a` occupies the first cell at 30×20px. `lines-b` resolves `middle` through `edge` to two columns in row 2 at 90×25px. `lines-c` automatically occupies the free second cell in row 1 at 40×20px. `areas-a` spans two head cells at 70×20px, `areas-b` occupies rail in column 3 across two rows at 50×55px, `areas-c` and `areas-d` occupy main and foot, and `areas-e` automatically takes the free third cell in row 1 at 50×20px.

The binary item records retain their existing 12-byte layout and store resolved positive lines/spans. No name lookup or CSS parsing occurs during matched loading. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Brave confirms all **10 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly.

## Pass criteria

- Every bracket line and named area resolves to the browser's lines, spans, and geometry.
- Automatic placement skips all named occupied areas and uses the first free cell.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_named_smoke athena_css3_grid_named_d3d11_smoke --parallel 8
py -3 tools/grid1_named_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_named_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_named_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_named" --output-on-failure
```

Implicit tracks, order-modified placement, and complete CSS Grid/WPT are not claimed. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
