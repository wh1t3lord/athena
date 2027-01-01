# CSS2 tables

## Feature and binary model

Stable feature 78, `ATHENA_FEATURE_CSS_2_TABLE`, is controlled by default-on `ATHENA_CSS2_TABLE_ENABLED` and an independent extended runtime switch. The `css2-table` manifest directive accepts CSS2/CSS2.1 and the additive CSS3 manifest profile; section 54 advertises optional word `0x4000`. The shared Display3/CSS2-table acceptance is documented in [`css-table-display.md`](css-table-display.md).

Section 70 version 1 stores 32-byte records: node/parent indices, source row/column, rowspan/colspan, signed-Q4 horizontal/vertical spacing, display/border/caption/empty-cell/layout bytes, flags, RGBA border color, Q4 border width, and reserved data. C99 `athena_css2_table` validates every record, indices, enum ranges, spans, non-negative spacing, reserved fields, and duplicates before returning a lookup. Compile-disabled lookup returns `NOT_COMPILED`; compile-disabled semantic/layout opening rejects the section. Existing header/config ABI and section IDs are unchanged.

## Grid and inheritance behavior

The baker reuses the bounded iterative HTML table occupancy arrays. Cells are assigned in source order with at most 255 columns/rows; row groups receive neutral spans and ordered header/body/footer paint positions. Column-group and column records remain in the semantic table section without generating layout boxes.

`border-collapse`, `border-spacing`, `caption-side`, and `empty-cells` inherit by default and retain parent snapshots for explicit `inherit`. `table-layout` and `display` are non-inherited. Collapsed layout ignores spacing while preserving its computed value. Separate layout uses independent horizontal and vertical spacing. Fixed layout distributes the available width equally; automatic layout uses bounded intrinsic measurements. Empty cells suppress both background and all four border fragments.

All ten table display values are represented. Captions support CSS2 `top`, `bottom`, `left`, and `right`. The implementation deliberately retains these CSS2 values even though current Chromium rejects left/right and computes `top`. CSS initial spacing is zero; Chromium's HTML table UA default is separately visible as `2px`.

## Evidence and limits

Case `001219_css2_tables` has 42 table records, 77 DOM nodes, 24 rules, 43 boxes, 20 text runs/glyphs, 132 commands, and 40 batches/draw calls. The 17,024-byte, 25-section package has FNV-1a `0xDC1A6394`; reference RGBA is `0x41968539`.

Brave 159.1.101.68 matches 229 computed values. The report contains 18 inherited `caption-side:left/right` deltas and five UA default-spacing deltas. Bounded geometry matches 58 of 164 components with 106 deltas; 20 relative glyph-Y deltas and 25,716 raster pixel deltas are preserved. Background shorthand, full intrinsic column sizing, browser font metrics, and browser-identical rasterization are outside this scoped claim. Full CSS2 acceptance remains a separate stage.

```sh
py -3 tools/css2_tables_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_tables_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_tables_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Six CSS2.0 property registry rows link to this evidence: `display`, `border-collapse`, `border-spacing`, `caption-side`, `empty-cells`, and `table-layout`.
