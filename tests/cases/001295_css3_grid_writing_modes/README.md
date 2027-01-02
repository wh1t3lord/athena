# 001295 — CSS Grid Level 1 writing modes

## What is tested

This case covers RTL inline direction, vertical-lr, vertical-rl, logical start/end, and self-alignment overrides with explicit-size items. The normative references are [writing modes](https://www.w3.org/TR/css-writing-modes-3/) and [Grid alignment](https://www.w3.org/TR/css-grid-1/#item-align).

Three containers verify that inline columns reverse under RTL, logical columns become physical vertical tracks in vertical modes, and the vertical-rl block axis runs right-to-left. Explicit 8×6 item sizes keep this test independent of vertical text shaping.

## Inputs

- [`writing.html`](input/writing.html), [`writing.css`](input/writing.css), and [`writing.athbake`](input/writing.athbake) — three containers, eleven tracks, and six items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`writing-v1.athb`](golden/writing-v1.athb), [`writing-v1.rgba`](golden/writing-v1.rgba), [`writing-v1.json`](golden/writing-v1.json), and [`writing-manifest.txt`](golden/writing-manifest.txt) — deterministic evidence.
- [`browser-writing.json`](golden/browser-writing.json) and [`browser-writing.png`](golden/browser-writing.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.

## Expected behavior

The package has **7,424 bytes**, 37 sections, three containers, eleven tracks, six items, and six clips/commands/batches/draw calls. Package FNV-1a is `0xFEA7B2ED`, RGBA FNV-1a is `0x194525A5`, and loading performs two sequential reads.

RTL items are placed at X=92 and X=50. Vertical-lr items are placed at (240,0) and (322,44). Vertical-rl items are placed at (572,0) and (490,44). Logical self start/end maps correctly to each physical axis. The generic Writing Modes transform is suppressed for Grid subtrees because Grid has already resolved their writing-mode layout.

Brave confirms all **9 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All nine rectangles and item alignment records match Brave and the binary model.
- RTL, vertical-lr, vertical-rl, and logical self start/end produce the expected physical coordinates.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_writing_smoke athena_css3_grid_writing_d3d11_smoke --parallel 8
py -3 tools/grid1_writing_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_writing_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_writing_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_writing" --output-on-failure
```

This profile uses explicit-size items. Vertical text intrinsic measurement, inline-axis baseline, and complete CSS Grid/WPT are subsequent work. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
