# 000054 — Document zoom 200%

## What is tested

The 200% variant is loaded from the shared 19-level package and rendered against a fixed physical target.

## Expected behavior

The CSS viewport is **320×240**. Parent is `(32,32,512,256)`, orange child is `(32,32,800,128)`, and BMP child is `(48,208,128,64)`. The orange clip ends at `x=544`. Brave **159.1.101.67**, Windows native zoom commands, DPR 1, and zero channel tolerance define the expected output.

## Pass criteria

The binary lookup selects the exact 200% profile, clips and image geometry are scaled at the raster boundary, and every RGBA pixel equals the real browser capture. `golden/manifest.txt` records zero difference metrics.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 200
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000054
```

See [shared inputs](../000048_zoom_025/input/index.html) and [the zoom contract](../../../docs/document-zoom.md).
