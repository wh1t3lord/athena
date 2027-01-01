# 001274 — CSS Flexible Box Level 1 baseline sets

## What is tested

This case covers `first baseline`, `last baseline`, `align-self` override, inherited automatic alignment, multiple text lines, and empty-box baseline fallback. The normative reference is [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/), including [baseline alignment](https://www.w3.org/TR/css-flexbox-1/#baseline-alignment).

Bit `0x10` in the existing container/item records selects the last nonempty text run while the alignment value remains `baseline`. Old packages retain their meaning and record strides. Last-baseline placement uses the line bottom and maximum descent. Auto cross height uses text line records. Relocation uses DOM subtree ranges so trailing empty elements such as `<br>` cannot exclude the following text run.

## Inputs

- [`baselines.html`](input/baselines.html), [`baselines.css`](input/baselines.css), and [`baselines.athbake`](input/baselines.athbake) — five containers and ten items.
- [`Ahem.ttf`](input/Ahem.ttf) and [`ahem.css`](input/ahem.css) — embedded deterministic font and declaration.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`baselines-v1.athb`](golden/baselines-v1.athb), [`baselines-v1.rgba`](golden/baselines-v1.rgba), [`baselines-v1.json`](golden/baselines-v1.json), and [`baselines-manifest.txt`](golden/baselines-manifest.txt) — deterministic executable evidence.
- [`browser-baselines.json`](golden/browser-baselines.json) and [`browser-baselines.png`](golden/browser-baselines.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with per-character metrics.

## Expected behavior

The package has **32,896 bytes**, 36 sections, five containers, ten items, 13 text runs/glyphs, 22 commands, 18 batches/draw calls, and FNV-1a `0xA0178CC7`; reference RGBA is `0x470D24C5`. Loading performs two sequential reads.

First baseline places the two-line item at Y=8 and the single-line item at Y=0. Last baseline places them at Y=38 and Y=40 in a 60px container. A first-baseline `align-self` override forms an independent group at Y=100 while the automatic last-baseline item is at Y=140. Inherited automatic alignment uses the last-baseline group at Y=238/240. The empty 10px item uses its bottom edge and starts at Y=346, while the 20px text item starts at Y=340.

Brave confirms all **15 named DOMRects**, all **13 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- All 15 rectangles, 13 glyph positions, and baseline flags match the executable expectations.
- First/last groups, overrides, inherited automatic alignment, empty fallback, and `<br>` relocation are exercised.
- The package and RGBA reproduce byte-for-byte, including D3D11 parity.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_baselines_smoke athena_css3_flex_baselines_d3d11_smoke --parallel 8
py -3 tools/flexbox1_baselines_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_baselines_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_baselines_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_baselines" --output-on-failure
```

General inline-sequence wrapping, complete intrinsic sizing, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
