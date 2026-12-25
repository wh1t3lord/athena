# 000056 — Document zoom 300%

## What is tested

The 300% variant checks enlarged solid rectangles, parent clipping, and the embedded 1×1 BMP under a reduced CSS viewport.

## Expected behavior

The CSS viewport is **213×160** (fractional width about 213.333). Parent is `(48,48,768,384)`, orange child is `(48,48,1200,192)`, and BMP child is `(72,312,192,96)`. Physical output remains **640×480 at DPR 1**. Brave **159.1.101.67**, native zoom commands, and zero pixel tolerance define the comparison.

## Pass criteria

The stored base target, rather than the truncated CSS width, determines the 640×480 output. Athena matches the real Brave PNG for every RGBA channel; all difference metrics in `golden/manifest.txt` are zero.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 300
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000056
```

See [the shared package](../000048_zoom_025/README.md) and [zoom contract](../../../docs/document-zoom.md).
