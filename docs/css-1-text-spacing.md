# CSS1 word-spacing and letter-spacing

## Binary and cascade model

Optional feature 54 and section 44 version 1 add eight-byte records `{node_index, word_q4, letter_q4, reserved}` with signed 1/16-CSS-pixel spacing. `ATHENA_CSS1_SPACING_ENABLED` physically includes the implementation by default; runtime feature `ATHENA_FEATURE_CSS_1_SPACING` independently accepts or rejects the section. The `css1-spacing` manifest directive selects this behavior and leaves packages without the directive unchanged.

`normal` and unitless zero produce zero additional advance. Word spacing applies to whitespace and letter spacing to every glyph, including negative values. Both inherit by default, accept explicit `inherit`, and suppress invalid declarations without replacing the previous valid value. The supported length profile covers `px`, `pt`, `pc`, `mm`, `cm`, `in`, `em`, and `ex`.

Layout writes each run's actual advance width as unsigned Q4 in the existing `athena_layout_text_t.reserved` field when section 44 exists. Paint uses that width instead of recomputing `glyph_count * font_size / 2`. The record size and all older package layouts remain unchanged; a nonzero width without section 44 is rejected. C99 lookup validates record version, stride, ownership, reserved data, and duplicates.

## Brave comparison

Case `001195_css1_text_spacing` contains 14 IDs, 16 records, 42 text runs, and 42 glyph offsets. Brave Browser 159.1.101.68 at 640×480 and DPR 1 provides computed values and real per-character Range rectangles. Of 28 computed values, 26 match exactly. The two explicit deltas are:

- `1ex`: Athena uses its documented bounded fallback of half the 16px font, 8px; Chromium reports 7.84375px.
- `1pt` letter spacing: signed Q4 storage produces 1.3125px; Chromium computes 1.33333px and places glyphs at a 1.328125px interval.

Glyph comparison removes the difference between Athena's fixed 8px test advance and Chromium's 8.796875px monospace metric. This yields 39 exact offsets and three offsets associated with the documented `ex` and Q4 deltas. No unexpected differences are accepted.

## Rendering and verification

The package is 8,704 bytes and produces 42 text commands in one batch and one draw call. The C99 smoke verifies two sequential reads, record/layout/paint widths, malformed-record rejection, runtime switching, and 28 visible non-space glyphs. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`. Reference RGBA and repeated packages are byte-identical.

Athena's deterministic 5×7 raster is not represented as browser-identical typography. The real Brave `fromSurface=true` PNG is pinned for inspection, while geometry conformance uses Range rectangles and raster validation uses Athena's own committed RGBA.

```sh
py -3 tools/css1_spacing_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_spacing_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_spacing_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner additionally checks deterministic repeated bake, physical preorder, legacy directive behavior, browser/package/input hashes, and exact generated JSON/manifest content. Full text shaping and line breaking remain subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
