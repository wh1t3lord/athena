# CSS1 text-indent

## Binary and cascade model

Optional feature 58 and section 48 version 1 add eight-byte records `{node_index, indent_q4, flags, reserved}`. The signed Q4 value stores lengths or percentages, with one bit selecting percentage interpretation. `ATHENA_CSS1_INDENT_ENABLED` includes the implementation by default; runtime feature `ATHENA_FEATURE_CSS_1_INDENT` independently accepts or rejects the section. The `css1-indent` directive selects the behavior and leaves packages without it unchanged.

The property inherits by default and accepts explicit `inherit`. Invalid declarations are suppressed without changing the previous value. The existing signed CSS1 length parser supplies `px`, `pt`, `pc`, `mm`, `cm`, `in`, `em`, and `ex`, including negative values and unitless zero.

## Layout and wrapping

Block start applies the indent to the first cursor only. Percentages resolve against the block's content width. Subsequent wrapped and forced-break lines start at the original left edge. Center and justify use the resulting cursor and remaining width, so no second indent is introduced.

The shared glyph wrapping logic ignores trailing whitespace when choosing a wrap point; the next word wraps instead. This keeps trailing space on the previous line and makes the three-line fixture produce `aa bb`, `cc ee`, and `ff` in both renderers. Run widths and existing binary strides are unchanged.

## Brave and verification

Case `001199_css1_text_indent` contains 18 IDs and 99 positions. Sixteen computed values match Brave exactly. The explicit deltas are `ex = 8px` versus Chromium's 7.84375px and Q4 `pt = 1.3125px` versus computed 1.33333px/Range 1.328125px. Glyph comparison reports 97 exact positions and those two deltas.

The package is 12,800 bytes with 20 records, 60 runs, 99 glyphs, and 60 commands in one batch and one draw call. C99 smoke verifies 78 visible non-space glyphs, including partially clipped negative-indent output, malformed records, two sequential reads, and runtime switching. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the indented package.

```sh
py -3 tools/css1_indent_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_indent_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_indent_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner also checks repeated deterministic bake, physical preorder, legacy directive behavior, browser/input/package hashes, and exact generated evidence. Full browser metrics and complex line breaking remain subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
