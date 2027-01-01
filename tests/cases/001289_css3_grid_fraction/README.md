# 001289 — CSS Grid Level 1 fractional tracks and gaps

## What is tested

This case covers positive `fr` factors, weighted free-space distribution, fixed and percentage tracks, the `gap` shorthand, track origins, and gap contribution inside spans. The normative references are [the `fr` unit](https://www.w3.org/TR/css-grid-1/#fr-unit) and [gutters](https://www.w3.org/TR/css-grid-1/#gutters).

Three containers exercise `1fr 2fr`, fixed-length tracks combined with `1fr 2fr` and gaps, and `25% 1fr 2fr`. All inputs use fixed viewport sizes so the expected geometry is integral and directly comparable.

## Inputs

- [`fraction.html`](input/fraction.html), [`fraction.css`](input/fraction.css), and [`fraction.athbake`](input/fraction.athbake) — three containers, fourteen tracks, and ten items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`fraction-v1.athb`](golden/fraction-v1.athb), [`fraction-v1.rgba`](golden/fraction-v1.rgba), [`fraction-v1.json`](golden/fraction-v1.json), and [`fraction-manifest.txt`](golden/fraction-manifest.txt) — deterministic executable evidence.
- [`browser-fraction.json`](golden/browser-fraction.json) and [`browser-fraction.png`](golden/browser-fraction.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed rectangles.

## Expected behavior

The package has **7,808 bytes**, 34 sections, three containers, fourteen tracks, ten items, and ten ordered clips/commands/batches/draw calls. Package FNV-1a is `0x09F80566`, RGBA FNV-1a is `0xA649C67D`, and loading performs two sequential reads.

The flex container produces 40px/80px columns and 20px/40px rows. In the gap container, the fixed 20px track is followed by 34px and 68px tracks at X=264 and X=302, and the second row starts at Y=16. The percentage container produces 30px, 30px, and 60px columns.

Fixed lengths and percentages are consumed before gutters. Positive Q8 flex factors distribute the remaining space. FLEX records retain kind 5 and store resolved Q4 sizes. The `gap` shorthand uses `row-gap column-gap` order. Origins include gaps after non-final tracks, and span dimensions include internal gaps. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Brave confirms all **13 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly.

## Pass criteria

- Fractional sizes and gap offsets match all 13 Brave rectangles.
- FLEX kinds and resolved Q4 sizes validate through C99 lookup.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_fraction_smoke athena_css3_grid_fraction_d3d11_smoke --parallel 8
py -3 tools/grid1_fraction_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_fraction_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_fraction_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_fraction" --output-on-failure
```

`repeat`, `minmax`, intrinsic `auto` tracks, and complete CSS Grid/WPT are not claimed. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
