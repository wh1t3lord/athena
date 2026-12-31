# CSS Text Decoration Level 3

The normative reference is [CSS Text Decoration Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-text-decor-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 97 and `ATHENA_TEXT_DECOR3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off lookup returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects either new section.

Section 95 stores 16-byte decoration records: node/declaration, line bits, style, underline position, RGBA, current-color flag, and zeroed reserved fields. Section 96 stores 16-byte emphasis records: node/declaration, shape, fill, position, flags, RGBA, and a standard or single-ASCII codepoint. Records are sorted by node and looked up with binary search. No CSS parsing or decoration cache is created during lookup.

Text shadows continue to use the existing versioned 16-byte records in section 66. They are not duplicated. The Text Decor manifest enables the existing CSS2 text-shadow path when compiled and enabled at runtime.

## Implemented paint profile

- `text-decoration-line`, `text-decoration-style`, `text-decoration-color`, and their `text-decoration` shorthand;
- solid, double, dotted, dashed, and wavy deterministic rect fragments;
- `text-underline-position: auto | under | left | right | under left | under right` with horizontal-layout geometry;
- `text-emphasis-style`: none, dot, circle, double-circle, triangle, sesame, filled/open, and a single-ASCII string as computed data;
- `text-emphasis-color`, `text-emphasis-position`, and their `text-emphasis` shorthand;
- CSS-wide `initial`, `inherit`, and `unset`, with non-inherited decoration line/style/color becoming initial on `unset` and underline/emphasis inheriting;
- existing CSS2 text-shadow records and offset rendering.

The C99 fragment enumerators are shared by the baker and binary validator. Paint order is shadows, underline/overline, text, emphasis, then line-through. Standard emphasis uses bounded 5×5 masks. Single-ASCII strings are computed-only in this profile. Arbitrary string/grapheme shaping, complete vertical writing modes, font-specific decoration metrics, and browser-identical text rasterization are outside the supported profile.

## Verified evidence

Case `001243_css3_text_decor` contains 20 decoration records, 20 emphasis records, and 18 shared shadow records. Its 19,520-byte package has 28 sections and FNV-1a `0x23C2DE9D`; RGBA FNV-1a is `0x8F27A3B3`. The paint list contains 261 commands in 76 batches/draw calls. Tests validate every record, fragment count, malformed input, runtime-disabled lookup, compile-disabled loading, actual line pixels, and two sequential reads.

Four upstream inputs execute:

- `text-decoration-color.html`: independent underline/overline/line-through colors, FNV-1a `0x3FEE850F`;
- `text-decoration-style-multiple.html`: coral solid, skyblue dashed, and green wavy records, FNV-1a `0x0F886301`;
- `text-emphasis-style-001.html`: no marks for `text-emphasis-style: none`, FNV-1a `0x6E9B1D87`;
- `text-shadow/basic.html`: grey 3px/3px offset shadow at 30px/30px, FNV-1a `0xCD9B8605`.

The complete `css/css-text-decor` inventory classifies **747 files = 4 supported / 481 pending / 262 excluded**, tree `0f12b2aaf19e3bb9bf265f697b5991c31c858259`, inventory FNV-1a `0x32198BB3`.

Brave 159.1.101.68 confirms all 20 computed profiles at 640×480 and DPR 1. All 20 geometry comparisons have documented line/font metric deltas. Full-raster difference is 14,506 channel bytes; browser-identical decoration metrics are not claimed.

## Validation

```bat
py -3 tools/decor3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_text_decor_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_text_decor_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_text_decor" --output-on-failure
```

The generator checks deterministic repeated bakes, invalid manifests, physical preorder, exact records and shared shadows, upstream behavior, complete inventory, Brave computed styles and geometry, fragment geometry, and reference RGBA.
