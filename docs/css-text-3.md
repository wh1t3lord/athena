# CSS Text Level 3

The normative reference is [CSS Text Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-text-3/Overview.html), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 96 and `ATHENA_TEXT3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off lookup returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects either Text3 section.

Section 93 stores 16-byte computed records: node/declaration links, `overflow-wrap`, `word-break`, `line-break`, tab kind/value, and zeroed flags. Section 94 stores 8-byte soft-wrap records containing an element and a global glyph index, kind zero, and zeroed reserved data. Both are optional append-only sections; existing binary IDs, strides, and two-read loading are unchanged.

The C99 API validates record ordering and values. Break validation opens the validated layout view once per section query and verifies that each referenced glyph has `ATHENA_LAYOUT_GLYPH_LINE_BREAK` and belongs to the same element. Lookup does not parse CSS, build a DOM, or allocate a line-breaking cache.

## Implemented layout profile

- `overflow-wrap: normal | break-word | anywhere` and the legacy `word-wrap` alias;
- `word-break: normal | keep-all | break-all | break-word`;
- `line-break: auto | loose | normal | strict | anywhere`, with `anywhere` enabling the supported emergency-wrap path;
- `tab-size` as a non-negative number or absolute length, including zero and the fixture's `ch` length;
- inherited values, `initial`, and `unset`;
- whole-word wrapping for the bounded Latin profile and glyph-level emergency wrapping for `break-all`, `break-word`, and `anywhere` when `white-space` permits wrapping;
- nearest-block constraints for inline content, preserved U+0009 glyphs with next-stop advances, and distinct forced `<br>` and soft-wrap handling.

The fixed text model uses the baked 0.5em space advance. The `ch` calculation uses that model for the supported monospace fixture. Full UAX#14 classification, grapheme-cluster shaping, arbitrary system-font metrics, min-content intrinsic sizing, and browser-identical line breaking are outside this profile. Computed `loose` and `strict` values are preserved, but a complete language-specific rule engine is not claimed.

## Verified evidence

Case `001242_css3_text` contains 17 computed records and nine soft-wrap records. Its 12,160-byte package has 26 sections and FNV-1a `0x909ABA78`; RGBA FNV-1a is `0xD025DBE5`. The 165 glyphs produce 46 commands in one batch and one draw call. Tests cover normal/keep-all overflow, emergency wrapping, nowrap, CSS-wide keywords, the alias, six tab variants, malformed records, and both switches.

Three upstream WPT inputs execute through the real baker:

- `tab-size-integer-001.html`: one U+0009 followed by four equal spaces, FNV-1a `0x9ACAC6FC`;
- `overflow-wrap-002.html`: wrapping reference and nowrap overflow behavior, FNV-1a `0xB77E5256`;
- `word-break-break-all-inline-001.html`: six glyphs on the first line and four on the second, with the explicit `<br>` excluded from soft-break records, FNV-1a `0x6BE681CB`.

The complete `css/css-text` inventory classifies **3,236 files = 3 supported / 2,039 pending / 1,194 excluded**, tree `098812c1928522272ee644e30dbcb3a2684c8544`, inventory FNV-1a `0xEA56EBF0`. Upstream assertions compare computed and glyph behavior; they do not claim complete Ahem/font raster equivalence.

Brave 159.1.101.68 confirms all 17 computed profiles at 640×480 and DPR 1. Three geometry records match exactly, 14 have explicit line/auto-height deltas, two absolute tab-stop X positions match, and four inherit the reference-font advance delta. Full-raster difference is 32,973 channel bytes.

## Validation

```bat
py -3 tools/text3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_text_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_text_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_text" --output-on-failure
```

The generator checks repeated byte-identical bakes, invalid manifests, physical preorder, exact records and break links, actual wrap/tab geometry, upstream behavior, complete inventory, Brave metadata, and reference RGBA. The native runners additionally check two sequential reads, runtime-disabled lookup, compile-disabled package rejection, and malformed input.
