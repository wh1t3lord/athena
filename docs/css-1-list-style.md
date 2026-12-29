# CSS1 list-style

## Binary and feature model

Stable feature 68, `ATHENA_FEATURE_CSS_1_LIST_STYLE`, is controlled by default-on `ATHENA_CSS1_LIST_STYLE_ENABLED` and an independent extended runtime switch. Optional section 54 advertises feature 68 with bit `0x0010`; the list-style case also enables display feature 66, producing optional word `0x0014`.

Optional section 58 version 1 contains eight-byte `{node_index, image_id, image_resource, type, position}` records. The nine type values and two position values occupy one byte each. `image_id` preserves the interned `url(...)` string or `ATHENA_INVALID_ID16`; `image_resource` stores the resolved embedded resource or an invalid ID for none/unavailable input.

The C99 `athena_css1_list_style` lookup validates element ownership, ranges, image strings/resources, and duplicates. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects section 58. Existing config/header layouts, feature-word arrays, and section IDs remain unchanged.

The `css1-list-style` manifest directive activates the profile only for CSS1 documents containing one of the four list-style properties. The display profile supplies UA list defaults when needed. Legacy display packages without the list-style directive retain section 54 word `0x0004` and do not emit section 58.

## Cascade and shorthand

All three properties inherit by default. Explicit `inherit` copies the parent's type, image ID/resource, or position. `ol` receives decimal as its UA type; other lists default to disc and outside positioning.

Longhand cascade IDs 60–62 and shorthand ID 63 extend the existing fixed priority array. The shorthand uses a bounded three-token stack parser with quote/parenthesis tracking. It resets omitted values, accepts arbitrary component order, resolves `none` against type/image presence, accepts two `none` tokens when both are omitted, and rejects duplicate or excess components without partial mutation. Later longhands and `!important` use the existing priority logic.

URL resolution uses the shared offline `css1_image_resource` helper for both backgrounds and list markers. Missing resources preserve `image_id`, clear `image_resource`, and select the computed type as fallback. Runtime loading performs no URL parsing or resource lookup beyond binary validation.

## Linear text and image markers

Disc/circle/square use U+2022/U+25E6/U+25AA. Decimal and alpha sequences use bounded reverse digit generation; alpha handles base-26 letters. Roman sequences use a 13-entry subtractive lookup and emit in forward order. All marker text remains ordinary linear text/glyph data with `ATHENA_LAYOUT_TEXT_LIST_MARKER` and no additional DOM nodes.

Outside text markers restore the original content cursor. Inside text markers begin at content origin and retain trailing whitespace. `none` emits no text marker unless a displayable image replaces it.

Available images become `ATHENA_PAINT_IMAGE` commands with the list-item owner, resolved atlas/resource, 1×1 dimensions, and baseline Y. Inside images advance the content cursor; outside images preserve it. The runtime paint validator accepts these non-box-sized images only when list-item ownership, resource, position, and coordinates match the binary record. Missing images never create image commands.

## Brave comparison and verification

Case `001209_css1_list_style` contains 58 IDs, 61 records, 96 DOM nodes, 59 boxes, 58 text runs, 87 glyphs, and 62 commands in nine draw calls. All 58 type, position, and image values and all 232 geometry components match Brave. All 33 normal glyph-Y checks match; glyph X reports 28 exact and five text-marker metric deltas. Four embedded BMP pixels match exactly.

The 19,904-byte package contains 31 sections. C99 default and compile-disabled smoke tests cover all records, 25 text marker runs, 54 marker glyphs, four image commands and pixels, malformed records, two sequential reads, and runtime switches. Repeated bake, legacy behavior, physical preorder, browser/input identities, and generated evidence are deterministic.

The committed raster comparison reports 5,510 different pixels, 3,320 nonwhite Athena pixels, and 2,656 nonwhite Brave pixels. These numbers document fallback marker contours and horizontal text-marker metrics; browser-identical rasterization is not claimed.

```sh
py -3 tools/css1_list_style_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_list_style_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_list_style_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

CSS2 counter styles/content, additional image formats, and arbitrary replaced-element marker metrics remain subsequent work. The CSS1 inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
