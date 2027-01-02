# 001301 — CSS Transforms Level 1 general matrix and world transforms

## What is tested

This case verifies `matrix()`, `rotate()`, `skewX()`, `skewY()`, general matrix composition, nested world transforms, and transformed glyph rectangles. It uses feature 112, local section 124, and world section 125.

Local records preserve each element's computed matrix and origin. Each 48-byte world record contains a source rectangle and a matrix that maps it to final coordinates. World sections are emitted only when a non-axis-aligned transform is present, so translation/scale packages retain their previous section inventory and bytes.

## Inputs

- [`matrix.html`](input/matrix.html), [`matrix.css`](input/matrix.css), and [`matrix.athbake`](input/matrix.athbake) — executable input with eight local and eight world records.
- [`ahem.css`](input/ahem.css) and [`Ahem.ttf`](input/Ahem.ttf) — deterministic glyph metrics; ink is transparent for the background raster gate.
- [`browser-matrix.json`](golden/browser-matrix.json) and [`browser-matrix.png`](golden/browser-matrix.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.
- [`matrix-v1.athb`](golden/matrix-v1.athb), [`matrix-v1.rgba`](golden/matrix-v1.rgba), [`matrix-v1.json`](golden/matrix-v1.json), and [`matrix-manifest.txt`](golden/matrix-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

DOMRects are `(80,50,20,40)`, `(260,40,20,40)`, `(380,50,20,40)`, `(100,200,60,20)`, `(250,200,40,60)`, `(360,200,40,40)`, `(80,350,20,40)`, and `(80,355,20,20)`. The nested Ahem glyph range is `(68,355,32,32)` and matches Brave.

Local matrices are `(0,1,-1,0,0,0)` three times, `(1,0,1,1,0,0)`, `(1,1,0,1,0,0)`, `(0,2,-2,0,0,0)`, `(0,1,-1,0,0,0)`, and `(2,0,0,2,0,0)`. World matrices are `(0,1,-1,0,150,-50)`, `(0,1,-1,0,330,-210)`, `(0,1,-1,0,450,-350)`, `(1,0,1,1,-200,0)`, `(1,1,0,1,0,-250)`, `(0,2,-2,0,800,-600)`, `(0,1,-1,0,450,250)`, and `(0,2,-2,0,810,135)`. Used origins are `(0,0)`, `(20,10)`, `(0,0)`, `(0,0)`, `(0,0)`, `(0,0)`, `(0,0)`, and `(5,5)`.

The package has **29,888 bytes**, 36 sections, eight 40-byte local records, eight 48-byte world records, nine commands/batches/draw calls, and one glyph. Loading performs two sequential reads. Package FNV-1a is `0x86DF48FA`; RGBA FNV-1a is `0x940B4F6D`. Brave confirms **0 differing pixels / 307,200**. D3D11 and reference RGBA/statistics match exactly, including skew edge coverage.

## Pass criteria

- Every DOMRect, local/world matrix, origin, and glyph rectangle matches the values above.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled lookups return `NOT_COMPILED`; conflicting flags are rejected as `UNSUPPORTED_FORMAT`.
- Repeated, reversed-source-order, and CRLF bakes are byte-identical; both invalid manifests are rejected.
- Package/RGBA identities reproduce and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_transform_matrix_smoke athena_transform_matrix_d3d11_smoke --parallel 8
py -3 tools/transform2d_matrix_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_transform_matrix_smoke.exe --d3d-smoke build/vs26/Debug/athena_transform_matrix_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_transform_matrix" --output-on-failure
```

Arbitrary-angle antialiasing, visible transformed glyph rasterization, animations, transitions, and complete CSS Transforms Level 1 remain subsequent work. See [`docs/css-transforms-1.md`](../../../docs/css-transforms-1.md).
