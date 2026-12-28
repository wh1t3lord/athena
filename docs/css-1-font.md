# CSS1 font properties and selector groups

## Versioned computed representation

Optional section `ATHENA_PACKAGE_SECTION_CSS_1_FONT` (**39**, version 2) stores one **8-byte record per element**: 16-bit node index, 16-bit family string ID, 16-bit computed weight, and style/variant flags in the previous reserved field. Optional section `ATHENA_PACKAGE_SECTION_CSS_1_FONT_SIZE` (**40**, version 1) adds parallel **8-byte records** containing the node index, computed size in 1/16 CSS-pixel units (`size_q4`), and two zeroed 16-bit reserved fields. The current fixture writes 53 records to each section.

Records are produced by the existing iterative layout cascade before display filtering, so hidden elements retain computed values. `athena_css1_font` accepts both section 39 versions and validates ownership, flags, ranges, family IDs, and duplicates. `athena_css1_font_size` validates section 40 version 1 and its reserved fields. Family and style APIs expose borrowed strings and independent flags. Existing semantic-image and C99 structure layouts are unchanged.

## CSS1 behavior

Family declarations and explicit `inherit` preserve inherited values. Numeric weights cover 100–900; `normal` maps to 400 and `bold` to 700. Style accepts `normal`, `italic`, and `oblique`; variant accepts `normal` and `small-caps`. Invalid declarations are ignored without overriding valid declarations.

The relative CSS1 weight model changes the inherited numeric weight by 100 and clamps it to 100–900. Font-size keywords use the fixed UA table **9, 10, 13, 16, 18, 24, 32 px**. `smaller` and `larger` select adjacent entries. Lengths support `px`, `pt`, `pc`, `mm`, `cm`, `in`, `em`, and `ex`; percentages and relative lengths use the parent's computed size. The bounded `ex` fallback is `0.5` of the parent size. Unitless zero is valid, while negative or malformed values are ignored. Computed values retain 1/16-pixel precision; the legacy integer layout size is rounded from that value.

Each element retains an immutable parent-size baseline throughout declaration processing. A later `em`, percentage, relative keyword, or `inherit` declaration therefore cannot accidentally use an earlier font-size declaration on the same element. Regression cases cover `20px; 1.5em` and `20px; inherit`.

Six differences from Chromium are recorded explicitly:

- `child-bolder`: CSS1 500, Chromium 700;
- `child-bolder-700`: CSS1 800, Chromium 900;
- `variant-invalid`: CSS1 `normal`, Chromium `all-small-caps`;
- `size-smaller`: CSS1 208 Q4 (13 px), Chromium 213 Q4 (approximately 13.3333 px);
- `size-larger`: CSS1 288 Q4 (18 px), Chromium 307 Q4 (19.2 px);
- `size-ex`: CSS1 192 Q4 (12 px), Chromium 172 Q4 (approximately 10.7344 px).

The other 45 values match Brave exactly. The generic-family fixture explicitly sets 16 px to isolate family matching from Chromium's fixed-pitch default size preference. Case `001190_css1_font` records all deltas and does not claim complete CSS1 or glyph rasterization.

Selector lists share one rule and its declaration list. Each alternative begins with `GROUP_START` and ends with `PART_LAST`; matching is independent per alternative and specificity is the maximum of the list. Global part and lookup indices are remapped consistently, and relative declarations apply only once even if alternatives overlap.

## Verification

```sh
py -3 tools/css1_font_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_font_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The runner checks 51 computed values, 51 real Brave computed styles, 45 exact matches and six deltas, deterministic repeated packages, physical preorder, input/package/browser hashes, two sequential reads, and independent compile/runtime switches.
