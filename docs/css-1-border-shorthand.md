# CSS1 border shorthands

## Feature and binary model

Stable feature 65, `ATHENA_FEATURE_CSS_1_BORDER_SHORTHAND`, is controlled physically by default-on `ATHENA_CSS1_BORDER_SHORTHAND_ENABLED` and independently by the versioned feature-extension runtime config. It requires the border width, color, and style implementations for the composed profile.

The `css1-border-shorthand` manifest directive enables those compatible profiles and sets extended optional bits 64 and 65. Section 54 therefore contains optional word `0x0003` with zero required words. Existing section 52 width, section 53 color, and section 55 style records hold the computed result. No duplicate shorthand records, new header fields, or changed strides are introduced.

Compile-disabled feature 65 removes the manifest/parser profile and rejects it through the extended runtime config. The package remains structurally compatible and renderable because its already-computed records use the older sections. This behavior is covered by the disabled C99 smoke test.

## Cascade and parsing

The full `border` shorthand updates twelve per-side longhand priorities. `border-top`, `border-right`, `border-bottom`, and `border-left` update only the width, color, and style priorities of their respective side. Parsing finishes into temporary stack arrays before any priority is changed, so malformed values cannot partially reset a border.

- Missing width resets to medium; missing style resets to `none`; missing color resolves to final `currentColor`.
- Width, style, and color atoms may appear in any order, with at most one atom of each category.
- Explicit `inherit` copies parent widths, styles, colors, and current-color flags. The property does not otherwise inherit.
- Valid longhands and `!important` use the existing independent priority model. Side/full shorthand order follows normal cascade reset behavior.

The implementation also fixes two previously masked raw-byte lookup issues: longhand document detectors now use the full `border-top-*`/`border-right-*`/etc. lengths, and `currentColor` uses its actual twelve-byte length. Earlier goldens remain byte-identical because their values were already correct through shorthand or final-color fallback.

## Paint and compatibility

No new paint operation is required. Computed styles use `athena_css1_border_style_rect`, the same fragment iterator as section 55 and the runtime validator. Solid, double, 3D, dotted, and dashed sides therefore preserve the existing 32-byte command ABI and four-draw-call batching in this fixture.

Case `001206_css1_border_shorthand` contains 57 IDs, 29 targets, 59 records per computed section, 92 DOM nodes, 58 boxes, 607 commands, and three glyphs. All 228 style and 228 color components and all 85 nonzero used widths match Brave. Geometry reports 113 exact of 116 components, with three inline font deltas. All three glyph-Y checks pass.

Fragment-center samples match for 388 of 604 fragments. The other 216 samples are explicit dashed-phase and 1px dotted corner-distribution deltas on shorter sides, recorded per ID. All 31 empty-side samples match. The 37,376-byte package contains 30 sections and four batches/draw calls.

```sh
py -3 tools/css1_border_shorthand_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_border_shorthand_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_border_shorthand_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Repeated bake, physical preorder, input/browser identities, runtime switching, disabled compatibility, and generated evidence are deterministic. Full browser corner rasterization remains subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
