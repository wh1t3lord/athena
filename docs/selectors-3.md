# Selectors Level 3

The normative reference is [Selectors Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/selectors-3/Overview.html), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 90 and `ATHENA_SELECTORS3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 85 stores 16-byte selector records with rule/part indices, kind, flags, interned name/value IDs, and signed `an+b` arguments. `athena_css3_selector_records` returns the contiguous records for one selector part, and `athena_css3_selector_record_at` returns one validated record by index. Unknown kinds, invalid references, malformed negation links, and inconsistent argument records are rejected.

The baker performs selector matching while constructing layout. A loaded self-contained package reads precomputed DOM, layout, and paint data through the existing two-read loader; it does not parse selectors or reconstruct matching trees.

## Implemented matching profile

The current profile supports:

- `:root`, `:empty`, first/last/only child, first/last/only of-type, and the four nth variants;
- `odd`, `even`, integer, and signed `an+b` formulas stored in two `int16_t` fields;
- attribute presence, exact, includes, dash, prefix, suffix, and substring matching;
- `:not()` with universal, type, class, ID, or a single attribute argument;
- `:target`, `:enabled`, `:disabled`, and `:checked` for the documented static fixture states;
- existing descendant, child, and adjacent-sibling combinators and selector-list maximum specificity.

A negation parent links to its following auxiliary record. Universal arguments add no specificity; type, class, ID, and attribute arguments contribute to the appropriate specificity component. Ordinary CSS2 attributes are not counted twice when represented by section 85.

The parser tracks the first CSS3 record of each part when deciding whether a simple selector is empty. Consequently, selectors consisting only of an attribute or pseudo-class are retained and participate in layout instead of being silently discarded. Selector-list records are rebased to their final part indices and rolled back with the rest of a rejected group.

Empty prefix, suffix, and substring operands never match, as required by Selectors 3. Negation parents must have zero flags and point to the immediately following auxiliary record; auxiliary kinds, names, values, flags, and links are validated in one linear pass.

## Verified evidence

Case `001234_selectors3` contains 36 selector records covering 28 kind values, 32 CSS rules, and 37 declarations. Its 9,088-byte package has 26 sections and FNV-1a `0xD3A6B1A4`; reference RGBA has FNV-1a `0xBBF9BCBD`. Rendering produces nine commands, one batch, and one draw call.

Three upstream WPT fixtures execute with exact green targets and expected non-target colors. The complete `css/CSS2/selectors` inventory classifies **987 files = 3 supported / 553 pending / 431 excluded**, FNV-1a `0xBE2A1434`.

Brave 159.1.101.68 confirms nine text and five box computed colors at 640×480, DPR 1, with the target fragment. The full-raster comparison has 16,867 channel-byte differences; browser-identical rendering is not claimed.

The evidence does not claim complete Selectors Level 3, dynamic selector invalidation, full WPT/W3C execution, or every namespace/UI/state edge case. Unexecuted inventory entries remain pending with their upstream identities.

## Validation

```bat
py -3 tools/selectors3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_selectors3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_selectors3_(smoke|disabled_smoke|corpus)$" --output-on-failure
```

The generator checks deterministic repeated baking, invalid-manifest rejection, physical preorder, all selector kinds, negation links and specificity inputs, exact layout colors, three upstream fixtures, the complete classified inventory, Brave metadata, RGBA identity, and independent compile/runtime switches.
