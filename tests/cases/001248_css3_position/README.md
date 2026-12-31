# 001248 — CSS Positioned Layout Level 3

## What is tested

This case covers static, relative, absolute, fixed and sticky positioning; physical `top/right/bottom/left`; `inset`, `inset-block` and `inset-inline`; mixed length/percentage values; containing nodes; initial sticky clamps and signed 16-bit `z-index`. It validates cascade priorities, inheritance, invalid declarations, binary lookup, geometry and real rendering.

Feature 102 adds 28-byte records in section 101. Each record stores node/declaration/containing indices, mode, auto/z-index flags, signed z-index, four Q4 lengths, four Q4 percentages and a zeroed reserved field. Compile and runtime switches are independent.

## Inputs

- [`position.html`](input/position.html), [`position.css`](input/position.css) and [`position.athbake`](input/position.athbake) — seventeen element records covering all supported position modes, shorthands, inheritance and invalid values.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css) and [`pixel.athbake`](input/pixel.athbake) — transparent-text/solid-background Brave comparison fixture.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected configurations.
- [`wpt/position-relative-inline-multiple-lines-001.html`](input/wpt/position-relative-inline-multiple-lines-001.html) and its [`reference`](input/wpt/position-relative-inline-multiple-lines-001-ref.html) — unchanged upstream input/reference.
- [`wpt/ahem.css`](input/wpt/ahem.css), [`wpt/Ahem.ttf`](input/wpt/Ahem.ttf) and [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — pinned embedded resources and WPT license.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 548 recursive `css/css-position` blobs with reviewed status and Git identities.
- [`position-v1.athb`](golden/position-v1.athb), [`position-v1.rgba`](golden/position-v1.rgba), [`pixel-v1.athb`](golden/pixel-v1.athb) and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic packages and 640×480 rasters.
- [`upstream-relative-v1.athb`](golden/upstream-relative-v1.athb) and [`upstream-relative-ref-v1.athb`](golden/upstream-relative-ref-v1.athb) — actual/reference packages.
- [`browser-position.json`](golden/browser-position.json), [`browser-position.png`](golden/browser-position.png), [`browser-position-pixel.json`](golden/browser-position-pixel.json) and [`browser-position-pixel.png`](golden/browser-position-pixel.png) — real Brave captures.
- [`position-v1.json`](golden/position-v1.json) and [`position-manifest.txt`](golden/position-manifest.txt) — reproducible evidence and validation contract.

Upstream HTML is preserved byte-for-byte. The generator only extracts its inline style into an external CSS file and copies the pinned resources.

## Expected behavior

The main package contains 17 records, 26 commands and 26 batches. Its 8,704 bytes have FNV-1a `0xEC4C8825`; RGBA FNV-1a is `0x9A04F29D`. Relative percentages use containing width/height as applicable. Fixed positioning uses the viewport; absolute positioning retains its containing node. Sticky starts from its normal-flow position and applies bounded viewport clamps.

The upstream actual/reference packages are `0x89C4F7DA` and `0x5EBD1C1D`; their RGBA outputs have zero differing bytes. Duplicate features and incompatible profiles are rejected without output.

Chromium's computed-style API returns used pixel values for some `auto` and percentage insets; the validator compares those values accordingly. Out-of-int16 `z-index:40000` leaves the previous value 2 in Athena; this bounded suppression is recorded separately and is not counted as an exact computed match.

## Environment and references

The normative source is [CSS Positioned Layout Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-position-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-position`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-position), tree `ff2aa42ba44743473ecbb991fc353ccb0f34aadd`. One static input executes with zero reference-raster differences; 305 remain pending and 242 are excluded with reasons. Inventory FNV-1a is `0x3FB36351`.

Brave **159.1.101.68**, captured at 640×480 and DPR 1 through `Page.captureScreenshot(fromSurface=true)`, produces **0 differing pixels / 307,200**. Computed checks include ten position modes, six exact z-index values, eleven inset records and fourteen exact geometry records.

A dynamic scroll manager, full sticky containment, full inline fragmentation, complete Position 3, full WPT and browser-identical rendering are outside this case's claims.

## Pass criteria

- All 17 records validate ordering, owners, containing nodes, flags, C99 lookup and two sequential reads.
- Inset/sticky resolution, stacking, malformed records, runtime-off and compile-off behavior pass.
- Upstream actual/reference RGBA matches exactly; repeated bakes are byte-identical; invalid manifests fail without output.
- Brave pixel comparison satisfies `differing_pixels * 1000 <= total_pixels`; this fixture is exactly zero. A result above 0.1% is a failure.
- `py -3 tools/position3_evidence.py --bake <athena_bake> --smoke <athena_css3_position_smoke> --pixel-smoke <athena_css3_position_pixel_smoke> --upstream-smoke <athena_css3_position_upstream_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_position_smoke athena_css3_position_disabled_smoke athena_css3_position_upstream_smoke athena_css3_position_pixel_smoke --parallel 8
py -3 tools/position3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_position_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_position_pixel_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_position_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_position" --output-on-failure
```
