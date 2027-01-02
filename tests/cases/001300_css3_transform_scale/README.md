# 001300 — CSS Transforms Level 1 scale and nested origins

## What is tested

This case verifies `scale()`, `scaleX()`, and `scaleY()` through feature 112 and optional section 124. It covers isotropic and anisotropic scale, scale/translate composition order, nested origins, zero scale, and inherited matrices/origins. All matrices and used origins match Brave computed styles.

Local transforms are computed in preorder and applied in reverse preorder, so a child's matrix and origin are resolved before its parent's matrix is applied to the complete subtree. This preserves nested origin behavior without recursion or a secondary layout tree. Matched loading consumes final geometry without matrix evaluation.

## Inputs

- [`scale.html`](input/scale.html), [`scale.css`](input/scale.css), and [`scale.athbake`](input/scale.athbake) — executable input with eleven records.
- [`ahem.css`](input/ahem.css) and [`Ahem.ttf`](input/Ahem.ttf) — deterministic glyph metrics; ink is transparent for the background raster gate.
- [`browser-scale.json`](golden/browser-scale.json) and [`browser-scale.png`](golden/browser-scale.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.
- [`scale-v1.athb`](golden/scale-v1.athb), [`scale-v1.rgba`](golden/scale-v1.rgba), [`scale-v1.json`](golden/scale-v1.json), and [`scale-manifest.txt`](golden/scale-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

DOMRects are `(0,10,80,40)`, `(140,20,60,20)`, `(240,10,20,60)`, `(310,30,80,20)`, `(20,120,120,80)`, `(30,130,60,60)`, `(150,140,40,40)`, `(240,160,40,40)`, `(330,130,0,0)`, `(20,240,80,40)`, and `(30,250,40,40)`. The nested Ahem glyph starts at `(30,130)` and has a 48×48 browser range.

The matrix list is `(2,0,0,2,0,0)`, `(2,0,0,1,0,0)`, `(1,0,0,3,0,0)`, `(2,0,0,0.5,0,0)`, `(2,0,0,2,0,0)`, `(1.5,0,0,1.5,0,0)`, `(2,0,0,2,10,20)`, `(2,0,0,2,20,40)`, `(0,0,0,0,0,0)`, `(2,0,0,2,0,0)`, and `(2,0,0,2,0,0)`. Used origins are `(20,10)`, `(0,0)`, `(5,5)`, `(10,20)`, `(0,0)`, `(10,10)`, `(0,0)`, `(0,0)`, `(10,10)`, `(0,0)`, and `(0,0)`.

The package has **31,040 bytes**, 35 sections, eleven 40-byte records, eleven commands/batches/draw calls, and one glyph. Loading performs two sequential reads. Package FNV-1a is `0x285CA12B`; RGBA FNV-1a is `0x5C3C5FA5`. Brave confirms **0 differing pixels / 307,200**. D3D11 and reference RGBA/statistics match exactly.

## Pass criteria

- Every DOMRect, matrix, origin, and glyph position matches the values above.
- Reverse-preorder application preserves the nested origin and composition order; zero scale produces a zero DOMRect and no visible background.
- Runtime disabling and malformed flags are rejected; repeated/reversed/CRLF bakes are byte-identical; both invalid manifests are rejected.
- Package/RGBA identities reproduce and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_transform_scale_smoke athena_transform_scale_d3d11_smoke --parallel 8
py -3 tools/transform2d_scale_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_transform_scale_smoke.exe --d3d-smoke build/vs26/Debug/athena_transform_scale_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_transform_scale" --output-on-failure
```

Visible scaled glyph rasterization, rotation, skew, general matrices, animations, transitions, and complete CSS Transforms Level 1 remain subsequent work. See [`docs/css-transforms-1.md`](../../../docs/css-transforms-1.md).
