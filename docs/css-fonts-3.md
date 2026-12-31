# CSS Fonts Level 3

The normative reference is [CSS Fonts Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-fonts-3/Overview.html), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 95 and `ATHENA_FONT3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 91 stores 16-byte computed font records: node/declaration links, kerning mode, synthesis bits, requested weight/style, a contiguous feature range, and zeroed flags. Section 92 stores 12-byte feature records: packed big-endian tag, node, value, declaration, and zeroed reserved field. Records are sorted by node and tag, with duplicate source tags replaced by the last value. C99 lookup uses binary search without reparsing CSS or allocating a shaping cache.

The two-read loader opens final DOM, layout, paint, font, and feature data. Existing section IDs and strides remain unchanged.

## Implemented shaping profile

The supported property profile includes:

- `font-kerning: auto`, `normal`, and `none`;
- `font-synthesis: none`, `weight`, `style`, and `weight style` in either order;
- `font-feature-settings: normal` and comma-separated four-ASCII tags with omitted, `on`, `off`, or non-negative integer values;
- `inherit`, `initial`, and `unset`, including inherited feature maps and low-level `kern` precedence.

The reference font contains bounded `AV`, `To`, and `Wa` kerning pairs and one normal face. Enabled pairs receive a −1px advance. Requested bold uses a 1px synthetic pass when weight synthesis is enabled; requested italic/oblique uses a bounded shear when style synthesis is enabled. Missing OpenType features are ignored, as required for a font without those features.

D3D11 reports `ATHENA_STATUS_UNSUPPORTED_FEATURE` for packages containing the new font profile. Arbitrary font files, ligatures, complex scripts, and general OpenType shaping are outside this profile.

## Verified evidence

Case `001241_css3_fonts` contains nine font records and ten feature records. Its 8,640-byte package has 26 sections and FNV-1a `0xF66DB2B3`; RGBA FNV-1a is `0xCEB9E8C5`. Twenty-seven pair runs validate 7px enabled and 8px disabled advances. Forty-five commands share one draw call.

The upstream `font-kerning-01.html` input executes through Conditional Rules and verifies an exact green square: 22 commands in two batches. Its 5,248-byte package has FNV-1a `0x2E06F6D9`; RGBA FNV-1a is `0x82729985`.

The complete `css/css-fonts` inventory classifies **2,539 files = 1 supported / 637 pending / 1,901 excluded**, FNV-1a `0x76C84B3C`.

Brave 159.1.101.68 confirms all nine computed profiles and all nine geometry records at 640×480 and DPR 1. Modern Chromium additionally includes `small-caps` in initial `font-synthesis`; this is recorded as one revision delta from the CSS3 `weight style` profile. The full-raster difference is 13,185 channel bytes; browser-identical rendering is not claimed.

## Validation

```bat
py -3 tools/font3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_fonts_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_fonts_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_fonts" --output-on-failure
```

The generator checks deterministic repeated baking, invalid feature syntax, malformed records, physical preorder, exact records and packed feature maps, 27 pair advances, synthetic bold/oblique pixels, the upstream green square, complete classified inventory, Brave computed styles and geometry, and independent compile/runtime switches.
