# CSS1 text-align

## Binary and cascade model

Optional feature 57 and section 47 version 1 add eight-byte records `{node_index, flags, reserved[2]}` for left, center, right, and justify. `ATHENA_CSS1_ALIGN_ENABLED` includes the implementation by default; runtime feature `ATHENA_FEATURE_CSS_1_ALIGN` independently accepts or rejects the section. The `css1-align` directive selects the behavior and leaves packages without it unchanged.

The property is inherited and accepts explicit `inherit`. Keywords are case-insensitive, and invalid declarations are suppressed. Alignment runs only for block containers, preventing duplicate shifts for nested inline content.

## Line geometry

Each frame stores the first glyph index of its current line. Before a wrapped line break or block close, layout excludes trailing whitespace and computes the remaining inline width. Center and right shift all line glyphs and text-run origins once. Justify distributes the remainder across internal whitespace only. Forced breaks and the final line stay left.

The existing `athena_layout_text_t.reserved` Q4 field stores run widths when section 47 is present. Justified spaces receive their additional width there, so paint commands and decoration share the glyph geometry. Legacy packages keep zero and the legacy width formula. No temporary line buffer or recursive traversal is required.

## Brave and verification

Case `001198_css1_text_align` contains 14 exact computed modes and 87 exact glyph positions against Brave Browser 159.1.101.68 at 640×480, DPR 1. The justified first line has two expanded spaces with 4.8125px added to each; the final line is left. Browser center starts are rounded to whole CSS pixels and checked explicitly.

The package is 10,560 bytes with 16 records, 52 runs, 87 glyphs, and 52 commands in one batch and one draw call. C99 smoke verifies 68 visible non-space glyphs, run widths, malformed records, two sequential reads, and runtime switching. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the aligned package.

```sh
py -3 tools/css1_align_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_align_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_align_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner also checks deterministic repeated bake, physical preorder, legacy directive behavior, zero legacy run widths, and input/package/browser hashes. Full shaping and complex line breaking remain subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
