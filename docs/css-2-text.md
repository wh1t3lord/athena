# CSS2 fonts and international text

## Feature and binary model

Stable feature 75, `ATHENA_FEATURE_CSS_2_TEXT`, is controlled by default-on `ATHENA_CSS2_TEXT_ENABLED` and an independent extended runtime switch. The `css2-text` manifest directive requires `css-profile css2`; section 54 advertises optional word `0x0800`.

Section 65 version 1 stores 8-byte `{node_index, font_size_adjust_q8, font_stretch, direction, unicode_bidi, reserved}` records. `0xFFFF` represents `font-size-adjust: none`; numeric values use unsigned Q8. Stretch levels 0–8 are the absolute CSS2 keywords. Ordered `narrower` and `wider` lookup tables include the transitions through normal and clamp at the absolute endpoints.

Section 66 version 1 stores 16-byte `{color, node_index, shadow_index, x_q4, y_q4, blur_q4, reserved}` records. Offsets and blur are signed Q4; blur must be nonnegative. The bounded profile accepts at most two shadows per element and colors before or after the two/three lengths. C99 `athena_css2_text_style` and `athena_css2_text_shadow` validate ranges, reserved fields, and duplicates. Compile-disabled lookups return `NOT_COMPILED`; compile-disabled semantic/layout opening rejects these sections.

## Cascade and text behavior

`font-size-adjust`, `font-stretch`, `text-shadow`, and `direction` inherit. `unicode-bidi` starts at normal and changes only through a declaration, including explicit `inherit`. Parent snapshots are retained during cascade evaluation so a later `inherit` cannot accidentally reuse an earlier declaration on the same element.

RTL start alignment is computed during layout. The bounded CSS2 override path reverses codepoints within a word; embed preserves logical order. This is a whole-word profile, not an implementation of Unicode UAX#9, shaping, mirroring, isolates, or mixed-direction runs.

Each nonzero-blur shadow emits nine repeated-glyph commands in a 3×3 neighborhood. This deterministic approximation is not Gaussian blur. Paint validation accepts a text command only when it is the original run or matches a section 66 shadow color and Q4-derived offset. Original and shadow commands retain their text-run geometry and enter the same compatible batch.

## Evidence and revision deltas

Case `001216_css2_text` has 17 targets, 21 style records, six shadow records, 54 DOM nodes, 18 rules, 20 boxes, 17 text runs, 21 glyphs, 31 commands, one batch, and one draw call. The package is 8,576 bytes with 26 sections and FNV-1a `0x78EEB498`; reference RGBA is `0x69E56AC5`.

Brave 159.1.101.68 matches 65 computed-style results and all 72 rectangle components. It computes `narrower`/`wider` as inherited modern values and reports `isolate` for the CSS2 normal/override cases, producing 20 explicit revision deltas. Two outer override codepoints differ from modern logical order; the other 19 normalized glyph-Y/codepoint checks match. All 17 runs record a 2px Range-to-line-box offset. Raster comparison reports 4,032 different pixels without a browser-identical typography claim.

```sh
py -3 tools/css2_text_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_text_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_text_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The five CSS2.0 property registry rows link to this scoped evidence. CSS2.1, CSS Fonts 3, CSS Writing Modes 3, full UAX#9 behavior, platform font selection, and complete CSS2.0 acceptance remain independent.
