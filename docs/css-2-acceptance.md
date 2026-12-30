# CSS2.0 acceptance

## Evidence-complete profile

Case `001224_css2_acceptance` links **104 CSS2.0 properties and 11 behavior records** to executable evidence. Forty-two shared box/background/font/text properties reuse their reviewed CSS1 cases only after checking the CSS2.0 behavior delta; CSS2-specific selectors, cascade, sizing, positioning, tables, generated content, outlines, cursors, paged media, and aural records keep separate focused cases.

The aggregate evidence fails if any property or behavior loses its link. Linked files must exist, except for the acceptance file being generated. This is an evidence-complete profile, not a claim that every browser's full layout, printing, speech, nested stacking, or typography is identical.

## Page-margin completion

The `at-page` behavior now includes four-side `margin` and all longhands. Base `@page` declarations flow into named and pseudo contexts unless overridden. The implementation stores unsigned Q4 margins in the existing 16-context bounded array, preserving the public binary format.

Page-local layout applies the margin to X/Y and available width/height. Auto-width blocks are recalculated when a new page has different margins; explicit widths remain intact. The margin fixture checks three results: `(x=40,y=10,width=140)`, `(5,5,175)`, and `(0,0,200)`. Margin at-rules, running headers, and full browser print layout remain separate scope.

## Float and positioned stacking

The float-position fixture combines:

- `position: relative; float: left/right` with z-index 1/2;
- `clear: both`, which is static and has no stacking record;
- an absolute sibling with z-index 3;
- an absolute child with z-index 4 and the left float as stacking parent.

The expected paint order is `clear → float-left → float-right → absolute → left-child`. Geometry is exact: the floats are 80×40 at x=0 and x=320, clear starts at y=40, and the two absolute rectangles use their positioned containing blocks. The C99 smoke validates all records, geometry, stacking parents, command order, two sequential reads, and the runtime position switch.

## Aggregate and rendering evidence

The 4,928-byte, 28-section float package has FNV-1a `0x4747FDA0`. It contains 20 DOM nodes, eight rules, eight boxes, five runs/glyphs, and ten commands/batches/draw calls. Brave 159.1.101.68 at 640×480 and DPR 1 matches all **24 geometry components** and all **24 position/float/clear/z-index values**. The independent RGBA has FNV-1a `0xA7001791`; raster comparison reports **395 different pixels** and does not claim identical typography.

The acceptance generator also validates all 104/11 links, nine margin geometry checks, deterministic repeated bake, physical preorder, and the independent RGBA. The `float-position` and `at-page` behavior records link to their focused evidence rather than duplicating cases.

```sh
py -3 tools/css2_acceptance_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_acceptance_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_acceptance_(smoke|corpus)$' --output-on-failure
```
