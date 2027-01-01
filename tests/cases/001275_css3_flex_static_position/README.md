# 001275 — CSS Flexible Box Level 1 static-position rectangles

## What is tested

This case covers horizontal absolutely positioned children of a flex container, static-position alignment, reverse main-start, specified insets, and a fixed-position child with a normal flex sibling. The normative reference is [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/), including [absolute positioning](https://www.w3.org/TR/css-flexbox-1/#abspos).

Absolute and fixed children are excluded from flex line formation and section 118. For an absolute child whose containing block is the flex container, automatic main-axis offsets use `justify-content`, and automatic cross-axis offsets use `align-items`. Specified insets are preserved. Fixed positioning is not aligned by the flex container.

## Inputs

- [`static.html`](input/static.html), [`static.css`](input/static.css), and [`static.athbake`](input/static.athbake) — seven containers, 14 out-of-flow boxes, and one actual flex item.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`static-v1.athb`](golden/static-v1.athb), [`static-v1.rgba`](golden/static-v1.rgba), [`static-v1.json`](golden/static-v1.json), and [`static-manifest.txt`](golden/static-manifest.txt) — deterministic executable evidence.
- [`browser-static.json`](golden/browser-static.json) and [`browser-static.png`](golden/browser-static.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.

## Expected behavior

The package has **8,448 bytes**, 33 sections, eight commands/batches/draw calls, and FNV-1a `0x58B0A501`; reference RGBA is `0x586A24E5`. Loading performs two sequential reads. Section 118 contains only the normal fixed-sibling item.

Center produces **80,40** in a 200×100 container. End produces **160,80**, start produces **0,0**, and single-item space-around produces **80,40**. Insets remain **10,15**. Row-reverse static-start produces **160,0**. The fixed child stays at viewport **0,0**, while its normal sibling is placed in the flex container at **240,450**.

Brave confirms all **15 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All 15 rectangles and the single flex item record match the executable expectations.
- Absolute/fixed children do not participate in flex lines; specified insets and reverse start are preserved.
- The package and RGBA reproduce byte-for-byte, including D3D11 parity.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_static_position_smoke athena_css3_flex_static_position_d3d11_smoke --parallel 8
py -3 tools/flexbox1_static_position_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_static_position_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_static_position_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_static_position" --output-on-failure
```

Vertical static positioning, complete intrinsic sizing, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
