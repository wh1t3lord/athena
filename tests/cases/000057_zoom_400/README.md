# 000057 — Document zoom 400%

## What is tested

This case verifies the measured 400% keyboard step and the corresponding precomputed layout/display-list variant.

## Expected behavior

The effective CSS viewport is **160×120**; physical output is **640×480**. Parent is `(64,64,1024,512)`, orange child is `(64,64,1600,256)`, and BMP child is `(96,416,256,128)`. The parent clip ends at `x=1088`, so viewport clipping is visible. Brave **159.1.101.67**, native zoom commands, DPR 1, and zero pixel tolerance are required.

## Pass criteria

The variant percent is exactly 400, the measured browser factor is 4.0, and all Athena pixels match the committed Brave screenshot. `golden/manifest.txt` records zero difference metrics and the actual CSS viewport.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 400
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000057
```

See [the measured ladder](../000060_zoom_controls/README.md) and [zoom contract](../../../docs/document-zoom.md).
