# 001249 — CSS Overflow Level 3

## What is tested

This case covers physical and flow overflow, one/two-value shorthand, `clip`, `overlay`, axis computation, clip-margin origins and signed lengths, axis-aware clips, `text-overflow: clip | ellipsis`, scroll-behavior/gutter records, classic gutter reservation and bounded programmatic scrolling.

Feature 103 adds 14-byte records in section 102. Each record stores node/declaration indices, two axis modes, clip origin, scroll/gutter flags, signed Q4 clip margin, text-overflow start/end and a zeroed reserved field. Compile and runtime switches are independent.

## Inputs

- [`overflow.html`](input/overflow.html), [`overflow.css`](input/overflow.css) and [`overflow.athbake`](input/overflow.athbake) — 21 records covering all supported modes, inheritance and invalid declarations.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css) and [`pixel.athbake`](input/pixel.athbake) — solid-color per-pixel fixture for clip origins, crossed axes, negative margins and classic gutters.
- [`d3d.html`](input/d3d.html), [`d3d.css`](input/d3d.css) and [`d3d.athbake`](input/d3d.athbake) — RECT/TEXT-only fixture for real D3D11 WARP/reference parity of axis clips and U+2026.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected configurations.
- [`wpt/overflow-clip-margin-visual-box-and-value.html`](input/wpt/overflow-clip-margin-visual-box-and-value.html) and its [`reference`](input/wpt/overflow-clip-margin-visual-box-and-value-ref.html) — unchanged upstream actual/reference inputs.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — WPT BSD-3-Clause license.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 1,616 recursive `css/css-overflow` blobs with reviewed status and Git identities.
- [`overflow-v1.athb`](golden/overflow-v1.athb), [`overflow-v1.rgba`](golden/overflow-v1.rgba), [`pixel-v1.athb`](golden/pixel-v1.athb) and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic packages and 640×480 rasters.
- [`upstream-clip-margin-v1.athb`](golden/upstream-clip-margin-v1.athb) and [`upstream-clip-margin-ref-v1.athb`](golden/upstream-clip-margin-ref-v1.athb) — actual/reference packages.
- [`d3d-v1.athb`](golden/d3d-v1.athb) — 4,736-byte D3D11/reference parity package with six commands and six draw calls.
- [`browser-overflow.json`](golden/browser-overflow.json), [`browser-overflow.png`](golden/browser-overflow.png), [`browser-overflow-pixel.json`](golden/browser-overflow-pixel.json) and [`browser-overflow-pixel.png`](golden/browser-overflow-pixel.png) — real Brave captures.
- [`overflow-v1.json`](golden/overflow-v1.json) and [`overflow-manifest.txt`](golden/overflow-manifest.txt) — reproducible evidence and validation contract.

Upstream HTML is preserved byte-for-byte. The generator only extracts inline style into external CSS and enables CSS Cascade 3 so `style=` declarations are parsed.

## Expected behavior

The main package contains 21 records, 25 commands and 25 batches. Its 11,008 bytes have FNV-1a `0x89A12EB8`; RGBA FNV-1a is `0x4A598359`. The transparent-text fixture verifies `ellipsis keep=7` for a 64px line with 8px advances.

`overflow: clip` permits expansion by clip-margin; scrollable values clamp it to the padding edge. Negative margins inset the selected origin. Crossed axes retain independent clipping. Own background uses the parent clip, while descendants use the element's overflow clip.

The `stable both-edges` case reserves two 15px classic gutters. Its child rectangle is `(10,190,70,30)`, matching Brave. The bounded scroll resolver clamps requested offsets per axis without animation.

The upstream actual/reference packages are `0x259BB3EA` and `0xB0627A63`; their RGBA outputs have zero differing bytes. Duplicate features and incompatible profiles are rejected without output.

## Environment and references

The normative source is [CSS Overflow Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-overflow-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-overflow`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-overflow), tree `df0779d4f242ea404832d3b85ade20b81831801b`. One static input executes with zero reference-raster differences; 1,100 remain pending and 515 are excluded with reasons. Inventory FNV-1a is `0x6890C619`.

Brave **159.1.101.68**, captured at 640×480 and DPR 1 through `Page.captureScreenshot(fromSurface=true)`, produces **0 differing pixels / 307,200**. Computed checks cover twelve target profiles and eighteen exact geometry records, including the gutter-adjusted child.

Dynamic scroll management, smooth animation, overflow-dependent auto gutters, rounded clip corners, full scrollable overflow areas, full BiDi shaping, complete Overflow 3, full WPT and browser-identical rendering are outside this case's claims.

## Pass criteria

- All 21 records validate ordering, owners, modes, flags, C99 lookup and two sequential reads.
- Clip resolvers, nested/axis clips, gutter geometry, ellipsis, malformed data, runtime-off and compile-off behavior pass.
- Upstream actual/reference RGBA matches exactly; D3D11 WARP and reference RGBA match byte-for-byte; repeated bakes are byte-identical; invalid manifests fail without output.
- Brave pixel comparison satisfies `differing_pixels * 1000 <= total_pixels`; this fixture is exactly zero. A result above 0.1% is a failure.
- `py -3 tools/overflow3_evidence.py --bake <athena_bake> --package-smoke <athena_css3_overflow_package_smoke> --pixel-smoke <athena_css3_overflow_pixel_smoke> --upstream-smoke <athena_css3_overflow_upstream_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_overflow_smoke athena_css3_overflow_disabled_smoke athena_css3_overflow_package_smoke athena_css3_overflow_upstream_smoke athena_css3_overflow_pixel_smoke --parallel 8
py -3 tools/overflow3_evidence.py --bake build/vs26/Debug/athena_bake.exe --package-smoke build/vs26/Debug/athena_css3_overflow_package_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_overflow_pixel_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_overflow_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_overflow" --output-on-failure
```
