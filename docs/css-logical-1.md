# CSS Logical Properties Level 1

The current stages implement dimension, margin, padding, inset, and border properties from [CSS Logical Properties Level 1](https://www.w3.org/TR/css-logical-1/), together with corresponding definitions in [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/). Pinned source revision: `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 109 and `ATHENA_LOGICAL1_ENABLED` default to enabled. Runtime feature selection is independent. Compile-off APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 112 stores 12-byte records: preorder node, declaration index, signed Q4 length and percentage components, property, kind, writing mode, and reserved byte. Records are sorted by node and property and validated before indexed or binary lookup. No pointers or allocations are needed during queries.

The supported properties are `block-size`, `inline-size`, `min-block-size`, `min-inline-size`, `max-block-size`, and `max-inline-size`. Value kinds distinguish `auto`, length, percentage, mixed `calc()`, and `none`. Inheritance, initial/unset values, invalid declarations, zero percentages, and CSS-wide priorities are exercised. Q4 serialization uses the shared checked range and rejects overflow.

## Physical mapping and cascade

Horizontal writing maps inline size to width and block size to height. Vertical writing maps inline size to physical height and block size to physical width. The existing Writing Modes pre/post layout transforms preserve this result while flow positions are transformed.

Logical declarations feed the existing Sizing3 preferred/constraint records and physical layout fields during baking. Matched package loading performs no mapping or layout. Physical constraints retain the order `[min-width, max-width, min-height, max-height]`; no second sizing engine or hidden cache is introduced.

Physical and logical declarations are compared after all rules using the normal origin/importance/specificity/order priorities and declaration indices. A later physical declaration can win, while logical `!important` wins over a later normal physical declaration. This avoids the incorrect unconditional logical remap that otherwise depends on property naming or source order.

## Executable evidence

Case `001261_css3_logical_size` has **6,144 bytes**, 35 sections, and FNV-1a `0x68413255`. It contains 26 dimension records, twelve boxes, four commands, and no text runs or glyphs. Reference RGBA FNV-1a is `0xBF9617C5`; loading performs two sequential reads.

Brave 159.1.101.68 confirms five display/computed/rectangle results and **0 differing pixels / 307,200** for the four colored boxes. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%). The fixture has no visible text; exact records and geometry are asserted separately.

Repeated bakes, reversed source order, and CRLF inputs produce identical packages. Invalid profiles and duplicate directives are rejected. Malformed loaded records return `UNSUPPORTED_FORMAT`.

## Margins, padding and insets

Section 113 adds 14-byte `athena_css3_logical_edge_t` records for all 19 margin/padding/inset properties. Longhands store Q4 values, percentages, kinds, writing mode, direction, and shorthand source. Shorthands expand during baking, so indexed and binary lookup work without runtime expansion or allocation.

Horizontal LTR/RTL and vertical-lr/rl mappings use the final computed writing mode and direction. Physical and logical declarations use normal priorities plus declaration indices, including physical and logical shorthands. Vertical transforms swap Q4 values, percentages, auto flags, and float arrays together. A flow correction places the next sibling after the transformed vertical block size.

Case `001262_css3_logical_edges` contains 66 records in a **9,664-byte** package with 37 sections and FNV-1a `0x101E08E0`. Its separate **4,416-byte** pixel package has 37 sections, FNV-1a `0x7E63C9A5`, and twelve padding records. Brave confirms three display/computed/rectangle results and **0 differing pixels / 307,200**; D3D11 matches reference RGBA, which has FNV-1a `0xD6599D61`. Repeated/reversed/CRLF builds are deterministic, and two invalid manifests are rejected. Compile/runtime switches are independent.

Run the edge evidence with:

```bat
py -3 tools/logical1_edges_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_edges_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_edges_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_edges_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_edges_d3d11_smoke.exe --check
```

## Border width, style and color

Section 114 stores 16-byte `athena_css3_logical_border_t` records for all 24 border width/style/color properties and their shorthands. Records contain RGBA, preorder node, declaration index, unsigned Q4 width or style ID, property, kind, writing mode, direction, shorthand source, and a current-color flag. Width records omit percentage storage because border widths do not accept percentages. Queries use sorted node/property lookup without allocation.

Component shorthands accept one or two values. `border-block` and `border-inline` assign the same full border to both sides. Logical records survive physical cascade conflicts so the specified logical value remains inspectable, while the physical border used for layout follows normal priorities and declaration order. Current colors are resolved after all declarations. Vertical border widths, colors, styles, and solid flags use the same axis mapping as the transformed boxes. A block vertical writing root also advances subsequent horizontal siblings by its actual transformed block size.

Case `001263_css3_logical_borders` contains 101 records in an **11,008-byte** package with 36 sections, ten commands, and FNV-1a `0xBB365DE0`. Brave confirms all fifteen rectangles and 120 physical width/style values. Its **4,544-byte** pixel package has 36 sections, FNV-1a `0xFAC592C3`, 36 records, and reference RGBA `0x07661D2B`. The three solid border-ring fixtures match all rectangles, styles, and side colors. There are **90 antialiased diagonal-join differences / 307,200** (0.029297%), within the 0.1% gate. D3D11 zero-radius tessellation matches reference RGBA exactly; nonzero-radius D3D remains unsupported in this profile.

Run the border evidence with:

```bat
py -3 tools/logical1_borders_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_borders_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_borders_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_borders_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_borders_d3d11_smoke.exe --check
```

## Logical corner radii

Section 115 stores 16-byte `athena_css3_logical_radius_t` records for all four logical corner properties. Records contain preorder node, declaration index, nonnegative Q4 lengths and percentages, percentage/elliptical flags, writing mode, and direction. There is no shorthand source field. Queries use sorted node/property lookup without allocation.

The block start/end selects the first logical side and the inline start/end selects the second. Mapping produces every physical corner for horizontal and vertical LTR/RTL writing. Pure lengths, percentages, and pure-length calc are supported by the bounded physical Border3 profile. Mixed length+percentage calc in one component remains unsupported. Percentage axes use the actual physical box dimensions, including the swapped vertical dimensions. Physical/logical radius declarations use normal importance, specificity, and source order; logical records remain inspectable when a physical declaration wins.

Case `001264_css3_logical_radius` contains 16 records in a **6,272-byte** package with 36 sections, eight commands, and FNV-1a `0x78547988`. Brave confirms seven core rectangles and the cascade values 4px/12px/4px. Its **3,968-byte** pixel package has 36 sections, FNV-1a `0x54870349`, twelve records, and reference RGBA `0xA8C753DD`. The compact four-corner fixtures cover 2px, 4×2px, 6px, and 12.5%×25% values. Brave confirms all three rectangles and twelve corner values. There are **141 antialiased contour differences / 307,200** (0.045898%), within the 0.1% gate. The reference profile uses hard-edge contours; nonzero-radius D3D explicitly returns `UNSUPPORTED_FEATURE` and cleans up the target.

Run the radius evidence with:

```bat
py -3 tools/logical1_radius_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_radius_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_radius_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_radius_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_radius_d3d11_smoke.exe --check
```

## Logical keywords

Section 116 stores 12-byte `athena_css3_logical_keyword_t` records for `float: inline-start/end`, `clear: inline-start/end`, `text-align: start/end`, and `caption-side: inline-start/end`. Records contain preorder node, declaration index, property and kind, specified keyword, containing-block writing mode/direction, physical mapping, CSS-wide flags, and a reserved byte. Queries use sorted node/property lookup without allocation.

Float, clear, and caption mapping uses the containing block; text-align uses the element itself. Physical/logical declarations use source order, specificity, and importance. Vertical floats contribute their transformed width and height to float bounds, while clear receives the actual transformed bottom. Empty inline-block boxes use a font-derived baseline and participate in start/end alignment even without glyphs.

Case `001265_css3_logical_keywords` contains 28 records in a **14,976-byte** package with 38 sections, 64 commands, and FNV-1a `0xBA895A96`. Brave confirms 24 computed values and five float positions. Its **7,552-byte** pixel package has 37 sections, FNV-1a `0x5C716418`, eight records, and reference RGBA `0x253474C5`. Logical floats, clear, and three empty inline-block cases produce **0 differing pixels / 307,200**, and D3D11 matches reference RGBA exactly. Four caption values have a documented Chromium delta: this Brave version returns `top` for logical and physical side keywords, while Athena supports the specified left/right mapping.

Run the keyword evidence with:

```bat
py -3 tools/logical1_keywords_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_keywords_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_keywords_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_keywords_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_keywords_d3d11_smoke.exe --check
```

General multiline inline-block alignment and vertical table layout remain subsequent work. Every Logical package also carries empty optional sections 117 and 118, introduced by the Flexbox container/item stages; their directory identities are regenerated and validated while all previous geometry and RGBA assertions remain executable.

## Validation

```bat
py -3 tools/logical1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_logical" --output-on-failure
```

General multiline inline-block alignment and vertical table layout remain subsequent stages. Complete Logical 1, full WPT, general border-pattern raster parity, and general browser-identical rendering are not claimed.
