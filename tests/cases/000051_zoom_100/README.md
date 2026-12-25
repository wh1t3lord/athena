# 000051 — Document zoom 100% identity

## What is tested

This case verifies the default zoom session and the exact identity path through the same package that contains non-default variants. No variant section is needed at 100%.

## Expected behavior

The CSS viewport and physical target are **640×480**, DPR 1. Parent is `(16,16,256,128)`, orange child is `(16,16,400,64)`, and BMP child is `(24,104,64,32)`. Clipping ends at `x=272`. `athena_paint_open_zoom` returns the original layout/display lists with zero frame flags and the original RGBA hash **`0x1840DDC5`**. Brave **159.1.101.67** is the reference; tolerance is **zero**.

## Pass criteria

The selected 100% boxes and commands are byte-identical to `athena_paint_open`. No `ATHENA_RENDER_TARGET_ZOOMED` flag is required. Browser and Athena images have zero different pixels and zero channel deltas. `tools/check_manifests.py` verifies the identity hash and all golden provenance.

## Run

```sh
athena_zoom_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb 100
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH --work build/zoom-verification
athena_conformance --root . --case 000051
```

See [the source-to-pixel baseline](../000047_source_to_pixel/README.md) and [zoom contract](../../../docs/document-zoom.md).
