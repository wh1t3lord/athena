# 001290 — CSS Grid Level 1 repeat and minmax

## What is tested

This case covers fixed-count `repeat(...)`, `minmax(...)` minimum clamps, fractional maxima, combined repeat+minmax, resolved track flags, and deterministic expanded source lengths. The normative references are [repeat notation](https://www.w3.org/TR/css-grid-1/#repeat-notation) and [minmax](https://www.w3.org/TR/css-grid-1/#minmax).

Three containers exercise three repeated 40px columns and two repeated 30px rows, a fixed 40px minimum followed by 1fr/2fr tracks, and repeated `minmax(20px, 1fr)` followed by a fixed 50px track.

## Inputs

- [`repeat.html`](input/repeat.html), [`repeat.css`](input/repeat.css), and [`repeat.athbake`](input/repeat.athbake) — three containers, fifteen tracks, and thirteen items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`repeat-v1.athb`](golden/repeat-v1.athb), [`repeat-v1.rgba`](golden/repeat-v1.rgba), [`repeat-v1.json`](golden/repeat-v1.json), and [`repeat-manifest.txt`](golden/repeat-manifest.txt) — deterministic executable evidence.
- [`browser-repeat.json`](golden/browser-repeat.json) and [`browser-repeat.png`](golden/browser-repeat.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed rectangles.

## Expected behavior

The package has **9,216 bytes**, 34 sections, three containers, fifteen tracks, thirteen items, and thirteen ordered clips/commands/batches/draw calls. Package FNV-1a is `0x58CD0595`, RGBA FNV-1a is `0x378D67D3`, and loading performs two sequential reads.

The repeat container produces three 40px columns and two 30px rows. In the minmax container, the first track clamps to 40px, the other columns resolve to 50px and 100px, and rows resolve to 50px and 100px. The combined container resolves two repeated fractional tracks to 55px each, the fixed track to 50px, and each row to 45px.

`ATHENA_CSS3_GRID_TRACK_REPEAT` is `0x20`, `ATHENA_CSS3_GRID_TRACK_MINMAX` is `0x10`, and their combination is `0x30`. Non-flex minimum contributions clamp before free-space distribution; fractional tracks apply their minimum after distribution. Expanded source lengths prevent token truncation. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Brave confirms all **16 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly.

## Pass criteria

- Repeated tracks and flags match the source declarations and resolved geometry.
- Minmax clamps preserve fractional distribution and all 16 rectangles match Brave.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_repeat_smoke athena_css3_grid_repeat_d3d11_smoke --parallel 8
py -3 tools/grid1_repeat_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_repeat_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_repeat_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_repeat" --output-on-failure
```

Intrinsic `auto` tracks and complete CSS Grid/WPT are not claimed. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
