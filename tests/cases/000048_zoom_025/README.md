# 000048 — Document zoom 25%

## What is tested

The shared HTML/CSS/BMP fixture is baked once with 18 non-default variants plus the original 100% sections. This case selects 25% through an independent 8-byte `athena_zoom_config_t`. Loading uses exactly two sequential reads; lookup performs no parsing, layout, allocation, or bitmap stretching.

## Expected behavior

The effective CSS viewport is **2560×1920** and the physical target is **640×480 at DPR 1**. Parent geometry is `(4,4,64,32)`, the oversized orange child is `(4,4,100,16)`, and the 1×1 BMP child is `(6,28,16,8)`. The clip ends at `x=68`. The BMP decodes to `#40C080`.

Brave **159.1.101.67**, Windows, native Win32 zoom commands, `Page.captureScreenshot` with `fromSurface=true`, and `zoom_driver=native-win32-command` define the reference. Real Ctrl shortcuts are verified separately by `000060_zoom_controls`. Pixel tolerance is **zero**.

## Pass criteria

`golden/zoom-variants-v1.athb` is deterministic and all its section offsets remain relative. `golden/manifest.txt` records the package/RGBA/PNG hashes and environment. Athena and Brave have `different_pixels=0`, `max_channel_delta=0`, and `total_channel_delta=0`; the expected RGBA hash is `0x9982A5C5`. Missing variants and incorrectly sized/flagged targets are rejected.

## Run

```sh
athena_bake --manifest tests/cases/000048_zoom_025/input/zoom.athbake \
  --output tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb \
  --paint --viewport 640x480 --font-size 16 \
  --zoom 25,33,50,67,75,80,90,100,110,125,133,140,150,175,200,250,300,400,500
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 25
```

Use `python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification` to reproduce all 19 real browser comparisons. See [the zoom contract](../../../docs/document-zoom.md) and [CSS Values and Units](https://www.w3.org/TR/css-values-3/#viewport-relative-lengths).
