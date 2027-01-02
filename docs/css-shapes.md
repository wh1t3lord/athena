# CSS Shapes implementation notes

## Scope

Athena feature 123 serializes `shape-outside: inset(...)`, `shape-margin`, `shape-image-threshold`, and the historical `shape` declaration into optional section 167. The manifest directive is `shapes1` under `css-profile css3`; `ATHENA_SHAPES1_ENABLED` and the runtime extension flag independently control compiled and enabled support.

The executed layout profile covers horizontal left floats followed by atomic inline-block boxes. A right inset reduces the exclusion boundary. For this atomic-inline profile, shape margin restores that boundary by at most the inset amount, matching the measured Brave behavior. Text line shaping, image-derived alpha exclusions, circle/ellipse/polygon/url shapes, exclusion positioning, and complete [CSS Shapes 1](https://www.w3.org/TR/css-shapes-1/) remain pending. `shape-image-threshold` is a validated computed record in this stage; it does not claim image-alpha rasterization. The historical `shape` property is preserved separately and cannot overwrite the active `shape-outside` state.

## Binary and C99 API

Each `athena_shape_t` is exactly 22 bytes: node/declaration IDs, kind, bit flags, four Q4 inset components, Q4 margin, Q8 threshold, and a reserved field. Records are ordered by `(node, kind)`. `athena_shape_at()` and binary `athena_shape()` validate section version/stride/order, declaration/property consistency, node kind, flags, threshold range, and reserved data. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled calls return `NOT_COMPILED`. A matched package retains the two-sequential-read loading path and performs no parsing or relayout.

## Executable evidence

Case `001313_css3_shapes` has ordinary, inset-plus-margin, and inset-only floats. Their following inline-block x coordinates are **60**, **240**, and **390**. The package is **5,952 bytes**, has 30 sections and five records, FNV-1a `0x6C5FA134`, and RGBA FNV-1a `0x67A995B5`. It emits six commands/batches/draw calls.

Brave **159.1.101.68**, 640×480/DPR 1, confirms all three DOMRects and computed `inset(0px 10px 0px 0px)`, `shape-margin: 10px`, and threshold `0.25`. It reports the historical `shape` property unsupported. Reference and D3D11 match the browser with **0 differing pixels / 307,200**. Repeated, reversed-source-order, and CRLF bakes are byte-identical; two invalid manifests are rejected and invalid declarations produce no records.

Run:

```bat
py -3 tools/shapes_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_shapes_smoke.exe --disabled-smoke build/vs26/Debug/athena_shapes_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_shapes_d3d11_smoke.exe --check
```

Refresh the browser oracle after reviewing an input or environment change:

```bat
py -3 tools/shapes_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
