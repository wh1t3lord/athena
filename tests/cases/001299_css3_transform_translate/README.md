# 001299 — CSS Transforms Level 1 translation

## What is tested

This case verifies the bounded 2D translation profile of [CSS Transforms Level 1](https://www.w3.org/TR/css-transforms-1/): `translate()`, `translateX()`, `translateY()`, multiple function composition, lengths and percentages, nested transforms, inherited transforms and origins, `none`, `initial`, and `unset`. Computed matrices and used transform origins are serialized into optional section 124.

The implementation uses feature 112 and independent `ATHENA_TRANSFORMS1_ENABLED` / runtime switches. Translation is applied after all other layout stages, so normal-flow geometry is unchanged. Matched loading consumes final boxes and glyph coordinates without CSS parsing or matrix evaluation.

## Inputs

- [`translate.html`](input/translate.html), [`translate.css`](input/translate.css), and [`translate.athbake`](input/translate.athbake) — executable input with ten transform records.
- [`ahem.css`](input/ahem.css) and [`Ahem.ttf`](input/Ahem.ttf) — deterministic glyph metrics; ink is transparent for the background raster gate.
- [`browser-translate.json`](golden/browser-translate.json) and [`browser-translate.png`](golden/browser-translate.png) — Brave 159.1.101.68 capture at 640×480, DPR 1.
- [`translate-v1.athb`](golden/translate-v1.athb), [`translate-v1.rgba`](golden/translate-v1.rgba), [`translate-v1.json`](golden/translate-v1.json), and [`translate-manifest.txt`](golden/translate-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

DOMRects are `(25,15,40,30)`, `(110,40,40,40)`, `(195,45,30,20)`, `(30,130,80,60)`, `(45,145,20,20)`, `(130,140,60,50)`, `(145,165,20,20)`, `(220,120,30,20)`, `(280,120,30,20)`, and `(340,120,30,20)`. The nested Ahem glyph starts at `(45,145)`.

Translation vectors are `(15,-5)`, `(10,20)`, `(5,25)`, `(20,10)`, `(5,5)`, `(10,20)`, `(10,20)`, `(0,0)`, `(0,0)`, and `(0,0)`. Used origins are `(5,6)`, `(10,20)`, `(0,0)`, `(40,30)`, `(10,10)`, `(10,15)`, `(10,15)`, `(5,6)`, `(15,10)`, and `(15,10)`. All matrices and origins match Brave computed styles.

The package has **30,656 bytes**, 35 sections, ten 40-byte transform records, eleven commands/batches/draw calls, and one glyph. Loading performs two sequential reads. Package FNV-1a is `0x009D5EC5`; RGBA FNV-1a is `0xF1AAC345`. Brave confirms **0 differing pixels / 307,200**. D3D11 and reference RGBA/statistics match exactly.

## Pass criteria

- Every DOMRect, matrix, origin, and glyph position matches the values above.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled lookups return `NOT_COMPILED`; an invalid flags combination is rejected as `UNSUPPORTED_FORMAT`.
- Repeated, reversed-source-order, and CRLF bakes are byte-identical; both invalid manifests are rejected.
- Package/RGBA identities reproduce and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_transform_translate_smoke athena_transform_translate_disabled_smoke athena_transform_translate_d3d11_smoke --parallel 8
py -3 tools/transform2d_translate_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_transform_translate_smoke.exe --disabled-smoke build/vs26/Debug/athena_transform_translate_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_transform_translate_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_transform_translate" --output-on-failure
```

Scale, rotation, skew, general matrix operations, animations, transitions, and complete CSS Transforms Level 1 remain subsequent work. See [`docs/css-transforms-1.md`](../../../docs/css-transforms-1.md).
