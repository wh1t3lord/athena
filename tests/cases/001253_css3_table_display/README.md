# 001253 — CSS Display Level 3 table acceptance

## What is tested

This case validates the additive `display3` + `css2-table` manifest profile, every table/internal display mapping used by the bounded table engine, cross-profile layout/paint identity, row-group ordering, caption placement, column suppression, independent feature switches, and fixed-table Brave geometry.

The shared fixture contains 49 Display3 records and 42 CSS2-table records. Sixteen semantic/layout/paint sections are compared byte-for-byte with case `001219_css2_tables`: DOM nodes, strings, attributes, selector lookup, boxes, text runs, glyphs, profile, commands, batches, clips, and table records. This checks the shared behavior rather than duplicating the original table property tests.

The pixel fixture uses an explicit fixed 320px table with a caption and header/body/footer groups. Its two 160px cells per row validate `table`, `table-caption`, `table-header-group`, `table-row-group`, `table-footer-group`, `table-row`, and `table-cell` with transparent text.

The normative references are [CSS Display Level 3](https://www.w3.org/TR/css-display-3/) and [CSS2 tables](https://www.w3.org/TR/CSS2/tables.html), using the repository's pinned CSSWG revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Inputs

- [`tables.html`](input/tables.html), [`tables.css`](input/tables.css), and [`shared.athbake`](input/shared.athbake) — four tables, all internal display mappings, captions, spans, row groups, and cross-profile comparison.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), and [`pixel.athbake`](input/pixel.athbake) — the fixed caption/header/body/footer geometry fixture.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS1 table profile and duplicate Display3 directive.
- [`shared-v1.athb`](golden/shared-v1.athb), [`pixel-v1.athb`](golden/pixel-v1.athb), and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic packages and reference pixels.
- [`browser-pixel.json`](golden/browser-pixel.json) and [`browser-pixel.png`](golden/browser-pixel.png) — real Brave capture at 640×480, DPR 1, using surface capture.
- [`table-display-v1.json`](golden/table-display-v1.json) and [`table-display-manifest.txt`](golden/table-display-manifest.txt) — executable evidence and validation contract.

## Expected behavior

The shared package has **17,600 bytes**, 26 sections, and FNV-1a `0x5647CC21`. It has 43 boxes, 20 text runs/glyphs, 132 commands, and 40 draw calls. All 42 mappings preserve the existing table layout and paint data exactly.

`table-column-group` and `table-column` still generate no layout box, but their Display3 records retain `ATHENA_CSS3_DISPLAY_INTERNAL` with internal kinds five and six. The legacy box-suppression path no longer erases these computed records.

The pixel package has **7,360 bytes**, 27 sections, and FNV-1a `0xF3FFC525`. It has 16 boxes, seven glyphs, 14 commands/draw calls, and RGBA FNV-1a `0x7C05B5C5`. Loading performs two sequential reads.

Brave **159.1.101.68** confirms 14 display values and eight exact rectangles. The caption occupies y = 0…16, header cells y = 16…32, body cells y = 32…48, and footer cells y = 48…64, even though the footer precedes the body in document order. The comparison has **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%).

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Existing Display3 and CSS2-table compile-disabled executables reject the shared package. No new feature ID, record ABI, or disabled library is introduced.

## Pass criteria

- Forty-two CSS2-table records have the correct Display3 outer/inner or internal mapping.
- All 16 compared sections match the CSS2 package byte-for-byte, including layout and paint.
- Column and column-group suppression preserves internal computed records.
- Fourteen Brave display values, eight rectangles, and all seven colors match; raster difference is zero for the committed fixture.
- Invalid manifests are rejected, deterministic packages reproduce, and both compile-disabled paths reject the shared package.
- `py -3 tools/table_display_evidence.py --bake <athena_bake> --smoke <athena_css3_table_display_smoke> --pixel-smoke <athena_css3_table_display_pixel_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_table_display_smoke athena_css3_table_display_pixel_smoke athena_css3_table_display_d3d11_smoke --parallel 8
py -3 tools/table_display_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_table_display_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_table_display_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_table_display_d3d11_smoke.exe --display-disabled-smoke build/vs26/Debug/athena_css3_display_disabled_smoke.exe --table-disabled-smoke build/vs26/Debug/athena_css2_tables_disabled_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_table_display" --output-on-failure
```

The acceptance scope is the existing bounded HTML table engine and its Display3 integration. Generic table generation for arbitrary non-table elements, contextual internal blockification, full intrinsic column sizing, complete Display 3, full WPT, general font raster parity, and browser-identical rendering are outside this stage.
