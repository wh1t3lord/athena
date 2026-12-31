# CSS Borders Level 3

The normative reference is [CSS Backgrounds and Borders Module Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-backgrounds-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 94 and `ATHENA_BORDER3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 89 stores 64-byte radius records: node/declaration links, percentage/elliptical flags, four horizontal and four vertical used radii, solid-side bits, used border widths, and side colors. Section 90 stores 28-byte shadow records: node/declaration/layer links, inset/alpha/currentColor flags, signed offsets, blur, spread, and RGBA8. Records are sorted for binary lookup and contiguous per-node layer views.

The two-read loader opens final DOM, layout, paint, radius, and shadow data without reparsing CSS or allocating a computed-style cache. Existing section IDs and strides remain unchanged. New paint commands use the existing 32-bit `reserved` field as an auxiliary radius index; all older commands keep it zero.

## Implemented rendering profile

The baker supports:

- `border-radius` shorthand expansion and all four longhands;
- one or two radii per corner, slash-separated elliptical forms, lengths and percentages;
- percentage resolution against the actual border-box dimensions and uniform scaling of oversized radii;
- solid border colors and used widths, including zero width for `border-style:none`;
- up to eight outer or inner shadows per node with signed offsets, blur, spread, omitted/current colors, `none`, `inherit`, `initial`, and `unset`.

Outer shadows are emitted below the background with the original border shape knocked out. Inner shadows are emitted above the background and below the border within the padding shape. Background origin/clip geometry subtracts border and padding insets, while background-only clips do not clip outer shadows or the border. Rounded gradients share the same signed-distance corner mask.

The reference backend evaluates elliptical corner distance and shadow coverage on the stack. Blur uses a linear signed-edge coverage profile over twice the blur radius. D3D11 reports `ATHENA_STATUS_UNSUPPORTED_FEATURE` for procedural rounded rectangles, rounded borders, and shadows. Border-image, arbitrary CSS shadow color functions, and browser-identical antialiasing/filtering are outside this profile.

## Verified evidence

Case `001239_css3_borders` has six radius and six shadow records. Its 5,952-byte package has 27 sections and FNV-1a `0xA7528B02`; RGBA FNV-1a is `0xB876ABFF`. Twelve commands form ten batches and ten draw calls.

Two byte-exact WPT inputs execute: `box-shadow-border-radius-001.html` verifies a 300px circular spread silhouette, and `background-clip-padding-box-with-border-radius.html` verifies two green rounded squares with no red. The combined inventory classifies **1,161 files = 3 supported / 703 pending / 455 excluded**, FNV-1a `0x2506EDD8`.

Brave 159.1.101.68 confirms all eight radius/shadow styles and all eight geometry records at 640×480 and DPR 1. The full-raster difference is 5,409 channel bytes; browser-identical rendering is not claimed.

Case `001240_css3_visual_acceptance` combines Color3, Background3, and Border3 in a 3,200-byte, 28-section package. It contains ten color records, two background layers, one radius record, one shadow record, and five commands in five draw calls. Its feature bitmap is 28,672, package FNV-1a is `0x0A6CAC92`, and RGBA FNV-1a is `0x016FB9C5`.

## Validation

```bat
py -3 tools/border3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_borders_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_borders_upstream_smoke.exe --acceptance-smoke build/vs26/Debug/athena_css3_visual_acceptance_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_(borders|borders_upstream|visual_acceptance)" --output-on-failure
```

The generator checks deterministic repeated baking, invalid shadow manifests, malformed records, physical preorder, exact records and feature bitmaps, main/upstream/acceptance raster samples, complete classified inventory, Brave computed styles and geometry, and independent compile/runtime switches.
