# 000058 — Document zoom 500%

## What is tested

This case exercises the maximum measured keyboard zoom, the smallest effective CSS viewport, and saturated stepping at the upper endpoint.

## Expected behavior

The CSS viewport is **128×96** and physical output is **640×480**. Parent is `(80,80,1280,640)`, orange child is `(80,80,2000,320)`, and BMP child is `(120,520,320,160)`. Content outside the physical target is clipped. Brave **159.1.101.67**, Windows native zoom commands, DPR 1, and zero pixel tolerance define the reference.

## Pass criteria

`athena_zoom_step` remains at 500% when asked to advance. The variant renders correctly with a zoomed target, every pixel equals the real browser screenshot, and all difference metrics in `golden/manifest.txt` are zero.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 500
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000058
```

See [the measured controls](../000060_zoom_controls/README.md) and [zoom contract](../../../docs/document-zoom.md).
