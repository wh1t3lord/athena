# CSS2 selectors and deterministic pseudo states

## Feature and binary model

Stable feature 73, `ATHENA_FEATURE_CSS_2_SELECTORS`, is controlled by default-on `ATHENA_CSS2_SELECTORS_ENABLED` and an independent extended runtime switch. Section 54 advertises it with optional word `0x0200`. The `css2-selectors` manifest directive requires `css-profile css2`.

Optional section 63 version 1 stores 12-byte records:

```c
typedef struct athena_css2_selector_attribute_t {
    uint16_t rule_index;
    uint16_t part_index;
    uint16_t name_id;
    uint16_t value_id;
    uint16_t kind;
    uint16_t reserved;
} athena_css2_selector_attribute_t;
```

Kinds are presence, exact, includes, dash, and language. Presence uses `ATHENA_INVALID_ID16` for the value; language records use it for the name. The C99 `athena_css2_selector_attribute` lookup accepts a zero-based attribute ordinal for a rule part, validates ownership/kinds/string IDs, and returns `ATHENA_STATUS_NOT_COMPILED` when the feature is removed. Compile-disabled layout rejects section 63. Runtime opt-out rejects packages advertising feature 73. The section exists even with zero records so this behavior is unambiguous.

## Parser and cascade

Supported forms are `[name]`, `[name=value]`, `[name~=value]`, `[name|=value]`, quoted and unquoted values, empty quoted strings, `>`, `+`, `:first-child`, `:lang(...)`, `:hover`, and `:focus`. Existing CSS1 link/visited/active and first-line/first-letter handling remains available under its own profile. Unsupported escapes are rejected explicitly. Attribute selectors count as class-level specificity, while child and adjacent relations do not add specificity.

Relation flags are stored on the right simple selector, matching the existing `DESCENDANT_BEFORE` representation. Matching uses direct parent or previous-element-sibling links for CSS2 relations and ancestor iteration for descendants. `first-child` ignores text nodes. Inherited language uses the nearest `lang` ancestor. Invalid selector recovery rolls back every parallel CSS2 attribute record in addition to parts/classes/lookups.

`selector-hover <id>` and `selector-focus <id>` are bake-local directives. IDs pass through the final string remap. No global mutable hover/focus state or runtime event cache exists. Input-driven live states belong to the later input integration path.

## Evidence

Case `001214_css2_selectors` has idle and active packages, each 10,432 bytes with 25 sections. They contain nine selector records, 80 DOM nodes, 23 valid rules, 26 boxes, 22 text runs, 22 glyphs, and 22 commands in one draw call. Brave Browser 159.1.101.68 supplies computed styles, rectangles, text metrics, and `fromSurface=true` screenshots at 640×480, DPR 1. Active capture performs real focus and mouse-hover operations.

All 44 computed colors, 192 total rectangle components (96 per variant), and 44 glyph-Y/codepoint checks match across both variants. The 16px fixture has a 2px Range-to-line-box font-leading offset in every browser glyph measurement; glyph-Y comparison normalizes that explicit offset instead of comparing unrelated outline coordinates. Package FNV-1a values are `0xB6B8B41F` and `0x1DA84646`; RGBA FNV-1a values are `0xD3386AB5` and `0xAB7D82CD`. The raster comparison reports 16,079 different pixels and does not claim identical fallback glyph contours.

```sh
py -3 tools/css2_selectors_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_selectors_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_selectors_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The registry cases `000071_behavior_css_2_0_attribute_selectors` and `000078_behavior_css_2_0_selector_combinators` link to the same executable evidence with CSS2.0-specific `PASS`. Other CSS2.0 properties, origins, scripting states, paged/aural behavior, and full-profile acceptance remain independent.
