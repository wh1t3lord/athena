# CSS Color Level 3

The normative reference is [CSS Color Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-color-3/Overview.html), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 92 and `ATHENA_CSS_COLOR3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 87 stores 16-byte computed color records: node, declaration, property, format, bit flags, and RGBA8. Foreground is stored before background for each element. `athena_css3_color_record_at` validates indexed access, and `athena_css3_color` performs binary lookup by node and foreground/background kind.

The common two-read package loader opens final DOM, layout, paint, and color data without reparsing color functions or allocating a computed-style cache.

## Color conversion and currentColor

The implemented conversion profile supports:

- `rgb()` and `rgba()` with integer or percentage channels, clamping, and `+0.5` channel rounding;
- `hsl()` and `hsla()` with wrapped hue, required percentage saturation/lightness, and optional alpha;
- three- and six-digit hexadecimal values and the existing named-color lookup;
- `transparent`, `currentColor`, `inherit`, `initial`, and `unset`.

RGBA stores straight, non-premultiplied channels. Alpha values are rounded independently and marked with `ATHENA_CSS3_COLOR_ALPHA`. Source formats distinguish default, hex, RGB, HSL, named, currentColor, and transparent values.

`currentColor` uses the current element foreground. Inherited currentColor uses the inheriting element's foreground, which is checked by an upstream nested-element fixture. Background `unset` resets to transparent; foreground `unset` inherits. Property IDs are interned independently of Cascade3, so the Color3 profile does not require another feature.

## Verified evidence

Case `001237_css3_color` contains 32 computed records and 13 foreground/background target pairs. Its 7,424-byte package has 25 sections and FNV-1a `0x95BA9302`; reference RGBA has FNV-1a `0xB0C1F775`. Reference rendering produces 22 commands in 18 batches and 18 draw calls under the existing clip-boundary policy.

Four upstream WPT fixtures execute with exact integer RGB/RGBA, HSL, and inherited currentColor results. The complete `css/css-color` inventory classifies **568 files = 4 supported / 344 pending / 220 excluded**, FNV-1a `0x42B8062C`. One downloaded HSLA input remains pending because its layout uses `em` dimensions; the main fixture covers HSLA directly.

Brave 159.1.101.68 confirms all 26 computed foreground/background values at 640×480 and DPR 1. The full-raster comparison has 11,682 channel-byte differences; browser-identical rendering is not claimed. Complete CSS Color 3, Color 4 gamut and color spaces, and full WPT execution are also not claimed.

## Validation

```bat
py -3 tools/css3_color_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_color_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_color_(smoke|disabled_smoke|corpus)$" --output-on-failure
```

The generator checks deterministic repeated baking, invalid manifests and malformed color rejection, physical preorder, exact records and layout colors, currentColor inheritance, malformed records, four upstream fixtures, complete classified inventory, Brave metadata, RGBA identity, and independent compile/runtime switches.
