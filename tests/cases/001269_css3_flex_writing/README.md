# 001269 — CSS Flexible Box Level 1 writing modes and intrinsic text

## What is tested

This case covers horizontal `direction: rtl` with row and row-reverse, vertical-lr and vertical-rl row/column placement, column-reverse, logical/physical `auto` resolution, Ahem intrinsic item/container dimensions, baseline alignment, and a vertical soft-wrapped text run. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/) and [CSS Writing Modes Level 3](https://www.w3.org/TR/css-writing-modes-3/).

Feature 110 and sections 117/118 retain their established layouts and independent compile/runtime switches. No new feature ID, property ID, or binary record type is introduced. Writing Modes records remain in section 110; text advances use the existing Q4 `athena_layout_text_t::reserved` field.

## Inputs

- [`writing.html`](input/writing.html), [`writing.css`](input/writing.css), and [`writing.athbake`](input/writing.athbake) — 13 flex containers and 33 flex items.
- [`Ahem.ttf`](input/Ahem.ttf) and [`ahem.css`](input/ahem.css) — embedded deterministic 1em test font and its font-face declaration.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate directives.
- [`writing-v1.athb`](golden/writing-v1.athb) and [`writing-v1.rgba`](golden/writing-v1.rgba) — deterministic package and reference output.
- [`browser-writing.json`](golden/browser-writing.json) and [`browser-writing.png`](golden/browser-writing.png) — real Brave 159.1.101.68 capture at 640×480, DPR 1, using surface capture.
- [`writing-v1.json`](golden/writing-v1.json) and [`writing-manifest.txt`](golden/writing-manifest.txt) — executable inventory, identities, scope, and comparison results.

## Expected behavior

The package has **45,696 bytes**, 35 sections, 13 container records, 33 item records, nine text runs, 20 glyphs, and FNV-1a `0xC7CD2B8A`. Reference RGBA FNV-1a is `0x6C285765`; loading performs two sequential reads. Paint has 42 commands/batches/draw calls.

Horizontal RTL places the 20/30/40px items at X=180/150/110, while row-reverse places them at X=0/20/50 relative to its container. Vertical-lr advances rows downward and vertical-rl places cross-start at the physical right. Column follows the block axis; RTL affects row main-start, not column main-start. Physical CSS root dimensions remain unchanged by the logical-axis transform.

Ahem produces 32px and 48px text items and an 80×16px intrinsic container. The 10px/20px baseline items start at Y=8/0. The vertical text item stretches to 100×16px; its two glyphs wrap into two 16px inline lines and carry vertical/sideways flags, with a soft line-break flag on the second glyph. Text and background geometry is tested without claiming font raster parity.

Brave confirms all **46 named DOMRects** and **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA and statistics are byte-identical. Repeated bakes, reversed source order, and CRLF sources are deterministic; two invalid manifests are rejected. A loader negative check rejects stored text advances when the Flexbox feature bitmap is absent.

## Pass criteria

- All 46 DOMRects, 13 container records, 33 item records, text advances, and vertical glyph flags match the executable expectations.
- The package and raster reproduce byte-for-byte, including the D3D11/reference comparison.
- Runtime-off and existing compile-off tests retain `UNSUPPORTED_FEATURE` and `NOT_COMPILED` behavior.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_writing_smoke athena_css3_flex_writing_d3d11_smoke --parallel 8
py -3 tools/flexbox1_writing_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_writing_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_writing_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_writing" --output-on-failure
```

General shaping, complete intrinsic min/max-content sizing, full Flexbox Level 1, full WPT, and browser-identical rendering remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
