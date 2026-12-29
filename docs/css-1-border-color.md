# CSS1 border-color

## Binary and cascade model

Optional feature 63 and section 53 version 1 add twenty-byte records `{node_index, reserved, colors[4]}`. The reserved field precedes the RGBA array to preserve natural four-byte alignment without packing pragmas. Colors are stored in top/right/bottom/left order and are fully computed during bake, so a matched binary performs no color-name parsing or string lookup.

`ATHENA_CSS1_BORDER_COLOR_ENABLED` is enabled by default. Runtime feature `ATHENA_FEATURE_CSS_1_BORDER_COLOR` independently accepts or rejects section 53. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. The `css1-border-color` directive selects the behavior and composes with the independent border-width feature.

All four longhands and the one-to-four-component shorthand use independent per-side cascade priorities. `currentColor` uses the final text color after the complete cascade, while `inherit` copies the parent's computed border colors. A default child uses its own text color. Invalid declarations preserve previous valid values, and transparent borders retain their geometry while producing transparent output.

The raw-byte component parser handles named CSS1 colors, three- and six-digit hex, integer/percentage `rgb()`, clamping, `currentColor`, and `transparent` directly from declaration storage. It does not require interned substrings or temporary string objects.

## Paint and inline layout

Border commands use each side's computed RGBA instead of assuming a single element color. The runtime validator independently checks side geometry and color against sections 52 and 53, falling back to `box.color` only when section 53 is absent. Zero-alpha commands remain valid and produce no visible border.

Inline borders and padding expand the outer box without moving the text baseline or growing the line box. Per-side colors therefore remain observable without changing glyph Y coordinates.

## Brave comparison and verification

Case `001204_css1_border_color` contains 39 IDs, 20 targets, 41 records, 83 commands, and three glyphs at 640×900, DPR 1. All 80 computed color components match Brave exactly. Local geometry reports 77 exact of 80 components; only the inline x, width, and height differ because of reference-font metrics. All three glyph-Y checks pass.

All 80 side color samples match, including the transparent case. Samples are placed 0.5px inside each border to avoid fractional-origin errors. The 15,232-byte package has 83 commands in four batches and four draw calls. C99 smoke validates all targets, per-side pixels, three visible glyphs, malformed records, two sequential reads, and runtime switching.

```sh
py -3 tools/css1_border_color_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_border_color_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_border_color_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner also checks deterministic repeated bake, physical preorder, legacy behavior, browser/input/package hashes, and exact generated evidence. Full browser font metrics remain subsequent work. Border styles, shorthand, and the profile-wide inventory are covered by their focused cases and [CSS1 acceptance](css-1-acceptance.md).
