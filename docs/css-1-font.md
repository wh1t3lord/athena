# CSS1 font properties and selector groups

## Versioned computed representation

Optional section `ATHENA_PACKAGE_SECTION_CSS_1_FONT` (**39**, version 2) stores one **8-byte record per element**: 16-bit node index, 16-bit family string ID, 16-bit computed weight, and style/variant flags in the previous reserved field. Records are produced by the existing iterative layout cascade before display filtering, so hidden elements also retain computed font values.

`athena_css1_font` validates both section versions, record ownership, defined flags, numeric ranges, family IDs, and duplicates before returning a record. `athena_css1_font_family` returns a borrowed family string. `athena_css1_font_style` returns independent style and variant flags. No new field is added to the existing semantic image or C99 structures.

## CSS1 behavior

Family declarations and explicit `inherit` preserve inherited values. Numeric weights cover 100–900; `normal` maps to 400 and `bold` to 700. Style accepts `normal`, `italic`, and `oblique`; variant accepts `normal` and `small-caps`. Invalid declarations are ignored without overriding valid declarations.

The relative CSS1 model advances or reduces the inherited numeric weight by 100 and clamps it to 100–900. `bolder` at 900 remains 900. This produces two deliberate differences from Chromium's computed mapping:

- `child-bolder`: CSS1 500, Chromium 700;
- `child-bolder-700`: CSS1 800, Chromium 900.

The third delta is CSS1-only `font-variant: normal` versus modern `all-small-caps`. The other 24 values match Brave exactly. Case `001190_css1_font` records all three deltas explicitly. Complete CSS1 and glyph rasterization are not claimed.

Selector lists share one rule and its declaration list. Each alternative begins with `GROUP_START` and ends with `PART_LAST`; matching is independent per alternative and specificity is the maximum of the list. Global part and lookup indices are remapped consistently, and relative declarations apply only once even if alternatives overlap.

## Verification

```sh
py -3 tools/css1_font_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_font_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The runner checks 27 computed values, 27 real Brave computed styles, 24 exact matches and three deltas, deterministic repeated packages, physical preorder, input/package/browser hashes, two sequential reads, and independent compile/runtime switches.
