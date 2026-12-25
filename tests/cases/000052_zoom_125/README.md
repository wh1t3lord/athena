# 000052 — Document zoom 125%

## What is tested

This case selects the 125% layout/display-list variant and checks that the smaller effective CSS viewport changes layout independently of the 640×480 physical target.

## Expected behavior

The CSS viewport is **512×384**. Parent is `(20,20,320,160)`, orange child is `(20,20,500,80)`, and BMP child is `(30,130,80,40)`. The orange clip ends at `x=340`. Brave **159.1.101.67**, Windows native zoom commands, DPR 1, and zero pixel/channel tolerance are required.

## Pass criteria

`athena_paint_open_zoom` selects the exact 125% profile and a zoomed target renders the correct physical pixels. `golden/manifest.txt` records both viewport sizes and all hashes; all difference metrics must be zero.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 125
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000052
```

See [shared inputs](../000048_zoom_025/input/site.css) and [the zoom contract](../../../docs/document-zoom.md).
