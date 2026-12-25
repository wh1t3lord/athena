# 000050 — Document zoom 75%

## What is tested

The shared fixture is opened at 75% through `athena_paint_open_zoom`, independently of other sessions and OS DPR.

## Expected behavior

The CSS viewport is **853×640**, rounded from 640×100/75 and 480×100/75; the physical target remains **640×480**. Parent is `(12,12,192,96)`, orange child is `(12,12,300,48)`, and BMP child is `(18,78,48,24)`. Clipping ends at `x=204`. Brave **159.1.101.67**, native Win32 zoom commands, DPR 1, and zero channel tolerance define the comparison.

## Pass criteria

The exact precomputed 75% profile is selected. Athena and the committed Brave PNG match all pixels, and `golden/manifest.txt` records zero for every difference metric. Rendering without `ATHENA_RENDER_TARGET_ZOOMED` is rejected.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 75
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000050
```

See the [shared fixture](../000048_zoom_025/input/site.css) and [document zoom contract](../../../docs/document-zoom.md).
