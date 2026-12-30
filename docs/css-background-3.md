# CSS Backgrounds Level 3

The normative reference is [CSS Backgrounds and Borders Module Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-backgrounds-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 93 and `ATHENA_BACKGROUND3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 88 stores 32-byte layer records: node, declaration and layer indices, origin, clip, size and direction lookup values, bit flags, two straight RGBA8 color stops, and explicit dimensions. `athena_css3_background_layer_at` validates indexed access; `athena_css3_background_layers` returns the contiguous layer range for one node. Validation rejects unknown flags, invalid box/size/direction values, bad declaration links, layer ordering errors, and invalid dimensions.

The common two-read package loader opens final DOM, layout, paint, and background data without reparsing gradients or allocating a computed-style cache. Existing section IDs, strides, and feature bitmaps remain unchanged.

## Implemented rendering profile

The baker supports up to eight layers per node with:

- two-stop `linear-gradient()` images directed right, bottom, bottom-right, or top-right;
- opaque and alpha color stops parsed through the Color3 conversion lookup;
- a solid `background-color` underlay;
- padding, border, and content box origin/clip selection;
- `background-size:auto`, `cover`, `contain`, and explicit width/height values.

The solid underlay is emitted first. Image commands are emitted in reverse source order so the first CSS layer is painted on top. Geometry and clipping are baked into paint commands; the reference backend evaluates procedural gradients directly into RGBA8. D3D11 reports `ATHENA_STATUS_UNSUPPORTED_FEATURE` for this gradient operation.

Background images using external resources, radial/conic gradients, general background positioning/repeat/attachment, and complete shorthand behavior are outside this profile.

## Verified evidence

Case `001238_css3_background` contains 26 DOM nodes, eight rules, 31 declarations, eight layer records, five text runs, and five glyphs. Its 5,184-byte package has 25 sections and FNV-1a `0xA7B4D956`; reference RGBA has FNV-1a `0x4159829D`. Six gradient layers and two solid underlays produce 13 commands in 12 batches and 12 draw calls under the existing clip-boundary policy.

The upstream `background-clip-content-box-001.html` input executes with exact blue-edge and orange-content pixel checks. Its 5,952-byte package has 27 sections and FNV-1a `0x7010A1B4`; RGBA FNV-1a is `0xF31E9245`.

The complete `css/css-backgrounds` inventory classifies **1,161 files = 1 supported / 705 pending / 455 excluded**, tree `3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4`, FNV-1a `0xB97AA17F`. Unexecuted inputs remain pending.

Brave 159.1.101.68 confirms all six background image/origin/clip/size/color profiles at 640×480 and DPR 1. The alpha target covers `contain` and `to top right` (serialized by Chromium as `to right top`), so the executable fixture covers every direction and size mode in the documented profile. The full-raster comparison has 71,898 channel-byte differences; browser-identical rendering is not claimed. Complete CSS Backgrounds Level 3 and full WPT execution are not claimed.

## Validation

```bat
py -3 tools/background3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_background_smoke.exe --clip-smoke build/vs26/Debug/athena_css3_background_clip_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_background_(smoke|disabled_smoke|clip_smoke|corpus)$" --output-on-failure
```

The generator checks deterministic repeated baking, invalid manifests and malformed gradient rejection, physical preorder, exact records and layer ordering, origin/clip/size geometry, gradient and solid-clipping pixels, the upstream package, complete classified inventory, Brave metadata, RGBA identity, and independent compile/runtime switches.
