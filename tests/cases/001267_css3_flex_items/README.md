# 001267 — CSS Flexible Box Level 1 items

## What is tested

This case covers `order`, all six `align-self` values, `flex-grow`, `flex-shrink`, `flex-basis`, the `flex` and `flex-flow` shorthands, CSS-wide keywords, invalid declarations, min/max clamps, and order-modified paint. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/), especially [flex items](https://www.w3.org/TR/css-flexbox-1/#flex-items), [flex factors](https://www.w3.org/TR/css-flexbox-1/#flex-property), and [resolving flexible lengths](https://www.w3.org/TR/css-flexbox-1/#resolve-flexible-lengths).

Feature 110 remains independently switchable at compile time and runtime. Section 118 adds sorted 18-byte `athena_css3_flex_item_t` records: preorder node, declaration index, signed order, Q8 grow/shrink, Q4 basis length/percentage, align-self, basis kind, and flags. Indexed and node lookup validate all fields without allocation. Compile-off APIs return `NOT_COMPILED`; runtime-off lookup returns `UNSUPPORTED_FEATURE`.

## Inputs

- [`core.html`](input/core.html), [`core.css`](input/core.css), and [`core.athbake`](input/core.athbake) — 37 item records and nine flex-flow containers.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), and [`pixel.athbake`](input/pixel.athbake) — 40 item boxes covering grow/shrink, basis, min/max freezing, order, align-self, and an overlapping order-paint fixture.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate directives.
- [`core-v1.athb`](golden/core-v1.athb), [`pixel-v1.athb`](golden/pixel-v1.athb), and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic packages and reference output.
- [`browser-core.json`](golden/browser-core.json), [`browser-pixel.json`](golden/browser-pixel.json), and their PNG files — real Brave 159.1.101.68 captures at 640×480, DPR 1, using surface capture.
- [`core-v1.json`](golden/core-v1.json) and [`core-manifest.txt`](golden/core-manifest.txt) — executable inventory, identities, scope, and comparison results.

## Expected behavior

The core package has **17,728 bytes**, 33 sections, 37 item records, and FNV-1a `0x3452A549`. The pixel package has **25,728 bytes**, 33 sections, 40 item records, 39 visible commands/batches/draw calls, and FNV-1a `0x76C16717`. One shrink-weighted item has zero width and therefore no paint command. Reference RGBA FNV-1a is `0xA39F41A5`. Both packages load with two sequential reads.

The stable order vector is reused per container. Line formation uses clamped hypothetical sizes. Flexible resolution starts from flex base sizes, chooses grow or shrink once from the initial hypothetical sum, calculates remaining free space from base sizes for unfrozen items, and freezes min or max violations according to the sign of the total violation. The freeze fixture resolves to **60/120/120**, and the max fixture to **80/220**. Numeric flex shorthands use a canonical `0%` basis; an explicitly supplied unitless zero basis remains `0px`.

`align-self:auto` uses the container's `align-items`; other values override it. Paint commands use the existing stable z-order sort with item order, while positioned z-index declarations retain priority. The overlapping fixture verifies the resulting top color, not only rectangle coordinates.

Brave confirms all **37 item computed profiles**, **5 flex-flow profiles**, and the three freeze rectangles. The complete pixel comparison is **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA and statistics are byte-identical.

Clip validation accepts both the stored `right - x` extent and an exact matching right/bottom edge, avoiding false rejection of either floating-point representation at fractional positions. Arbitrary malformed extents remain rejected.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid manifests and malformed records are rejected.

## Pass criteria

- All 37 item records match order, factors, basis, align-self, flags, and declaration provenance.
- All nine flex-flow containers match computed direction and wrapping.
- All 40 item geometries match the executable expectations, including fractional shrink sizes and total-violation freezing.
- Brave pixels are exact, D3D11 matches reference, and deterministic evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_items_smoke athena_css3_flex_items_disabled_smoke athena_css3_flex_items_pixel_smoke athena_css3_flex_items_d3d11_smoke --parallel 8
py -3 tools/flexbox1_items_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_items_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_flex_items_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_flex_items_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_items_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_items" --output-on-failure
```

Intrinsic automatic container sizing, general margin/border/padding interactions, general writing-mode/RTL flex layout, complete Flexbox Level 1, full WPT, and browser-identical rendering remain outside this stage. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
