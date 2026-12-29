# CSS1 float and clear

## Binary and feature model

Stable feature 67, `ATHENA_FEATURE_CSS_1_FLOAT`, is controlled by default-on `ATHENA_CSS1_FLOAT_ENABLED` and an independent extended runtime switch. Optional section 54 advertises it with optional word `0x0008`. The existing four-word feature arrays, config, and 64-byte binary header remain unchanged.

Optional section 57 version 1 contains four-byte `{node_index, flags, reserved}` records. Bits 0–1 encode left/right float, bits 2–3 encode left/right/both clear, and `none` is zero. The C99 `athena_css1_float` lookup validates element ownership, reserved bytes, exclusive float directions, range, ordering, and duplicates. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects section 57.

The `css1-float` manifest directive enables the profile only for CSS1 documents containing `float` or `clear`. Packages without the directive do not emit section 54 or 57 and retain legacy layout behavior.

## Linear sibling placement

Each layout frame stores constant containing-block boundaries, current float-constrained line boundaries, and left/right float bottoms. All fields are scalar values in the fixed frame stack; no recursive tree traversal, pointer-linked float list, or additional style cache is introduced.

A left float advances the current left boundary, while a right float reduces the current right boundary. Successive floats use those boundaries. Floating elements are laid out as block-level boxes and do not advance the parent's normal-flow cursor. Auto-width floats use an iterative UTF-8 codepoint count and the active basic font advance; explicit widths and surrounding box metrics are preserved.

Normal block boxes use the constant containing-block width and origin. Their content frames clamp the available line boundaries to the block content box. This separation prevents the float offset from being applied twice to the block box itself. Inline word wrapping uses the existing iterative line builder and the shortened line width.

When a normal-flow block closes, outstanding float boundaries and bottoms propagate to the parent linear frame. An independent following `clear` can therefore move below a float whose normal-flow sibling was shorter. Cleared blocks restore the corresponding boundaries before their own line generation.

## Scope

Case `001208_css1_float_clear` isolates independent scenarios with `clear:both`. It covers left/right/none, all CSS1 clear values, explicit clear inheritance, default float non-inheritance, invalid suppression, explicit and auto widths, normal block geometry, and two-line wrapping.

This is a bounded sibling-float profile. It does not claim arbitrary nested block formatting contexts, complete CSS2 clearance/margin behavior, browser font metrics, full shrink-to-fit line breaking, or all interactions with positioning and tables. Those behaviors remain in the CSS2 and cache/layout follow-up tasks.

## Brave comparison and verification

The case contains 38 IDs, 40 records, 80 DOM nodes, 39 boxes, 41 text runs, 80 glyphs, and 41 commands in one draw call. All 38 computed `float` values, all 38 computed `clear` values, and all 80 glyph codepoint/Y checks match Brave. Geometry reports 148 exact of 152 components; the four remaining components are three auto-width values and one right-float X coordinate caused by the 8 versus 8.796875 pixel advance.

The 14,272-byte package contains 28 sections. C99 default and compile-disabled smoke tests cover all records, layout flags, selected geometry, two wrapped lines, malformed records, two sequential reads, and runtime switches. Repeated bake, legacy-profile behavior, physical preorder, browser/input identities, and generated evidence are deterministic.

The committed raster comparison reports 5,459 different pixels, 3,696 nonwhite Athena pixels, and 3,158 nonwhite Brave pixels. These numbers document the fallback glyph rasterization; they are not presented as pixel-identical browser typography.

```sh
py -3 tools/css1_float_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_float_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_float_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
