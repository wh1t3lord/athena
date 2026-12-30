# 001219 — CSS2 tables

## What is tested

This case validates all ten CSS2 table `display` modes, source-order `rowspan`/`colspan` occupancy, ordered header/body/footer groups, `border-collapse`, two-component `border-spacing`, four CSS2 `caption-side` values, inherited `empty-cells`, and fixed/automatic `table-layout`. Paint checks cover table/caption/cell borders, complete empty-cell suppression, linear commands, and batching.

Stable feature 78, `ATHENA_FEATURE_CSS_2_TABLE`, is controlled by default-on `ATHENA_CSS2_TABLE_ENABLED` and an independent extended runtime switch. Section 54 advertises optional word `0x4000`. Section 70 version 1 stores 42 32-byte records containing grid coordinates, spans, inherited modes, and bounded border data.

## Inputs

- [`tables.html`](input/tables.html) — four tables, four captions, column records, three row-group types, spans, and an empty cell.
- [`tables.css`](input/tables.css) — table display, border, spacing, caption, empty-cell, and fixed/auto declarations.
- [`tables.athbake`](input/tables.athbake) — CSS2 table opt-in for a 640×480 semantic/layout/paint package.
- [`invalid.athbake`](input/invalid.athbake) — rejected feature directive with an unexpected argument.
- [`tables-v1.athb`](golden/tables-v1.athb) — 17,024-byte package with 25 sections and FNV-1a `0xDC1A6394`.
- [`browser-tables.json`](golden/browser-tables.json) and [`browser-tables.png`](golden/browser-tables.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`, with computed styles and Range metrics.
- [`tables-v1.rgba`](golden/tables-v1.rgba) — deterministic reference output with FNV-1a `0x41968539`.
- [`tables-v1.json`](golden/tables-v1.json) and [`tables-manifest.txt`](golden/tables-manifest.txt) — aggregate evidence, exact matches, and documented deltas.

Normative references are CSS2 [`display`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visuren.html#propdef-display), [`border-collapse`](https://www.w3.org/TR/1998/REC-CSS2-19980512/tables.html#propdef-border-collapse), [`border-spacing`](https://www.w3.org/TR/1998/REC-CSS2-19980512/tables.html#propdef-border-spacing), [`caption-side`](https://www.w3.org/TR/1998/REC-CSS2-19980512/tables.html#propdef-caption-side), [`empty-cells`](https://www.w3.org/TR/1998/REC-CSS2-19980512/tables.html#propdef-empty-cells), and [`table-layout`](https://www.w3.org/TR/1998/REC-CSS2-19980512/tables.html#propdef-table-layout).

## Expected behavior

The separate table is 48×100 with four source-ordered rows. Its header is painted first, followed by body and footer groups. `span-col` occupies two columns at source row 2; `span-row` occupies source rows 3–4 and forces the following cells into columns 2 and 3. Their boxes are `(5,3,24,18)` and `(5,23,10,38)`.

The collapsed inline table is 310×38 including its left caption; the fixed-right table is 210×41; the top-caption automatic table is 200×36. Caption boxes are bottom `(1,84,46,16)`, left `(1,101,10,38)`, right `(201,139,10,41)`, and top `(1,180,198,16)`. The fixed first cell is `(6,139,91.5,18)`. Collapsing ignores spacing during layout while preserving its computed value. The hidden empty cell has no background or border command.

The package contains 77 DOM nodes, 24 rules, 43 boxes, 20 text runs, 20 glyphs, 132 commands, and 40 batches/draw calls. Repeated bakes are byte-identical and physical preorder is validated.

Brave matches 229 of 252 computed values. Eighteen differences are the inherited CSS2 `caption-side:left/right` behavior that Chromium rejects in favor of `top`; five are Chromium's table UA default `border-spacing:2px` where Athena's CSS initial value is zero. Bounded auto/fixed geometry matches 58 of 164 rectangle components and records 106 deltas. All 20 relative glyph-Y comparisons record font/Range metric deltas. Raster comparison reports 25,716 different pixels. These values document the scoped implementation and do not claim browser-identical table layout, typography, backgrounds, or rasterization.

## Pass criteria

- All 42 records have valid display/grid/span/mode fields, with neutral spans for row groups and no duplicate node records.
- Separate/collapsed spacing, fixed/auto widths, ordered groups, captions, and complete empty-cell paint suppression reproduce exactly.
- Invalid directive input fails without output; a legacy manifest omits sections 54 and 70.
- C99 default and compile-disabled smoke cover malformed records, runtime switching, two sequential reads, and `NOT_COMPILED` behavior.
- Browser computed, geometry, glyph, and raster deltas remain explicit in the generated evidence.
- `tools/css2_tables_evidence.py --bake <athena_bake> --smoke <athena_css2_tables_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_tables_smoke athena_css2_tables_disabled_smoke -j 4
py -3 tools/css2_tables_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_tables_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_tables_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
