# CSS1 border-style

## Append-only feature extension

Stable feature 64 is the first feature outside the original 64-bit bitmap. `ATHENA_FEATURE_WORD_COUNT` remains four, and `athena_config_t`, `athena_binary_header_t`, and their serialized arrays retain their existing sizes and offsets.

`athena_feature_extension_t` adds versioned enabled/disabled words for IDs 64–127. `athena_get_compiled_feature_extensions`, `athena_feature_set_contains_extension`, `athena_feature_extension_create`, `athena_feature_extension_set_feature`, and `athena_feature_extension_validate` provide the C99 contract. Legacy `athena_config_set_feature` rejects ID 64, while legacy `athena_semantic_open_config` automatically uses a default-on extension config. `athena_semantic_open_config_ex` accepts explicit extended switches.

Optional section 54 version 1 stores one sixteen-byte record with four required and four optional 16-bit words. It is emitted only when an extended feature is used. Required words are checked against compiled features during the two-read package load. Extended semantic open validates used words against runtime switches. Old packages have no section 54 and produce a zero record.

## Border-style records and cascade

`ATHENA_CSS1_BORDER_STYLE_ENABLED` is enabled by default and requires the border-width implementation for the composed feature. Optional section 55 version 1 stores eight-byte `{node_index, styles[4], reserved[2]}` records. Each style is one byte in top/right/bottom/left order.

The `css1-border-style` manifest directive selects the new profile and also enables the compatible border-width path, allowing an initial medium border when no width is specified. `css1-border-width` and `css1-border-color` remain independent directives. Without these directives, sections 52–55 and the legacy border-style behavior are preserved.

All four longhands and the shorthand have independent per-side priorities. The lookup covers `none`, `hidden`, `dotted`, `dashed`, `solid`, `double`, `groove`, `ridge`, `inset`, and `outset`. Explicit `inherit` copies all four parent values; the property does not otherwise inherit. Invalid declarations have no partial effect. `none` and `hidden` suppress used width and paint.

Section 52 retains its original twelve-byte layout. With the new profile, its solid bits mean visible sides rather than literal `solid` styles, preserving existing width lookup and validation contracts.

## Shared fragment generation

`athena_css1_border_style_rect` enumerates deterministic rect fragments for one side. The baker uses it to create the display list, and runtime validation uses it to verify exactly the same geometry and colors. Existing 32-byte paint commands, clips, batching, reference rendering, and native backends need no style-specific pipeline ABI.

- `solid` produces one rect; `double` produces outer and inner lines in the correct direction on every side.
- `groove`, `ridge`, `inset`, and `outset` use integer 11/32 and 53/32 channel shading, measured against the pinned Chromium fixture.
- Horizontal dots distribute endpoint dots and intermediate gaps. Vertical dots use outer gaps and leave corner dots to horizontal sides.
- Dashes use 2w segments and 1w gaps, centered and clipped at side ends. The reference representation uses rect cores, not circular-dot anti-aliasing.

## Brave comparison and verification

Case `001205_css1_border_style` contains 51 IDs, 26 targets, 53 records, 83 DOM nodes, 52 boxes, 356 commands, and three glyphs at 640×900, DPR 1. All 204 computed components match Brave. Geometry reports 101 exact of 104 components, with the same three inline font deltas as the preceding border cases. All three glyph-Y checks pass.

Fragment-center samples match for 345 of 353 fragments; four inline font/corner samples and four 32-pixel vertical dash-phase samples are explicit deltas. All 20 empty-side samples match. The 27,264-byte package has 356 commands in four batches and four draw calls.

```sh
py -3 tools/css1_border_style_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_border_style_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_border_style_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

C99 default and compile-disabled smoke tests cover all records and fragments, malformed style values, duplicates, two sequential reads, compile/runtime opt-outs, and legacy config compatibility. Repeated bake, physical preorder, input/browser identities, and generated evidence are deterministic. Full browser corner rasterization remains subsequent work. The shorthand and profile-wide inventory are covered by their focused cases and [CSS1 acceptance](css-1-acceptance.md).
