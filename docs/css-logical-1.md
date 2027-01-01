# CSS Logical Properties Level 1

The current stage implements the six dimension properties from [CSS Logical Properties Level 1](https://www.w3.org/TR/css-logical-1/#dimension-properties), together with their corresponding definitions in [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/). Pinned source revision: `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 109 and `ATHENA_LOGICAL1_ENABLED` default to enabled. Runtime feature selection is independent. Compile-off APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 112 stores 12-byte records: preorder node, declaration index, signed Q4 length and percentage components, property, kind, writing mode, and reserved byte. Records are sorted by node and property and validated before indexed or binary lookup. No pointers or allocations are needed during queries.

The supported properties are `block-size`, `inline-size`, `min-block-size`, `min-inline-size`, `max-block-size`, and `max-inline-size`. Value kinds distinguish `auto`, length, percentage, mixed `calc()`, and `none`. Inheritance, initial/unset values, invalid declarations, zero percentages, and CSS-wide priorities are exercised. Q4 serialization uses the shared checked range and rejects overflow.

## Physical mapping and cascade

Horizontal writing maps inline size to width and block size to height. Vertical writing maps inline size to physical height and block size to physical width. The existing Writing Modes pre/post layout transforms preserve this result while flow positions are transformed.

Logical declarations feed the existing Sizing3 preferred/constraint records and physical layout fields during baking. Matched package loading performs no mapping or layout. Physical constraints retain the order `[min-width, max-width, min-height, max-height]`; no second sizing engine or hidden cache is introduced.

Physical and logical declarations are compared after all rules using the normal origin/importance/specificity/order priorities and declaration indices. A later physical declaration can win, while logical `!important` wins over a later normal physical declaration. This avoids the incorrect unconditional logical remap that otherwise depends on property naming or source order.

## Executable evidence

Case `001261_css3_logical_size` has **6,016 bytes**, 30 sections, and FNV-1a `0xB14F1067`. It contains 26 dimension records, twelve boxes, four commands, and no text runs or glyphs. Reference RGBA FNV-1a is `0xBF9617C5`; loading performs two sequential reads.

Brave 159.1.101.68 confirms five display/computed/rectangle results and **0 differing pixels / 307,200** for the four colored boxes. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%). The fixture has no visible text; exact records and geometry are asserted separately.

Repeated bakes, reversed source order, and CRLF inputs produce identical packages. Invalid profiles and duplicate directives are rejected. Malformed loaded records return `UNSUPPORTED_FORMAT`.

## Margins, padding and insets

Section 113 adds 14-byte `athena_css3_logical_edge_t` records for all 19 margin/padding/inset properties. Longhands store Q4 values, percentages, kinds, writing mode, direction, and shorthand source. Shorthands expand during baking, so indexed and binary lookup work without runtime expansion or allocation.

Horizontal LTR/RTL and vertical-lr/rl mappings use the final computed writing mode and direction. Physical and logical declarations use normal priorities plus declaration indices, including physical and logical shorthands. Vertical transforms swap Q4 values, percentages, auto flags, and float arrays together. A flow correction places the next sibling after the transformed vertical block size.

Case `001262_css3_logical_edges` contains 66 records in a **9,600-byte** package with FNV-1a `0x3FC28ED1`. Its separate **4,288-byte** pixel package has FNV-1a `0x987CA7E5` and twelve padding records. Brave confirms three display/computed/rectangle results and **0 differing pixels / 307,200**; D3D11 matches reference RGBA, which has FNV-1a `0xD6599D61`. Repeated/reversed/CRLF builds are deterministic, and two invalid manifests are rejected. Compile/runtime switches are independent.

Run the edge evidence with:

```bat
py -3 tools/logical1_edges_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_edges_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_edges_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_edges_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_edges_d3d11_smoke.exe --check
```

Logical borders, radii, float/clear, text-align, and caption-side remain subsequent work.

## Validation

```bat
py -3 tools/logical1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_logical" --output-on-failure
```

Logical margins, padding, insets, borders, radii, float/clear, text-align, and caption-side remain subsequent stages. Complete Logical 1, full WPT, and general browser-identical rendering are not claimed.
