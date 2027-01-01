# 001273 — CSS Flexible Box Level 1 anonymous text items

## What is tested

This case covers anonymous flex items formed by direct text before and after an element, wrapping, baseline alignment, and column layout. The normative reference is [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/), including [anonymous flex items](https://www.w3.org/TR/css-flexbox-1/#flex-items).

Each nonempty direct text node becomes a bake-time scratch flex item. These boxes use default flex properties and the existing text/glyph records; they do not become serialized DOM nodes, layout boxes, or section 118 records. Whitespace-only nodes do not create items. The scratch vector has bounded reserve/growth behavior and binary node lookup.

## Inputs

- [`anonymous.html`](input/anonymous.html), [`anonymous.css`](input/anonymous.css), and [`anonymous.athbake`](input/anonymous.athbake) — four containers, four element items, and six anonymous items.
- [`Ahem.ttf`](input/Ahem.ttf) and [`ahem.css`](input/ahem.css) — embedded deterministic font and declaration.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`anonymous-v1.athb`](golden/anonymous-v1.athb), [`anonymous-v1.rgba`](golden/anonymous-v1.rgba), [`anonymous-v1.json`](golden/anonymous-v1.json), and [`anonymous-manifest.txt`](golden/anonymous-manifest.txt) — deterministic executable evidence.
- [`browser-anonymous.json`](golden/browser-anonymous.json) and [`browser-anonymous.png`](golden/browser-anonymous.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with per-character metrics.

## Expected behavior

The package has **29,120 bytes**, 34 sections, seven text runs, 15 glyphs, 11 commands, 10 batches/draw calls, and FNV-1a `0x57B08503`; reference RGBA is `0xB65008C5`. Loading performs two sequential reads.

The inline anonymous text has 32px width before the 40px element and starts its second run at X=72. The 64px anonymous word wraps the 40px element to the second line; default `align-content:stretch` produces an 18px line cross size and Y=18. The 10px anonymous baseline run starts at Y=108, aligned to the 20px element baseline. Column places the element at Y=216 and the second anonymous run at Y=236.

Brave confirms all **8 named DOMRects**, all **15 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All 8 rectangles, 15 glyph positions, and seven run advances match Brave.
- Section 118 contains only the four element records; all six anonymous items are exercised through layout evidence.
- The package and RGBA reproduce byte-for-byte, including D3D11 parity.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_anonymous_smoke athena_css3_flex_anonymous_d3d11_smoke --parallel 8
py -3 tools/flexbox1_anonymous_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_anonymous_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_anonymous_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_anonymous" --output-on-failure
```

General inline-sequence wrapping, complete intrinsic sizing, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
