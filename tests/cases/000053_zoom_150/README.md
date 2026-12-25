# 000053 — Document zoom 150% and viewport rounding

## What is tested

This case checks 150% and the distinction between the integer CSS client viewport and the physical render target. Multiplying the truncated CSS width must not be used to reconstruct target dimensions.

## Expected behavior

Brave reports CSS client viewport **426×320** and a fractional visual CSS width of about 426.667; the physical target stays **640×480**. Parent is `(24,24,384,192)`, orange child is `(24,24,600,96)`, and BMP child is `(36,156,96,48)`. The clip ends at `x=408`. Brave **159.1.101.67**, native zoom commands, DPR 1, and zero pixel tolerance are required.

## Pass criteria

The variant supplies the original base target dimensions. Rendering succeeds at 640×480 with `ATHENA_RENDER_TARGET_ZOOMED`; using 426×320 is rejected. Every RGBA channel matches the real Brave screenshot, with all difference metrics zero.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 150
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000053
```

See [the zoom contract](../../../docs/document-zoom.md) for the stored base-dimension rule.
