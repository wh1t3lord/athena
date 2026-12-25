# 000049 — Document zoom 50%

## What is tested

This case selects the 50% precomputed variant from the shared package documented in `000048_zoom_025`. The same DOM, CSS, and embedded BMP are reused; only layout/display-list sections are selected.

## Expected behavior

The effective CSS viewport is **1280×960**, with a physical **640×480 DPR 1** target. Parent is `(8,8,128,64)`, orange child is `(8,8,200,32)`, and BMP child is `(12,56,32,16)`. The orange rectangle is clipped at `x=136`. Brave **159.1.101.67** uses native zoom commands on Windows. Pixel tolerance is **zero**.

## Pass criteria

The runner performs two package reads, renders the selected variant, and compares every RGBA8 channel with the committed Brave screenshot. `golden/manifest.txt` contains the measured hashes and environment; all three difference metrics must be zero. The golden image must not be produced by scaling the 100% bitmap.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 50
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000049
```

References: [shared inputs](../000048_zoom_025/input/index.html), [zoom contract](../../../docs/document-zoom.md), and [Chromium zoom behavior](../../../tests/standards/references.txt).
