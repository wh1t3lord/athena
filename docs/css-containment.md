# CSS Containment Levels 1 and 3 implementation notes

## Scope

Athena parses `none`, `strict`, `content`, and order-independent `layout`, `style`, `paint`, `size`, and `inline-size` flags. Duplicate tokens, shorthand mixed with other tokens, and unknown values are invalid declarations. `initial`, `inherit`, and `unset` use the existing non-inherited property model.

For block and inline-block principal boxes, layout containment isolates the inner flow from external floats and prevents contained floats from propagating outward. A block-formatting root following an external float moves below that float. Size containment removes content contribution from automatic block size and intrinsic inline size while children still receive layout. Paint containment creates an absolute/fixed containing block and intersects descendants with the padding-box clip.

Computed `style` is serialized. Counter/style scoping, general inline-element behavior, all fragmentation/stacking effects, and complete [Contain 1](https://www.w3.org/TR/css-contain-1/) or [Contain 3](https://www.w3.org/TR/css-contain-3/) are not claimed in this stage.

## Binary and API model

Default-on feature 118 and `ATHENA_CONTAINMENT_ENABLED` use the extension bitmap independently of other CSS modules. A manifest enables it with `containment` under `css-profile css3`.

Optional section 160 stores 16-byte `athena_containment_t` records: node and declaration IDs, computed flags, effective flags, and four Q4 border widths for padding-box validation. `athena_containment_at()` and binary `athena_containment()` expose validated lookups. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`.

Layout, size, clip, and containing-block effects are baked offline. Runtime clip validation independently recomputes overflow, containment, parent intersection, and Q4 border adjustments before opening a paint frame. No runtime parsing, allocation, DOM rebuild, or relayout is performed.

## Executable evidence

Case `001307_css3_containment` contains nine records and eighteen parent/child DOMRects. The package is **12,352 bytes**, has 31 sections and FNV-1a `0x5083DE29`; reference RGBA is `0x447C603D`. It emits 20 commands, 16 batches, 14 clips, and 15 draw calls.

Brave **159.1.101.68**, 640×480, DPR 1 confirms every computed value and rectangle. The size container is 128×8, inline-size is 0×30, and the layout-contained block starts at y=360 after the external float. Reference and D3D11 match the browser PNG with **0 differing pixels / 307,200**. Invalid CSS values produce no records; repeated, reversed-source-order, and CRLF bakes are byte-identical.

Run:

```bat
py -3 tools/containment_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_containment_smoke.exe --disabled-smoke build/vs26/Debug/athena_containment_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_containment_d3d11_smoke.exe --check
```

Refresh the browser oracle after reviewing an input or environment change:

```bat
py -3 tools/containment_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
