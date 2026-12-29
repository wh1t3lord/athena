# CSS1 text-transform

## Binary and cascade model

Optional feature 56 and section 46 version 1 add eight-byte records `{node_index, flags, reserved[2]}`. Modes are none, capitalize, uppercase, and lowercase. `ATHENA_CSS1_TRANSFORM_ENABLED` includes the implementation by default; runtime feature `ATHENA_FEATURE_CSS_1_TRANSFORM` independently accepts or rejects the section. The `css1-transform` manifest directive selects the behavior and leaves packages without it unchanged.

The property inherits by default and accepts explicit `inherit`. Keywords are case-insensitive. Unknown declarations are suppressed without replacing the previous valid value. Each record is validated for ownership, exclusive mode flags, reserved data, and duplicates.

Glyphs are transformed during layout generation. `uppercase` and `lowercase` apply to every mapped codepoint; `capitalize` applies uppercase only at word starts and leaves all other codepoints unchanged. The one-to-one mapping profile covers ASCII, Latin-1 letters, basic Greek, and Cyrillic, so run widths and binary record layouts remain unchanged. Matched loading performs no Unicode mapping or DOM text mutation.

## Brave and rendering evidence

Case `001197_css1_text_transform` contains 18 exact computed modes and 18 exact rendered-text comparisons against Brave Browser 159.1.101.68 at 640×480, DPR 1. The browser oracle uses computed `textTransform` and rendered `innerText`, since DOM Range text remains untransformed. Fixtures cover mixed-case words, inheritance, invalid declarations, Latin-1 accents, Greek, and Cyrillic.

The package is 13,120 bytes with 20 records, 54 runs, 187 transformed glyphs, and 54 commands in one batch and one draw call. C99 smoke verifies every codepoint, malformed records, two sequential reads, and runtime switching. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the transformed package. Non-ASCII glyphs use the documented fallback raster; whole-font browser pixel identity is not claimed.

```sh
py -3 tools/css1_transform_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_transform_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_transform_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner also verifies repeated deterministic bake, physical preorder, legacy directive behavior, all 187 visible glyphs, and input/package/browser hashes. Multi-codepoint mappings, the complete Unicode case database, and full shaping remain subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
