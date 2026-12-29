# CSS1 display

## Binary and feature model

Stable feature 66, `ATHENA_FEATURE_CSS_1_DISPLAY`, is controlled by default-on `ATHENA_CSS1_DISPLAY_ENABLED` and an independent extended runtime switch. Optional section 54 advertises it with optional word `0x0004`.

Optional section 56 version 1 contains four-byte `{node_index, display, reserved}` records. Values are `none`, `block`, `inline`, and `list-item`. The C99 `athena_css1_display` lookup validates ownership, reserved bytes, value range, and duplicates. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects section 56.

The display profile uses `ATHENA_LAYOUT_DISPLAY_LIST_ITEM` alongside the existing block and inline flags. Marker text runs use `ATHENA_LAYOUT_TEXT_LIST_MARKER`, an invalid text ID, and their list-item owner. Both layout and paint validators verify that ownership; the paint builder assigns marker commands to the owner's box rather than its parent's box.

## Cascade and suppressed subtrees

`block` and `list-item` share block-level line generation, alignment, and parent cursor handling. `inline` preserves inline behavior. Explicit `inherit` copies the parent's display, while default children do not inherit it. Invalid declarations have no effect.

The display profile also supplies UA list defaults: `ul` and `ol` are blocks with 16-pixel vertical margins and 40-pixel left padding, and `li` is a list item. Author declarations override those defaults through the existing cascade priorities.

A dedicated hidden-subtree range preserves computed records while suppressing every descendant box, text run, glyph, and paint command. This fixes the intermediate state where a hidden parent was skipped but its child could still create layout data. Legacy packages without `css1-display` retain the previous subtree-skip behavior.

## Linear list markers

Unordered list items emit U+2022 bullet glyphs. Ordered list items compute their ordinal from preceding `li` siblings and emit decimal digits followed by a period. The implementation is iterative and bounded by the DOM's 16-bit indices, with no recursion or additional DOM nodes.

`append_marker` creates a normal linear text run with the marker flag and invalid text ID, then emits glyphs at the outside position before restoring the content cursor. This keeps marker generation, layout validation, paint commands, and batching in one linear path. The reference rasterizer uses fallback bullet contours rather than claiming pixel-identical browser circles.

## Brave comparison and verification

Case `001207_css1_display` contains 25 IDs, 28 records, 52 DOM nodes, 23 boxes, 19 text runs, 54 glyphs, and 19 commands in one draw call. All 25 computed display values match Brave. Geometry reports 85 exact of 88 components: one 16-pixel root list-margin delta and two inline font deltas. All 43 normal glyph-Y checks match, and all 11 marker glyphs have exact codepoints and owners.

The 8,896-byte package contains 28 sections. C99 default and compile-disabled smoke tests cover all records, eight marker runs, hidden descendants, malformed values, two sequential reads, and runtime switches. Repeated bake, physical preorder, input/browser identities, and generated evidence are deterministic.

```sh
py -3 tools/css1_display_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_display_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_display_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

All CSS2 display modes remain subsequent work. CSS1 `list-style-*` properties and the profile-wide inventory are covered by their focused cases and [CSS1 acceptance](css-1-acceptance.md).
