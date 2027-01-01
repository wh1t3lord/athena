# 001272 — CSS Flexible Box Level 1 vertical auto margins

## What is tested

This case covers main-axis and cross-axis `auto` margins in `vertical-lr` and `vertical-rl`, vertical column, RTL, and row-reverse. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/) and [CSS Writing Modes Level 3](https://www.w3.org/TR/css-writing-modes-3/).

Physical CSS margin bits are mapped to logical main/cross axes before auto-slot distribution. Block direction depends on the writing mode, inline direction on `direction`, and reverse/wrap-reverse on the corresponding Flexbox flags. Existing section 97 records and the linear Writing Modes transform are retained.

## Inputs

- [`vertical.html`](input/vertical.html), [`vertical.css`](input/vertical.css), and [`vertical.athbake`](input/vertical.athbake) — eight containers and eight items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`vertical-v1.athb`](golden/vertical-v1.athb), [`vertical-v1.rgba`](golden/vertical-v1.rgba), [`vertical-v1.json`](golden/vertical-v1.json), and [`vertical-manifest.txt`](golden/vertical-manifest.txt) — deterministic executable evidence.
- [`browser-vertical.json`](golden/browser-vertical.json) and [`browser-vertical.png`](golden/browser-vertical.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.

## Expected behavior

The package has **10,112 bytes**, 34 sections, eight commands/batches/draw calls, and FNV-1a `0xEB3C9D7F`; reference RGBA is `0xD41B8BC5`. Loading performs two sequential reads.

Vertical rows with two auto main margins place a 20px item at Y=90 in a 200px container. Vertical columns with two auto main margins place a 40px item at X=80 in a 200px container. Cross-axis margins center at X=30 and Y=40. RTL and row-reverse with `margin-top:auto` place the item at Y=440 in a container at Y=400. Vertical-rl uses physical right as cross-start, producing X=200 in the container at X=140 with 100px width.

Brave confirms all **16 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All 16 rectangles, auto-side masks, writing modes, and direction values match the executable expectations.
- The package and RGBA reproduce byte-for-byte, including D3D11 parity.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_vertical_margins_smoke athena_css3_flex_vertical_margins_d3d11_smoke --parallel 8
py -3 tools/flexbox1_vertical_margins_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_vertical_margins_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_vertical_margins_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_vertical_margins" --output-on-failure
```

Anonymous items, complete intrinsic sizing, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
