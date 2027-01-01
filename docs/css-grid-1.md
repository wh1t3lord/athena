# CSS Grid Level 1 implementation notes

## Scope

Athena currently implements a bounded explicit-grid profile. The implementation references [CSS Grid Layout Level 1](https://www.w3.org/TR/css-grid-1/), including [explicit grids](https://www.w3.org/TR/css-grid-1/#explicit-grids), [track sizing](https://www.w3.org/TR/css-grid-1/#track-sizing), and [automatic placement](https://www.w3.org/TR/css-grid-1/#auto-placement-algo). Support is recorded per behavior through executable cases rather than inferred from the specification inventory.

## Binary and API model

Feature 111 and sections 119–121 are append-only. `ATHENA_GRID1_ENABLED` defaults to 1 and physically removes the implementation when set to 0. Runtime feature lookup uses the existing extension bitmap without changing the C ABI.

Each record is exactly 12 bytes:

- `athena_css3_grid_container_t`: preorder node, first track, column/row counts, display declaration, block/inline display, and bit flags.
- `athena_css3_grid_track_t`: owner node, declaration, signed Q4 length/percentage, axis, sizing kind, and cascade flags.
- `athena_css3_grid_item_t`: preorder node, declaration, one-based column/row lines, 8-bit spans, and placement/cascade bit flags.

Containers own contiguous columns followed by rows. C99 indexed and lookup APIs validate strides, ordering, ranges, ownership, counts, and record flags. Unknown old-package behavior is unchanged because these sections are optional and old IDs retain their strides.

## Explicit tracks and placement

Stage 5.12.1 supports fixed lengths and percentages. Lengths are stored in Q4 pixels; percentages resolve against the grid container's inner physical axis size. Grid items with automatic dimensions stretch to their assigned areas.

Placement first reserves items with definite numeric row and column lines. Automatic items then scan cells in row-flow DOM order and skip occupied cells. Definite overlaps remain legal. The lookup-based implementation does not allocate an occupancy matrix or another layout tree. Track sizes, origins, and final coordinates are serialized into existing linear layout boxes during baking.

Case `001284_css3_grid_explicit` has a **7,104-byte** package with 34 sections, three containers, twelve tracks, eight items, eight commands/batches/draw calls, and FNV-1a `0xA136812A`. Reference RGBA is `0xC53E191D`. Brave confirms **11 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Compile-time and runtime disable paths, malformed-record rejection, repeated/reversed/CRLF determinism, and two negative manifests are covered.

Run:

```bat
py -3 tools/grid1_explicit_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_explicit_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_explicit_d3d11_smoke.exe --check
```

Spanning, `fr` tracks, intrinsic/implicit tracks, alignment, and complete CSS Grid Level 1/WPT are subsequent work.
