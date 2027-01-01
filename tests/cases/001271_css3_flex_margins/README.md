# 001271 — CSS Flexible Box Level 1 auto margins and intrinsic basis

## What is tested

This case covers main-axis and cross-axis `auto` margins, equal distribution among multiple auto slots, negative free space, row-reverse, and percentage/calc flex basis inside an intrinsic inline flex container. The normative reference is [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/), including [auto margins](https://www.w3.org/TR/css-flexbox-1/#auto-margins) and [flex base size](https://www.w3.org/TR/css-flexbox-1/#flex-base-size).

Existing section 97 auto-side masks and section 118 basis values are used directly. Auto sides contribute zero fixed margins until free-space distribution. The normal-flow resolved margin is never counted twice. Main-axis auto space is distributed before justification; cross-axis auto space replaces ordinary alignment. The intrinsic container retains its max-content size while percentage and calc items resolve against that size.

## Inputs and expected behavior

- [`margins.html`](input/margins.html), [`margins.css`](input/margins.css), and [`margins.athbake`](input/margins.athbake) — 11 containers and 12 items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`margins-v1.athb`](golden/margins-v1.athb), [`margins-v1.rgba`](golden/margins-v1.rgba), [`margins-v1.json`](golden/margins-v1.json), and [`margins-manifest.txt`](golden/margins-manifest.txt) — deterministic executable evidence.
- [`browser-margins.json`](golden/browser-margins.json) and [`browser-margins.png`](golden/browser-margins.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.

## Expected behavior

The package has **12,544 bytes**, 33 sections, 12 commands/batches/draw calls, and FNV-1a `0x441AFCDF`; reference RGBA is `0x2A7F77C5`. Loading performs two sequential reads.

Two auto margins center a 40px item at X=80 in a 200px container. One start/end margin places it at X=160/0. Three auto slots across two items distribute 120px as 40px each, producing X=40/120. Cross-axis auto margins produce Y=40, 80, and 0 in a 100px container. Negative free space produces zero auto margins. `margin-left:auto` in row-reverse places the item at X=280 in its container at X=120. Percentage and calc items are 10px and 30px inside their 40px intrinsic containers.

Brave confirms all **23 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All 23 rectangles, section 97 auto masks, and section 118 basis values match the executable expectations.
- The package and RGBA reproduce byte-for-byte, including D3D11 parity.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_margins_smoke athena_css3_flex_margins_d3d11_smoke --parallel 8
py -3 tools/flexbox1_margins_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_margins_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_margins_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_margins" --output-on-failure
```

Vertical auto margins, anonymous items, complete intrinsic sizing, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
