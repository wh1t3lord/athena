# CSS1 vertical-align

## Binary and cascade model

Optional feature 59 and section 49 version 1 add eight-byte records `{node_index, offset_q4, kind, reserved}`. The low four bits of `kind` select baseline, sub, super, text-top, text-bottom, middle, top, bottom, or a signed length. `ATHENA_CSS1_VERTICAL_ALIGN_PERCENT` interprets a length as a percentage of the element's computed line height. Keyword records have a zero offset; malformed flags, offsets, owners, and duplicate records are rejected.

`ATHENA_CSS1_VERTICAL_ALIGN_ENABLED` is enabled by default and removes the implementation when explicitly set to zero. Runtime feature `ATHENA_FEATURE_CSS_1_VERTICAL_ALIGN` independently accepts or rejects the section. The `css1-vertical-align` baker directive enables the new behavior; omitting it preserves legacy packages.

The property starts at baseline for every element and is not implicitly inherited. Explicit `inherit` copies the parent's stored kind and offset. Invalid declarations leave the preceding valid declaration unchanged. Physical offsets of nested inline boxes still compose, as required by their containing inline boxes.

## Inline line boxes

Length offsets raise the inline box, so glyph Y decreases by the specified amount. Percentages use the element's own computed line height. The baker tracks maximum upward and downward extents, moves the line's baseline when a larger upward extent arrives, and grows the line box without counting that upward extent twice in block height.

`top` and `bottom` are resolved after the line is complete. Their temporary four-byte-per-glyph placement records exist only in the baker; loaded packages contain final run/glyph/paint coordinates and no temporary placement cache. The fixture includes a 12px-raised sibling, so these keywords are tested against a line box taller than their own inline box.

The built-in reference-font keyword metrics are calibrated from Brave's monospace 16px Range geometry: `sub` lowers by 4.1875px, `super` raises by 6.328125px, `text-bottom` raises by 1px, and `middle` lowers by 1.078125px. `text-top` is baseline-aligned for the equal-font fixture. These metrics scale with the baked font size; full platform font metrics and replaced-inline/table-cell alignment remain separate work.

## Brave comparison and verification

Case `001200_css1_vertical_align` has 43 IDs, 24 target elements, 18 line boxes, and 60 glyphs. Twenty-two computed values and 22 relative target-to-baseline Y positions match Brave exactly. The two documented deltas are Q4 `1ex = 8px` versus Chromium's 7.84375px and Q4 `1pt = 1.3125px` versus computed 1.33333px/Range 1.328125px. Sixteen of 18 line heights match exactly; the same two units account for the others.

Absolute glyph Y comparison reports 36 exact and 24 delta positions. The two unit deltas alter subsequent line tops; one cancels within the raised `ex` glyph itself. Relative comparisons isolate unit precision from line accumulation. All 60 DOM-order and horizontal-advance checks pass. Athena uses an 8px built-in advance while Brave's selected monospace uses 8.796875px, so browser-identical typography is not claimed.

The 17,216-byte package contains 45 records, 60 runs, 60 glyphs, and 60 commands in one batch and one draw call. C99 smoke checks every target, line-box height, run/paint agreement, all 60 visible glyphs, malformed records, two sequential reads, and runtime switching. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package.

```sh
py -3 tools/css1_vertical_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_vertical_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_vertical_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner also checks deterministic repeated bake, physical preorder, legacy directive behavior, browser/input/package hashes, and exact generated evidence. Full browser font/inline-layout conformance remains subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
