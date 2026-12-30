# 001238 — CSS Backgrounds Level 3

## What is tested

This case covers multiple background layers, two-stop `linear-gradient()` images with opaque and alpha colors, `background-origin`, `background-clip`, and `background-size` using `auto`, `cover`, `contain`, and explicit dimensions. It checks computed layer geometry, source-order painting, solid-color underlays, clipping, deterministic binary records, and reference RGBA rasterization.

Feature 93 adds 32-byte records in section 88. Each record stores node/declaration/layer indices, origin, clip, size and direction lookup values, bit flags, two RGBA8 stops, and explicit dimensions. C99 lookup reads the baked representation directly without parsing CSS or rebuilding computed style.

## Inputs

- [`background.html`](input/background.html) and [`background.css`](input/background.css) — five gradient targets, six gradient layers, two solid underlays, and origin/clip/size combinations.
- [`background.athbake`](input/background.athbake) and [`invalid.athbake`](input/invalid.athbake) — valid and structurally invalid manifests.
- [`invalid-gradient.css`](input/invalid-gradient.css) and [`invalid-gradient.athbake`](input/invalid-gradient.athbake) — malformed gradient input.
- [`wpt/background-clip-content-box-001.html`](input/wpt/background-clip-content-box-001.html) — the byte-exact executed upstream content-box clipping input.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 1,161 `css/css-backgrounds/` blobs classified as supported, pending, or excluded with Git identities and reasons.
- [`background-v1.athb`](golden/background-v1.athb) — 5,184-byte, 25-section package with FNV-1a `0xA7B4D956`.
- [`background-v1.rgba`](golden/background-v1.rgba) — reference RGBA with FNV-1a `0x4159829D`.
- [`background-clip-v1.athb`](golden/background-clip-v1.athb) and [`background-clip-v1.rgba`](golden/background-clip-v1.rgba) — the 5,952-byte, 27-section upstream clipping package and reference raster.
- [`browser-background.json`](golden/browser-background.json) and [`browser-background.png`](golden/browser-background.png) — real Brave capture at 640×480 and DPR 1.
- [`background-v1.json`](golden/background-v1.json) and [`background-manifest.txt`](golden/background-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The main package contains 26 DOM nodes, eight rules, 31 declarations, eight background records, five text runs, and five glyphs. Six gradient layers and two solid underlays produce 13 commands in 12 batches and 12 draw calls under the existing clip-boundary policy.

The solid underlay is painted before the image layers. Image layers are emitted in reverse order so the first CSS layer remains visually on top. Origin and clip rectangles follow padding, border, and content box selection; explicit dimensions are serialized as floats. Gradient interpolation uses the baked direction and RGBA8 stops in the reference renderer. The alpha target exercises both `background-size: contain` and `to top right`, completing executable coverage of all four direction values and all four size modes in this profile.

The upstream package contains two solid layer records and validates the blue border-box edge around an orange content-box background. Its 25 paint commands collapse into three batches and three draw calls. Malformed records, layer ordering errors, invalid flags and box/size/direction values, invalid explicit dimensions, and malformed source gradients are rejected before rendering.

## Environment and references

The normative source is [CSS Backgrounds and Borders Module Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-backgrounds-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-backgrounds`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-backgrounds), revision `4ad746aa56904f76f7ae069c404c66de1e30564d`, tree `3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4`. One input executes; 705 remain pending and 455 support/reference/metadata files are excluded with explicit reasons. Inventory FNV-1a is `0xB97AA17F`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All six background image/origin/clip/size/color profiles match. The full-raster difference is 71,898 channel bytes, so browser-identical pixels are not claimed.

## Pass criteria

- All eight section 88 records validate their node/declaration/layer ranges, flags, ordering, geometry, dimensions, and RGBA stops.
- Gradient samples, solid underlays, content-box clipping, and the upstream blue-edge pixels match their exact expectations.
- Repeated bakes are byte-identical; both invalid manifests fail without output; physical preorder is valid.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/background3_evidence.py --bake <athena_bake> --smoke <athena_css3_background_smoke> --clip-smoke <athena_css3_background_clip_smoke> --check` reports zero changed files.
- D3D11 rejects procedural gradients with `UNSUPPORTED_FEATURE`; the reference backend executes the documented raster profile.

Complete CSS Backgrounds Level 3, radial/conic gradients, general image decoding, background positioning/repeat/attachment, full WPT execution, and browser-identical rendering are not claimed.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_background_smoke athena_css3_background_disabled_smoke athena_css3_background_clip_smoke --parallel 8
py -3 tools/background3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_background_smoke.exe --clip-smoke build/vs26/Debug/athena_css3_background_clip_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_background_(smoke|disabled_smoke|clip_smoke|corpus)$" --output-on-failure
```
