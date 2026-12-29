# CSS1 width, height, and white-space

## Binary and feature model

Independent extended features 69 and 70 are controlled by default-on `ATHENA_CSS1_BOX_SIZE_ENABLED` and `ATHENA_CSS1_WHITE_SPACE_ENABLED`, with separate runtime switches. Section 54 advertises them with optional bits `0x0020` and `0x0040` (`0x0060` together).

Section 59 version 1 contains sixteen-byte `{width_value, height_value, node_index, width_kind, height_kind, reserved[4]}` records. Values are floats for CSS-pixel lengths or numeric percentages; kinds are `auto`, `length`, and `percent`. Section 60 version 1 contains four-byte `{node_index, mode, reserved}` records with `normal`, `pre`, and `nowrap` modes.

The C99 lookups validate ownership, ranges, reserved bytes, finite nonnegative values, and duplicates. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the corresponding section. Existing config/header layouts and earlier section IDs remain unchanged.

## Dimensions and units

Width and height use cascade IDs 64 and 65. The parser supports `auto`, `inherit`, zero, px, pt, pc, mm, cm, in, em, ex, and width percentages. Physical/relative lengths are converted through the bounded font-unit logic and quantized to Q4 before becoming float values, avoiding platform-dependent cumulative conversion error.

Percentage widths retain their numeric percentage and resolve against the containing block. CSS1 percentage heights are rejected. `inherit` copies the parent's specified dimension; the properties do not otherwise inherit. Negative values and malformed declarations preserve the previous valid value. Legacy packages continue to use the original generic dimension parser when the feature is not requested.

## White-space and text-node propagation

White-space uses cascade ID 66 and inherits by default. `normal` sets collapsed text with wrapping, `nowrap` sets collapsed text without wrapping, and `pre` preserves whitespace/newlines without wrapping. A preformatted UA element also receives the pre behavior when this profile is active.

Element frames carry the computed mode. Text-node layout now copies that mode from the parent frame when the profile is enabled, fixing the intermediate state where records said `pre` but text runs still collapsed whitespace. Legacy text behavior is unchanged.

The fixture's pre cases contain `a`, two spaces, `b`, a newline, and `c`. They produce two runs, five visible glyphs, and two 20px lines. Normal and nowrap cases collapse the same source to `a b c` in one line.

## Brave comparison and verification

Case `001210_css1_box_whitespace` contains 23 IDs, 25 records per section, 48 DOM nodes, 24 boxes, 32 text runs, 44 glyphs, and 32 commands in one draw call. All 23 computed white-space modes and all 44 glyph-Y/codepoint checks match Brave. Geometry reports 89 exact of 92 components; only the two `ex` values and resulting root-height delta differ (16px versus 15.6875px).

The 10,432-byte package contains 29 sections. C99 default and two compile-disabled smoke tests cover records, whitespace codepoints/Y, malformed records, two sequential reads, and independent runtime switches. Repeated bake, legacy behavior, physical preorder, browser/input identities, and generated evidence are deterministic.

The raster comparison reports 2,283 different pixels, 1,428 nonwhite Athena pixels, and 1,246 nonwhite Brave pixels. It documents fallback glyph rasterization and horizontal font advances rather than claiming pixel-identical typography.

```sh
py -3 tools/css1_box_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_box_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_(box|white_space)_(smoke|disabled_smoke|corpus)$|^athena_css1_box_corpus$' --output-on-failure
```

Selectors/cascade and pseudo/anchor behavior are covered by cases `001211` and `001212`; the final inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
