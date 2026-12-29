# CSS2 positioning and stacking

## Feature and binary model

Stable feature 76, `ATHENA_FEATURE_CSS_2_POSITION`, is controlled by default-on `ATHENA_CSS2_POSITION_ENABLED` and an independent extended runtime switch. The `css2-position` manifest directive requires `css-profile css2`; section 54 advertises optional word `0x1000`.

Section 67 version 1 stores 28-byte `{node_index, containing_node, offsets_q4[4], clip_q4[4], z_index, modes, reserved, flags, reserved_tail}` records. Offsets use top/right/bottom/left order and signed Q4. Independent bit flags record specified, percentage, clip-side, clip-enabled, and z-auto states. Modes pack position, overflow, and visibility without enlarging existing ABI records.

Section 68 version 1 stores 8-byte `{node_index, parent_index, z_index, flags}` records in stable paint order. Parent identifies the nearest positioned ancestor with a non-auto z-index. C99 `athena_css2_position` and `athena_css2_stacking` validate masks, ranges, auto/percent consistency, containing links, z-order, and duplicates. Compile-disabled lookups return `NOT_COMPILED`; compile-disabled semantic/layout opening rejects these sections.

## Containing blocks and flow

Relative positioning shifts the visual box without changing subsequent flow geometry. Absolute and fixed boxes are removed from flow and do not trigger a new line, clear, or pending-space mutation in their parent. Absolute uses the nearest positioned ancestor's padding box; fixed uses the viewport. Left/top take precedence over right/bottom in the bounded LTR profile, and percentage offsets carry separate flags.

The builder restores relative flow coordinates when closing a box. Existing HTML5 controls retain their independent absolute path; packages without the `css2-position` directive do not emit sections 54, 67, or 68 and retain legacy behavior.

## Stacking, clipping, and visibility

Stacking uses stable z-value insertion order over linear command records: negative values, ordinary/z-auto, then increasing positive values. Equal levels preserve source order and parent/child links are explicit. This is a flat stable profile and does not claim full nested stacking-context conformance.

`rect()` uses top/right/bottom/left offsets from their respective sides. CSS2 clipping is enabled only when overflow is not visible. Overflow hidden, scroll, and auto create box clips; scrollbar UI is outside the profile. Parent clips intersect iteratively and can have zero area. Runtime `athena_paint_open` validates the same `rect()` geometry and nearest-clip ownership.

CSS2.0 visibility is non-inherited: a default child is visible unless declared otherwise. Hidden/collapse boxes retain layout but their backgrounds, borders, images, and direct text are not painted; an explicitly visible child can still paint. `inherit` uses the parent's frozen computed visibility.

## Evidence

Case `001217_css2_position` has 20 targets, 24 position records, twelve stacking records, 59 DOM nodes, 22 rules, 23 boxes, 19 text runs, 19 glyphs, 28 commands, 26 batches/draw calls, and six clip records. The package is 11,136 bytes with 26 sections and FNV-1a `0x7F7E05DE`; reference RGBA is `0x97599795`.

Brave 159.1.101.68 matches 179 computed values and all 84 rectangle components. The only revision delta is the default hidden child: CSS2.0 computes visible while Chromium computes hidden. All 19 normalized glyph-Y/codepoint checks match and every run records a 2px Range-to-line-box offset. Raster comparison reports 8,244 different pixels without a browser-identical glyph or scrollbar claim.

```sh
py -3 tools/css2_position_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_position_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_position_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Nine CSS2.0 property registry rows link to this scoped evidence. CSS2.1 positioning, complete nested stacking, scrollbar UI, browser-identical typography, and full CSS2.0 acceptance remain independent.
