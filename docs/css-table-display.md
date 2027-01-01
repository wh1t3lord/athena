# CSS Display Level 3 table acceptance

The references are [CSS Display Level 3](https://www.w3.org/TR/css-display-3/) and [CSS2 tables](https://www.w3.org/TR/CSS2/tables.html), using the repository's pinned CSSWG revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Shared profile and compatibility

`css2-table` is now accepted as an additive opt-in under the CSS3 manifest profile as well as CSS2/CSS2.1. It continues to advertise feature 78, while `display3` advertises feature 100. Existing feature IDs, record layouts, section IDs, and two-read loading behavior are unchanged.

The shared builder maps `table` and `inline-table` to outer/inner Display3 records, and row groups, header/footer groups, rows, column groups, columns, cells, and captions to internal records. `table-column-group` and `table-column` retain internal computed records even though their layout boxes are suppressed. The legacy conversion now checks table kind before generic zero-display suppression.

## Executable evidence

Case `001253_css3_table_display` contains 49 Display3 records and 42 CSS2-table records. Sixteen sections are byte-identical with the CSS2 golden: DOM nodes, string data/table, attributes, selector lookup, boxes, text runs, glyphs, profile, paint commands, batches, clips, and table records. This demonstrates that the shared profile preserves the existing bounded table engine.

The shared package is **17,600 bytes**, has 26 sections, and has FNV-1a `0x5647CC21`. It contains 43 boxes, 20 text runs/glyphs, 132 commands, and 40 draw calls.

The fixed pixel package is **7,360 bytes**, has 27 sections, and has FNV-1a `0xF3FFC525`. It contains 16 boxes, seven glyphs, 14 commands/draw calls, and RGBA FNV-1a `0x7C05B5C5`.

Brave 159.1.101.68 confirms 14 display values and eight exact rectangles at 640×480/DPR 1. The table is 320×64, the caption is 320×16, and each cell is 160×16. Header/body/footer groups begin at y = 16, 32, and 48 despite the footer appearing first in source order. The comparison reports **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%).

Text is transparent in the pixel fixture; it validates table geometry and colors, not font rasterization. Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid CSS1 and duplicate-directive manifests are rejected. Existing Display3 and CSS2-table compile-disabled executables reject the shared package.

## Validation

```bat
py -3 tools/table_display_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_table_display_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_table_display_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_table_display_d3d11_smoke.exe --display-disabled-smoke build/vs26/Debug/athena_css3_display_disabled_smoke.exe --table-disabled-smoke build/vs26/Debug/athena_css2_tables_disabled_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_table_display" --output-on-failure
```

This stage covers the existing HTML table engine and its Display3 integration. Generic CSS table generation for arbitrary elements, contextual internal blockification, full intrinsic column sizing, complete Display 3, full WPT, general font raster parity, and browser-identical rendering remain outside its claims.
