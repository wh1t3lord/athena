# 001263 — CSS Logical Level 1 borders

## What is tested

This case covers all 24 logical border properties: twelve width/style/color longhands, the six two-value `border-block|inline-width`, `border-block|inline-style`, and `border-block|inline-color` shorthands, four full side shorthands, and `border-block`/`border-inline`.

It validates horizontal and vertical writing modes, LTR and RTL inline direction, Q4 widths, all CSS border style IDs, RGBA colors, `currentColor`, `calc()`, inheritance, `initial`/`unset`, invalid declarations, and physical/logical cascade with declaration order and `!important`. The 101 sorted records preserve the winning logical declarations, including declarations whose corresponding physical side wins.

Section 114 adds 16-byte `athena_css3_logical_border_t` records: RGBA color, preorder node, declaration index, unsigned Q4 width or style ID, property, kind, writing mode, direction, shorthand source, and current-color flag. Width records do not store an inapplicable percentage. Indexed and node/property lookup validate all fields without allocation. Feature 109 remains independently switchable at compile time and runtime.

The normative references are CSS Logical Properties Level 1 sections [border widths](https://www.w3.org/TR/css-logical-1/#border-width), [styles](https://www.w3.org/TR/css-logical-1/#border-style), [colors](https://www.w3.org/TR/css-logical-1/#border-color), and [full shorthands](https://www.w3.org/TR/css-logical-1/#border-shorthands), using pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`. Component shorthands accept one or two values; `border-block` and `border-inline` assign the same full border to both sides.

## Inputs

- [`borders.html`](input/borders.html), [`borders.css`](input/borders.css), and [`borders.athbake`](input/borders.athbake) — all properties, longhands, shorthands, inheritance, cascade, invalid values, and computed geometry.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), and [`pixel.athbake`](input/pixel.athbake) — solid border rings for horizontal, vertical-lr, and vertical-rl RTL block flow with zero margins and transparent text.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate Logical directives.
- [`borders-v1.athb`](golden/borders-v1.athb) — core deterministic package.
- [`pixel-v1.athb`](golden/pixel-v1.athb) and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic browser-comparison package and reference pixels.
- [`browser-borders.json`](golden/browser-borders.json) and [`browser-borders.png`](golden/browser-borders.png) — full core Brave capture.
- [`browser-pixel.json`](golden/browser-pixel.json) and [`browser-pixel.png`](golden/browser-pixel.png) — real Brave pixel capture at 640×480, DPR 1, using surface capture.
- [`borders-v1.json`](golden/borders-v1.json) and [`borders-manifest.txt`](golden/borders-manifest.txt) — executable evidence and validation contract.

## Expected behavior

The core package has **10,944 bytes**, 32 sections, ten paint commands, and FNV-1a `0x5D3B7648`. Section 114 contains 101 records. Brave confirms all fifteen DOM rectangles and 120 physical width/style values. A later physical top width wins over a logical declaration; a later logical declaration and logical `!important` win in the other two cascade cases. A vertical block also advances subsequent horizontal siblings by the actual transformed block size.

The pixel package has **4,480 bytes**, 32 sections, FNV-1a `0x7077619C`, and 36 records. Its three commands have no text runs or glyphs. Geometry is `(0,0,40,22)`, `(0,22,22,40)`, and `(0,62,22,32)`. Reference RGBA FNV-1a is `0x07661D2B`; both packages load with two sequential reads.

Brave **159.1.101.68** confirms the three rectangles, all solid styles, and all side colors. The comparison has **90 differing pixels / 307,200 = 0.029297%**, within the required 0.1% ceiling. Differences are antialias coverage on diagonal joins between different side colors; filled side regions and geometry match. D3D11 WARP/reference RGBA is byte-identical. The zero-radius D3D path clips bounded convex side polygons with the same distance rules and excludes the inner rectangle without a cache or additional draw calls.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid manifests are rejected. Malformed properties, sources, directions, flags, kinds, and declaration references in a loaded package return `UNSUPPORTED_FORMAT`; compile-disabled APIs return `NOT_COMPILED`, and runtime-off lookup returns `UNSUPPORTED_FEATURE`.

## Pass criteria

- 101 sorted core records and 36 pixel records match all declared properties, shorthand sources, values, colors, flags, writing modes, and directions.
- Physical/logical cascade, currentColor, inheritance, `initial`/`unset`, and vertical-to-horizontal sibling flow match the executable and Brave oracles.
- Brave remains within `differing_pixels * 1000 <= total_pixels`; D3D11 matches reference RGBA exactly.
- Compile/runtime switches are independent, malformed records are rejected, and deterministic evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_logical_borders_smoke athena_css3_logical_borders_disabled_smoke athena_css3_logical_borders_pixel_smoke athena_css3_logical_borders_d3d11_smoke --parallel 8
py -3 tools/logical1_borders_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_borders_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_borders_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_borders_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_borders_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_logical_borders" --output-on-failure
```

This stage covers logical border width/style/color and their shorthands. Logical radii, float/clear, text-align, and caption-side remain subsequent work. Nonzero-radius D3D tessellation, general border-pattern raster parity, complete Logical 1, full W3C coverage, and general browser-identical rendering are not claimed.
