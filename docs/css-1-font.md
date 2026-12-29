# CSS1 font properties and selector groups

## Versioned computed representation

Optional section `ATHENA_PACKAGE_SECTION_CSS_1_FONT` (**39**, version 2) stores **8-byte records** containing a node index, family string ID, computed weight, and style/variant flags. Section `ATHENA_PACKAGE_SECTION_CSS_1_FONT_SIZE` (**40**, version 1) stores the node index, `size_q4` in 1/16 CSS-pixel units, and two zeroed reserved fields. Section `ATHENA_PACKAGE_SECTION_CSS_1_LINE_HEIGHT` (**41**, version 1) stores the node index, used `height_q4`, inherited `number_q8`, and kind flags. The current fixture writes 72 records to each section.

Line-height kinds are `NORMAL`, `LENGTH`, and `NUMBER`. A numeric value preserves its factor for descendants; lengths and percentages inherit their resolved length. Normal uses the profile's 1.0 fallback. Internal cascade calculations retain precise floating-point font sizes and ratios, while serialized records use bounded Q4/Q8 values.

`athena_css1_font`, `athena_css1_font_size`, and `athena_css1_line_height` validate their section versions, strides, flags, ownership, and duplicates before returning direct records. Existing semantic-image and C99 structure layouts are unchanged. Feature 51 controls all three sections at compile time and runtime.

## CSS1 behavior

Family declarations and explicit `inherit` preserve inherited values. Numeric weights cover 100–900; `normal` maps to 400 and `bold` to 700. Style accepts `normal`, `italic`, and `oblique`; variant accepts `normal` and `small-caps`. Relative weights use an immutable parent baseline and clamp to 100–900. Invalid declarations are ignored without overriding valid declarations.

Font-size keywords use the fixed UA table **9, 10, 13, 16, 18, 24, 32 px**. `smaller` and `larger` select adjacent entries. Lengths support `px`, `pt`, `pc`, `mm`, `cm`, `in`, `em`, and `ex`; percentages and relative lengths use the parent's precise computed size. The bounded `ex` fallback is `0.5` of the parent size. Unitless zero is valid, while negative or malformed values are ignored.

The `font` shorthand parses optional style/variant/weight tokens in any order, mandatory size, optional `/line-height`, and the remaining family list. Family text is interned during CSS parsing. The shorthand resets all six longhands, then applies each with its own cascade priority. An important longhand can override one component without blocking the others. Post-shorthand declarations and relative `bolder`/`lighter` values use the correct baselines.

Line-height accepts `normal`, a non-negative number, CSS lengths, and percentages. Number inherits the factor; other forms inherit the computed length. `em`, `ex`, and percentages use the element's final precise font size, including when the font-size declaration appears later. Layout consumes the used Q4 line height for block and inline frames. Zero font sizes are accepted by layout validation only in packages containing section 40.

Seven differences from Chromium are recorded explicitly:

- `child-bolder`: CSS1 500, Chromium 700;
- `child-bolder-700`: CSS1 800, Chromium 900;
- `weight-cascade`: CSS1 500, Chromium 700;
- `variant-invalid`: CSS1 `normal`, Chromium `all-small-caps`;
- `size-smaller`: CSS1 208 Q4 (13 px), Chromium 213 Q4 (approximately 13.3333 px);
- `size-larger`: CSS1 288 Q4 (18 px), Chromium 307 Q4 (19.2 px);
- `size-ex`: CSS1 192 Q4 (12 px), Chromium 172 Q4 (approximately 10.7344 px).

The other 63 values match Brave exactly. The generic-family fixture explicitly sets 16 px to isolate family matching from Chromium's fixed-pitch default size preference. Case `001190_css1_font` records all deltas and does not by itself claim profile-wide acceptance or glyph rasterization. The inventory aggregate is documented in [CSS1 acceptance](css-1-acceptance.md).

Selector lists share one rule and declaration list. Each alternative begins with `GROUP_START` and ends with `PART_LAST`; matching is independent per alternative and specificity is the maximum of the list. Relative declarations apply only once even if alternatives overlap.

## Verification

```sh
py -3 tools/css1_font_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_font_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The runner checks 70 computed values, 70 real Brave computed styles, 63 exact matches and seven deltas, deterministic repeated packages, physical preorder, input/package/browser hashes, two sequential reads, and independent compile/runtime switches. C99 smoke additionally validates eight block heights, including fractional and zero-height lines.
