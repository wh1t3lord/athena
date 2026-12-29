# CSS2 sizing constraints

## Feature and binary model

Stable feature 77, `ATHENA_FEATURE_CSS_2_SIZING`, is controlled by default-on `ATHENA_CSS2_SIZING_ENABLED` and an independent extended runtime switch. The `css2-sizing` manifest directive requires `css-profile css2`; section 54 advertises optional word `0x2000`.

Section 69 version 1 stores 18-byte `{node_index, values_q4[4], kinds[4], flags, reserved}` records. Entries are min-width, max-width, min-height, and max-height. Kinds are auto, length, percentage, and none. Lengths and percentages use signed Q4, but negative inputs are rejected. `none` is valid only for maxima; auto is not a valid constraint keyword. C99 `athena_css2_sizing` validates kinds, values, reserved fields, and duplicates. Compile-disabled lookup returns `NOT_COMPILED`; compile-disabled semantic/layout opening rejects the section.

## Clamp and auto-dimension behavior

Constraints apply after the specified or automatic dimension is known. The clamp first enforces the minimum, then the maximum, and finally the minimum again so min wins a min/max conflict. Percent width uses containing-block width. Percent height requires a definite containing-block height; an auto-height parent leaves that constraint undefined.

Auto width is clamped when the box is created. Auto height is clamped after content measurement, including nested line boxes. Inline auto width is rechecked at close. Absolute right/bottom offsets are recomputed after final width/height so their coordinates use the clamped box.

`none` resets the maximum. Negative values and the invalid `auto` constraint are ignored without replacing earlier valid declarations. Min/max properties are non-inherited by default and use parent snapshots only for explicit `inherit`.

## Float and positioned geometry

The existing bounded float/clear parser is enabled for CSS2 positioning. Float flow restores the parent's line origin and first-glyph cursor so a following block does not receive a spurious line advance. Legacy CSS1 profile behavior and packages remain separate.

Case `001218_css2_sizing` covers a min/max conflict, percent width/height, auto dimensions, inheritance, invalid suppression, float, absolute right/bottom positioning, and an auto-height parent. The inherited child computes 150×60; the positioned child clamps to 100×40 at `(290,760)`; the float and auto parent share `y=810`.

## Evidence

The case has 20 targets, 27 sizing records, 73 DOM nodes, 23 rules, 26 boxes, 22 text runs, 22 glyphs, 40 commands, and 36 batches/draw calls. The package is 12,736 bytes with 27 sections and FNV-1a `0xC0D1C391`; reference RGBA is `0xC008ACE5`.

Brave 159.1.101.68 matches all 80 computed min/max values, 96 rectangle components, and 22 normalized glyph-Y/codepoint checks. Every run records a 2px Range-to-line-box offset. Raster comparison reports 2,329 different pixels without a browser-identical glyph or scrollbar claim.

```sh
py -3 tools/css2_sizing_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_sizing_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_sizing_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Four CSS2.0 property registry rows link to this scoped evidence. Full CSS2 acceptance, browser-identical typography, and scrollbar rendering remain independent.
