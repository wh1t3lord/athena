# 001264 — CSS Logical Level 1 corner radii

## What is tested

This case covers `border-start-start-radius`, `border-start-end-radius`, `border-end-start-radius`, and `border-end-end-radius` with lengths, percentages, elliptical and circular values, pure-length `calc()`, inheritance, `initial`/`unset`, and physical/logical cascade. Horizontal, vertical-lr, and vertical-rl RTL mappings validate every physical corner.

Section 115 adds 16-byte `athena_css3_logical_radius_t` records: preorder node, declaration index, signed nonnegative Q4 horizontal/vertical lengths and percentages, logical property, percentage/elliptical flags, writing mode, and direction. Indexed and node/property lookup validate all fields without allocation. Feature 109 remains independently switchable at compile time and runtime.

The normative reference is [CSS Logical Properties Level 1 — Flow-Relative Corner Rounding](https://www.w3.org/TR/css-logical-1/#border-radius-properties), pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`. The first start/end component selects the block side and the second selects the inline side. Existing Border3 records receive the mapped physical corners, so matched loading performs no remapping.

## Inputs

- [`radius.html`](input/radius.html), [`radius.css`](input/radius.css), and [`radius.athbake`](input/radius.athbake) — all four properties, physical pixel values, inheritance, initial/unset, cascade, and bounded invalid/unsupported inputs.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), and [`pixel.athbake`](input/pixel.athbake) — four nonzero corners at 2px, 4×2px, 6px, and 12.5%×25% for horizontal, vertical-lr, and vertical-rl RTL blocks.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate Logical directives.
- [`radius-v1.athb`](golden/radius-v1.athb) — core deterministic package.
- [`pixel-v1.athb`](golden/pixel-v1.athb) and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic browser-comparison package and reference pixels.
- [`browser-radius.json`](golden/browser-radius.json) and [`browser-radius.png`](golden/browser-radius.png) — full core Brave capture.
- [`browser-pixel.json`](golden/browser-pixel.json) and [`browser-pixel.png`](golden/browser-pixel.png) — real Brave pixel capture at 640×480, DPR 1, using surface capture.
- [`radius-v1.json`](golden/radius-v1.json) and [`radius-manifest.txt`](golden/radius-manifest.txt) — executable evidence and validation contract.

## Expected behavior

The core package has **6,208 bytes**, 34 sections, eight paint commands, and FNV-1a `0xA812AE3E`. Section 115 contains 16 records. Brave confirms all seven rectangles. Physical/logical cascade follows declaration order: physical-after produces 4px, logical-after produces 12px, and logical `!important` produces 4px. Vertical percentages use the actual physical axes: a 10%×20% corner becomes 3.6×10.4px in the 36×52 box.

The pixel package has **3,904 bytes**, 34 sections, FNV-1a `0xF0576B31`, and twelve records. Its three commands have no text runs or glyphs. Geometry is `(0,0,52,36)`, `(0,36,36,52)`, and `(0,88,36,52)`. Reference RGBA FNV-1a is `0xA8C753DD`; both packages load with two sequential reads.

Brave **159.1.101.68** confirms all three rectangles and twelve corner values. The comparison has **141 differing pixels / 307,200 = 0.045898%**, within the required 0.1% ceiling. Differences are browser antialias coverage around the curved contours; the reference profile uses hard-edge contours. D3D11 explicitly returns `UNSUPPORTED_FEATURE` for these nonzero radii. The failed draw frees the native target, and the test verifies the subsequent release state instead of leaking it.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid manifests are rejected. Malformed properties, flags, writing modes, directions, percentages, and declaration references return `UNSUPPORTED_FORMAT`; compile-disabled APIs return `NOT_COMPILED`, and runtime-off lookup returns `UNSUPPORTED_FEATURE`.

## Pass criteria

- Sixteen sorted core records and twelve pixel records match all four properties, values, flags, writing modes, and directions.
- Physical corners, percentage axes, inheritance, initial/unset, and source-order cascade match the executable and Brave oracles.
- Brave remains within `differing_pixels * 1000 <= total_pixels`; nonzero-radius D3D rejection and target cleanup are explicit.
- Compile/runtime switches are independent, malformed records are rejected, and deterministic evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_logical_radius_smoke athena_css3_logical_radius_disabled_smoke athena_css3_logical_radius_pixel_smoke athena_css3_logical_radius_d3d11_smoke --parallel 8
py -3 tools/logical1_radius_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_radius_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_radius_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_radius_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_radius_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_logical_radius" --output-on-failure
```

This stage covers the four logical radius properties. Mixed length+percentage `calc()` in one radius component is outside this bounded physical Border3 profile. Nonzero-radius D3D rendering, logical float/clear, text-align, caption-side, complete Logical 1, full W3C coverage, and general browser-identical rendering are not claimed.
