# 001262 — CSS Logical Level 1 margins, padding and insets

## What is tested

This case covers all 19 margin/padding/inset properties: four margin longhands plus `margin-block`/`margin-inline`, four padding longhands plus `padding-block`/`padding-inline`, four inset longhands plus `inset-block`/`inset-inline`/`inset`.

It validates shorthand expansion, horizontal and vertical writing modes, LTR and RTL inline direction, lengths, percentages, `auto`, inheritance, physical/logical cascade, and vertical flow correction. Sixty-six records cover every longhand, while the separate pixel package contains twelve padding records.

Section 113 adds 14-byte `athena_css3_logical_edge_t` records. Each record contains a preorder node, winning declaration index, signed Q4 length and percentage components, logical property, value kind, writing mode, direction, shorthand source, and reserved byte. Indexed and node/property lookup validate all fields without allocation. Feature 109 remains independently switchable at compile time and runtime.

The normative references are CSS Logical Properties Level 1 sections [margins](https://www.w3.org/TR/css-logical-1/#margin-properties), [padding](https://www.w3.org/TR/css-logical-1/#padding-properties), and [insets](https://www.w3.org/TR/css-logical-1/#position-properties), using pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Inputs

- [`edges.html`](input/edges.html), [`edges.css`](input/edges.css), and [`edges.athbake`](input/edges.athbake) — all 19 properties, longhands, shorthands, auto/percent, inheritance, and cascade.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), and [`pixel.athbake`](input/pixel.athbake) — three block-flow padding cases with zero margins, horizontal/vertical writing, and RTL.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate Logical directives.
- [`edges-v1.athb`](golden/edges-v1.athb) — core deterministic package.
- [`pixel-v1.athb`](golden/pixel-v1.athb) and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic browser-comparison package and reference pixels.
- [`browser-edges.json`](golden/browser-edges.json) and [`browser-edges.png`](golden/browser-edges.png) — full core browser capture.
- [`browser-pixel.json`](golden/browser-pixel.json) and [`browser-pixel.png`](golden/browser-pixel.png) — real Brave pixel capture at 640×480, DPR 1, using surface capture.
- [`edges-v1.json`](golden/edges-v1.json) and [`edges-manifest.txt`](golden/edges-manifest.txt) — executable evidence and validation contract.

## Expected behavior

The core package has **9,664 bytes**, 37 sections, and FNV-1a `0x101E08E0`. Section 113 contains 66 sorted records. Horizontal margin/padding geometry is `(4, 8, 72, 38)` with margins `(8, 6, 12, 4)`. A later physical `margin-left: 20px` wins over a logical declaration, while logical `!important` preserves 12px.

The pixel package has **4,416 bytes**, 37 sections, FNV-1a `0x7E63C9A5`, and twelve records. Its commands have no text runs or glyphs. Horizontal padding geometry is `(0, 0, 72, 38)`, vertical is `(0, 38, 32, 56)`, and vertical-rl RTL is `(0, 94, 26, 47)`. Reference RGBA FNV-1a is `0xD6599D61`; both packages load with two sequential reads.

Writing-mode transforms swap Q4 lengths, percentages, auto flags, and float arrays together. Flow correction then accounts for the transformed block size, so the next sibling begins after the actual vertical box rather than the horizontal proxy box.

Brave **159.1.101.68** confirms three display/computed/rectangle results and **0 differing pixels / 307,200** for the three colored boxes. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%). Text is transparent; binary records and geometry are checked separately.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid manifests are rejected. Malformed properties, sources, directions, and declaration references in a loaded package return `UNSUPPORTED_FORMAT`.

## Pass criteria

- Sixty-six sorted records match all 19 properties, shorthand sources, values, kinds, writing modes, and directions.
- Horizontal/vertical LTR/RTL mapping, auto/percentage behavior, inheritance, and physical/logical cascade are correct.
- Brave satisfies zero differences in the supported pixel profile; D3D11 matches reference RGBA.
- Compile/runtime switches are independent, malformed records are rejected, and deterministic evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_logical_edges_smoke athena_css3_logical_edges_disabled_smoke athena_css3_logical_edges_pixel_smoke athena_css3_logical_edges_d3d11_smoke --parallel 8
py -3 tools/logical1_edges_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_edges_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_edges_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_edges_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_edges_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_logical_edges" --output-on-failure
```

This stage covers margins, padding, and insets. Logical borders, radii, float/clear, text-align, and caption-side remain subsequent work. Complete Logical 1, full W3C coverage, and general browser-identical rendering are not claimed.
