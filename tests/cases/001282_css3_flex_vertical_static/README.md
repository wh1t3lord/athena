# 001282 — CSS Flexible Box Level 1 vertical static-position children

## What is tested

This case covers absolutely and fixed positioned children of vertical-lr and vertical-rl flex containers: center and end alignment, physical insets, and a fixed child with a normal flex sibling. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/#abspos) and [CSS Writing Modes Level 3](https://www.w3.org/TR/css-writing-modes-3/).

Static-position alignment is resolved after the Writing Modes transform. Main-axis auto offsets use `justify-content`, cross-axis auto offsets use `align-items`, and `top`, `left`, `right`, and `bottom` retain their physical CSS meaning.

## Inputs

- [`static.html`](input/static.html), [`static.css`](input/static.css), and [`static.athbake`](input/static.athbake) — five containers with five out-of-flow children and one actual flex item.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`static-v1.athb`](golden/static-v1.athb), [`static-v1.rgba`](golden/static-v1.rgba), [`static-v1.json`](golden/static-v1.json), and [`static-manifest.txt`](golden/static-manifest.txt) — deterministic executable evidence.
- [`browser-static.json`](golden/browser-static.json) and [`browser-static.png`](golden/browser-static.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.

## Expected behavior

The package has **7,808 bytes**, 35 sections, five container records, one flex item record, six commands/batches/draw calls, and FNV-1a `0xD0156817`; reference RGBA is `0xB564B3A5`. Loading performs two sequential reads.

Vertical-lr center produces **10,40**, vertical-rl center produces **210,40**, and end produces **420,80**. The physical `top: 5px; left: 7px` inset produces **7,205**. The fixed child remains at viewport **0,0**, while its normal sibling stays at **200,200**.

Brave confirms all **11 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All 11 rectangles and the single actual flex item record match.
- Absolute/fixed children do not participate in flex lines; alignment and physical insets are preserved after the Writing Modes transform.
- The package and RGBA reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches the reference backend.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_vertical_static_smoke athena_css3_flex_vertical_static_d3d11_smoke --parallel 8
py -3 tools/flexbox1_vertical_static_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_vertical_static_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_vertical_static_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_vertical_static" --output-on-failure
```

Nested vertical intrinsic contributions, deep inline sequences, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
