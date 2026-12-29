# CSS1 border-width

## Binary and cascade model

Optional feature 62 and section 52 version 1 add twelve-byte records `{node_index, values_q4[4], solid_flags, reserved}`. Values are non-negative Q4 widths in top/right/bottom/left order. Four low solid bits select visible sides. Records preserve specified widths, while layout and paint use whole CSS pixels.

`ATHENA_CSS1_BORDER_WIDTH_ENABLED` is enabled by default. Runtime feature `ATHENA_FEATURE_CSS_1_BORDER_WIDTH` independently accepts or rejects section 52. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. The `css1-border-width` directive selects the behavior and leaves legacy packages without the section.

All four width longhands and the shorthand use independent per-side cascade priorities. `thin`, `medium`, and `thick` are accepted in every component and map to 1px, 3px, and 5px. The initial width is medium, while initial style is none, so it has no layout or paint effect. Negative values, percentages, and `auto` suppress the entire declaration. Explicit `inherit` copies specified widths and solid flags; widths and style do not implicitly inherit. Only `solid`/`none` composition is implemented here; other border styles are subsequent work.

## Border boxes and paint

Used border widths are whole CSS pixels obtained by truncating the Q4 value. `1ex` therefore remains 8px in Athena but is 7px in Brave because the pre-quantized browser value is 7.84375px. `1pt` is stored as 1.3125px and has the same used value of 1px in both renderers.

Specified content width and height gain padding and borders. Auto width first subtracts horizontal borders and then adds them, so the outer width equals the containing width. Border and padding origins shift text without changing their containing percentage basis. Inline borders expand the outer inline box without moving text baseline or growing the line box.

The baker emits at most four rect commands per box: top and bottom include corners, while right and left cover only the middle height. Each command has `source_index == box_index` and uses the element's current color. Runtime paint validation checks the same geometry, so malformed rectangles cannot pass as background commands. Zero-width and `none` sides emit no commands.

## Brave comparison and verification

Case `001203_css1_border_width` contains 47 IDs, 24 targets, 49 records, 96 commands, and four glyphs at 640×900, DPR 1. Of 96 computed components, 92 match Brave exactly; the four `1ex` sides account for the remaining deltas. Local geometry reports 91 exact of 96 components: two `ex` and three inline font-metric deltas remain. All four glyph-Y and DOM-order checks pass.

Ninety-six side samples match in both renderers. Samples are placed 0.5px inside each border to avoid falling outside at fractional origins. The package is 16,448 bytes with 96 commands in four batches and four draw calls. C99 smoke validates all targets, border pixels, four visible glyphs, malformed records, two sequential reads, and runtime switching.

```sh
py -3 tools/css1_border_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_border_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_border_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner also checks deterministic repeated bake, physical preorder, legacy length-only behavior, browser/input/package hashes, and exact generated evidence. Full platform font metrics remain subsequent work. Border styling and the profile-wide inventory are covered by their focused cases and [CSS1 acceptance](css-1-acceptance.md).
