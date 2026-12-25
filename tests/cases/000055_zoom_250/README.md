# 000055 — Document zoom 250%

## What is tested

This case exercises the 250% variant, including clipping of content that extends beyond the physical viewport.

## Expected behavior

The CSS viewport is **256×192**. Parent is `(40,40,640,320)`, orange child is `(40,40,1000,160)`, and BMP child is `(60,260,160,80)`. The parent clip ends at `x=680`, beyond the 640-pixel target. Brave **159.1.101.67**, native zoom commands, DPR 1, and zero channel tolerance are required.

## Pass criteria

Raster clipping respects both the baked parent clip and target bounds. Athena matches every browser pixel; `golden/manifest.txt` records the environment, hashes, and three zero difference metrics.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 250
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000055
```

See [the zoom contract](../../../docs/document-zoom.md) and [CSS Overflow](https://www.w3.org/TR/css-overflow-3/#valdef-overflow-hidden).
