# CSS Grid Level 1 implementation notes

## Scope

Athena currently implements a bounded explicit-grid profile. The implementation references [CSS Grid Layout Level 1](https://www.w3.org/TR/css-grid-1/), including [explicit grids](https://www.w3.org/TR/css-grid-1/#explicit-grids), [track sizing](https://www.w3.org/TR/css-grid-1/#track-sizing), and [automatic placement](https://www.w3.org/TR/css-grid-1/#auto-placement-algo). Support is recorded per behavior through executable cases rather than inferred from the specification inventory.

## Binary and API model

Feature 111 and sections 119–121 are append-only. `ATHENA_GRID1_ENABLED` defaults to 1 and physically removes the implementation when set to 0. Runtime feature lookup uses the existing extension bitmap without changing the C ABI.

Each record is exactly 12 bytes:

- `athena_css3_grid_container_t`: preorder node, first track, column/row counts, display declaration, block/inline display, and bit flags.
- `athena_css3_grid_track_t`: owner node, declaration, signed Q4 length/percentage, axis, sizing kind, and cascade flags.
- `athena_css3_grid_item_t`: preorder node, declaration, one-based column/row lines, 8-bit spans, and placement/cascade bit flags.

Containers own contiguous columns followed by rows. C99 indexed and lookup APIs validate strides, ordering, ranges, ownership, counts, and record flags. Unknown old-package behavior is unchanged because these sections are optional and old IDs retain their strides.

## Explicit tracks and placement

Stage 5.12.1 supports fixed lengths and percentages. Lengths are stored in Q4 pixels; percentages resolve against the grid container's inner physical axis size. Grid items with automatic dimensions stretch to their assigned areas.

Placement first reserves items with definite numeric row and column lines. Automatic items then scan cells in row- or column-flow DOM order and skip occupied cells. Definite overlaps remain legal. The lookup-based implementation does not allocate an occupancy matrix or another layout tree. Track sizes, origins, and final coordinates are serialized into existing linear layout boxes during baking.

Case `001284_css3_grid_explicit` has a **7,104-byte** package with 34 sections, three containers, twelve tracks, eight items, eight commands/batches/draw calls, and FNV-1a `0xA136812A`. Reference RGBA is `0xC53E191D`. Brave confirms **11 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Compile-time and runtime disable paths, malformed-record rejection, repeated/reversed/CRLF determinism, and two negative manifests are covered.

Run:

```bat
py -3 tools/grid1_explicit_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_explicit_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_explicit_d3d11_smoke.exe --check
```

## Numeric placement and spanning

Stage 5.12.2.1 resolves `grid-column`/`grid-row`, start/end longhands, `span N`, and positive/negative numeric lines. Shorthand and longhand declarations participate independently in start/end cascade resolution through existing rule priorities. Negative lines are resolved against the explicit track count and serialized as positive one-based lines. The existing item stride is unchanged.

Automatic placement checks the full requested span before testing occupancy. Items with one definite axis retain it while the other axis scans for a free range. Width and height sum all tracks in the resolved area. Item lookup additionally rejects `line + span` beyond the container's explicit grid.

Case `001285_css3_grid_spanning` has a **6,464-byte** package with 34 sections, two containers, twelve tracks, six items, six commands/batches/draw calls, and FNV-1a `0xAFB22D4B`. Reference RGBA is `0x5E8AD4B5`. Brave confirms **8 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Out-of-range span rejection, repeated/reversed/CRLF determinism, and two negative manifests are covered. The preceding explicit-grid package remains byte-exact.

Run:

```bat
py -3 tools/grid1_spanning_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_spanning_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_spanning_d3d11_smoke.exe --check
```

## Named lines and areas

Stage 5.12.2.2 resolves bracket line names in `grid-template-columns`/`grid-template-rows` and named rectangles in `grid-template-areas`. Bracket groups do not create tracks; each name maps to the line before the following track. Area parsing handles quoted rows, empty `.` cells, row/column spans, and single-name `grid-area`. Resolved positions use the existing item record, so matched loading performs no name lookup or CSS parsing.

Case `001286_css3_grid_named` has a **7,552-byte** package with 34 sections, two containers, twelve tracks, eight items, eight commands/batches/draw calls, and FNV-1a `0x94DBC5BD`. Reference RGBA is `0x72447361`. Brave confirms **10 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism and two negative manifests are covered. The numeric and explicit packages remain byte-exact.

Run:

```bat
py -3 tools/grid1_named_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_named_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_named_d3d11_smoke.exe --check
```

## Fixed implicit tracks

Stage 5.12.2.3.1 supports positive out-of-range placement and row-flow implicit rows with fixed `grid-auto-columns`/`grid-auto-rows`. Placement first grows the required axis count, then emits all explicit and implicit columns followed by all explicit and implicit rows. New tracks use `ATHENA_CSS3_GRID_TRACK_IMPLICIT` (`0x08`) without changing existing record strides or explicit-track values.

Fully automatic items use an independent cursor. An item with only one automatic axis starts its own range scan and does not advance the fully automatic cursor. If no free explicit cell exists, row flow appends bounded implicit rows instead of failing placement. Intrinsic `auto` track sizing remains a separate track-sizing stage.

Case `001287_css3_grid_implicit` has a **9,472-byte** package with 35 sections, three containers, 22 tracks, twelve items, twelve commands/batches/draw calls, and FNV-1a `0xE26DB7C5`. Reference RGBA is `0x5E931AFD`. Brave confirms **15 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism and two negative manifests are covered. Preceding explicit, numeric, and named packages remain byte-exact.

Run:

```bat
py -3 tools/grid1_implicit_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_implicit_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_implicit_d3d11_smoke.exe --check
```

## Order-modified placement and painting

Stage 5.12.2.3.2 uses a stable insertion sort over grid item indices and the existing Display 3 `order` values. Definite and automatic placement follow order-modified document order while preserving DOM preorder and accessibility order. Definite items may overlap; occupancy checks apply only to automatic placement.

The paint builder maps grid items to `stack_z_` through the same Display 3 records used for placement and Flexbox. Stable command sorting therefore produces order-modified painting, with positioned `z-index` records retaining their established precedence.

Case `001288_css3_grid_order` has an **8,192-byte** package with 34 sections, three containers, fourteen tracks, ten items, ten commands/batches/draw calls, and FNV-1a `0x97C35A9A`. Reference RGBA is `0x91208305`. Brave confirms **13 named DOMRects** and **0 differing pixels / 307,200**, including an overlap whose visible color depends on paint order. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism and two negative manifests are covered. Preceding packages remain byte-exact.

Run:

```bat
py -3 tools/grid1_order_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_order_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_order_d3d11_smoke.exe --check
```

## Fractional tracks and gutters

Stage 5.12.3.1 resolves `fr` tracks during baking. Fixed lengths and percentages consume space first, followed by gutters. Remaining space is distributed by positive Q8 flex factors. FLEX records retain kind 5 and receive their resolved Q4 sizes, so matched loading performs no CSS parsing or fraction calculation.

`gap` uses `row-gap column-gap` order. Row/column longhands use the same bounded dimension parser. Origins include a gap after each non-final track, and item area sizes include gaps inside a span. Fully automatic cursor behavior from the placement stages is unchanged.

Case `001289_css3_grid_fraction` has a **7,808-byte** package with 34 sections, three containers, fourteen tracks, ten items, ten commands/batches/draw calls, and FNV-1a `0x09F80566`. Reference RGBA is `0xA649C67D`. Brave confirms **13 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism and two negative manifests are covered. Preceding packages remain byte-exact.

Run:

```bat
py -3 tools/grid1_fraction_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_fraction_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_fraction_d3d11_smoke.exe --check
```

## Repeat and minmax

Stage 5.12.3.2 expands fixed-count `repeat(...)` during baking without an AST or recursive tree walk. Expanded records use `ATHENA_CSS3_GRID_TRACK_REPEAT` (`0x20`). `minmax(...)` stores a parallel bounded minimum track in scratch, marks the main record with `ATHENA_CSS3_GRID_TRACK_MINMAX` (`0x10`), and serializes the resolved main size. Combined flags are `0x30`.

Non-flex minimum contributions clamp their tracks before free-space distribution. Flex tracks receive the remaining space and then apply their minimum, preserving the expected `fr` distribution while honoring fixed minima. Expanded source lengths are used after repeat substitution so no token is truncated.

Case `001290_css3_grid_repeat_minmax` has a **9,216-byte** package with 34 sections, three containers, fifteen tracks, thirteen items, thirteen commands/batches/draw calls, and FNV-1a `0x58CD0595`. Reference RGBA is `0x378D67D3`. Brave confirms **16 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism and two negative manifests are covered. Preceding packages remain byte-exact.

Run:

```bat
py -3 tools/grid1_repeat_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_repeat_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_repeat_d3d11_smoke.exe --check
```

## Intrinsic tracks and content contributions

Stage 5.12.3.3 resolves `auto`, `min-content`, and `max-content` during baking. Append-only `ATHENA_CSS3_GRID_TRACK_MIN_CONTENT` (6) and `ATHENA_CSS3_GRID_TRACK_MAX_CONTENT` (7) extend the existing kind byte without changing record strides or section IDs. AUTO, FLEX, and intrinsic kinds retain their source behavior while storing resolved nonnegative Q4 sizes. Matched loading performs no intrinsic text measurement.

The bounded profile measures single-span direct-text contributions through the existing linear text helpers. It resolves columns first, applies automatic item widths, reflows glyphs at those widths, and then measures row contributions. Fractional tracks with no explicit `minmax` minimum retain the min-content contribution of their text-bearing items. Implicit `grid-auto-columns` and `grid-auto-rows` use the same sizing path and retain the `IMPLICIT` flag. The full-em layout validator accepts the existing compact text metrics when feature 111 is present.

Case `001291_css3_grid_intrinsic` has a **30,848-byte** package with 37 sections, three containers, fourteen tracks, seven items, seven clips, eleven text runs, nineteen glyphs, eighteen commands, and twelve batches/draw calls. Package FNV-1a is `0x153E87A7`; reference RGBA is `0x9417FFC5`. Brave confirms **10 named DOMRects**, **19/19 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism and two negative manifests are covered. Preceding packages remain byte-exact.

Run:

```bat
py -3 tools/grid1_intrinsic_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_intrinsic_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_intrinsic_d3d11_smoke.exe --check
```

Spanned/nested intrinsic distribution and complete CSS Grid Level 1/WPT are subsequent work. Content/item/self alignment and automatic-track stretch are covered by `001292`.

## Content, item, and self alignment

Stage 5.12.4.1 adds computed `justify-content`, `align-content`, `justify-items`, `align-items`, `justify-self`, and `align-self`. Optional section 122 stores 10-byte container records and section 123 stores 8-byte item records. C99 indexed and lookup APIs validate modes, ownership, declaration IDs, strides, counts, and disabled builds. Sections are emitted only when an alignment declaration is present, preserving every earlier package byte-for-byte.

The baker resolves content distribution after track sizing. Normal/stretch distributes positive remaining space equally over AUTO tracks and serializes their stretched Q4 sizes. Start/end/center, flex aliases, and `space-between`/`space-around`/`space-evenly` adjust group origins and gutters. Item/self alignment then resolves automatic self values through the container, stretches automatic dimensions by default, and positions start/end/center within each grid area. No parsing or alignment calculation is required during matched loading.

Case `001292_css3_grid_alignment` has a **33,216-byte** package with 39 sections, five containers, 21 tracks, eleven items, eleven clips, two text runs, three glyphs, thirteen commands, and thirteen batches/draw calls. Package FNV-1a is `0x7B32B1BB`; reference RGBA is `0x52710745`. Brave confirms **16 named DOMRects**, **3/3 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism, malformed records, compile-disabled lookups, and two negative manifests are covered. Automatic columns resolve to 72px and 88px, and both automatic rows resolve to 40px.

Run:

```bat
py -3 tools/grid1_alignment_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_alignment_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_alignment_d3d11_smoke.exe --check
```

Automatic margins are covered by `001293`; baseline alignment, writing-mode-aware logical alignment, and complete CSS Grid Level 1/WPT are subsequent work.

## Automatic margins

Stage 5.12.4.2 resolves inline and block automatic margins during baking and stores used values in the existing 72-byte layout boxes. Single margins consume positive free space, opposing margins split it equally, and negative free space produces zero automatic margins. Automatic margins take precedence over self alignment and disable stretch on their axis, so an empty auto-width item uses its zero intrinsic width before its margins are resolved.

Case `001293_css3_grid_auto_margins` covers single/paired margins, a two-column span, `margin-right:auto` with `justify-self:center`, stretch suppression, and negative free space. Its **10,112-byte** package has 36 sections, four containers, fourteen tracks, ten items, nine clips/commands/batches/draw calls, FNV-1a `0x134E0F13`, and reference RGBA `0x6310CDC5`. Brave confirms **14 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism and two negative manifests are covered; earlier packages remain byte-exact.

Run:

```bat
py -3 tools/grid1_auto_margins_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_auto_margins_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_auto_margins_d3d11_smoke.exe --check
```

First/last baseline sets are covered by `001294`; writing-mode-aware logical alignment is subsequent work.

## Baseline alignment

Stage 5.12.4.3.1 adds first/last baseline sets through alignment values 15 and 16. Items in each row share the maximum corresponding baseline. The baker grows the row to contain the shifted group, applies ordinary AUTO stretching afterward, and places last-baseline groups at the end of the stretched track. Existing record strides and two-read loading are unchanged.

Case `001294_css3_grid_baselines` uses a 25px first-baseline group and a 41px last-baseline group inside a 100px AUTO row. Its **29,696-byte** package has 39 sections, two containers, eight tracks, six items, eight glyphs, fourteen commands, twelve batches/draw calls, FNV-1a `0x7E5D1F54`, and reference RGBA `0x1B3A0CE5`. Brave confirms **8 named DOMRects**, **8/8 glyph positions**, and **0 differing pixels / 307,200**. Last-baseline items start at Y=59, 83, and 75; the two-line item has glyphs at Y=59 and 79. D3D11/reference parity is byte-exact, and repeated/reversed/CRLF bakes are deterministic.

Run:

```bat
py -3 tools/grid1_baselines_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_baselines_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_baselines_d3d11_smoke.exe --check
```

Writing-mode-aware logical alignment is covered by `001295`; inline-axis baseline and vertical text intrinsic measurement are covered by `001298`.

## Writing modes

Stage 5.12.4.3.2 adds RTL inline direction, vertical-lr, vertical-rl, and logical self start/end for explicit-size items. Track origins support reversed inline and block directions. Grid resolves vertical physical axes directly and suppresses the generic Writing Modes transform for its subtree, avoiding a second coordinate swap. Binary records retain their existing strides and loading remains two-read.

Case `001295_css3_grid_writing_modes` has a **7,424-byte** package with 37 sections, three containers, eleven tracks, six items, six clips/commands/batches/draw calls, FNV-1a `0xFEA7B2ED`, and reference RGBA `0x194525A5`. Brave confirms **9 named DOMRects** and **0 differing pixels / 307,200**. RTL X positions are 92/50; vertical-lr positions are (240,0)/(322,44); vertical-rl positions are (572,0)/(490,44). D3D11/reference parity is byte-exact, and repeated/reversed/CRLF bakes are deterministic.

Run:

```bat
py -3 tools/grid1_writing_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_writing_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_writing_d3d11_smoke.exe --check
```

Vertical text intrinsic measurement and inline-axis baseline are covered by `001298`. Nested acceptance is covered by `001296`.

## Integrated acceptance

Stage 5.12.5.1 combines nested Grid layout, explicit nested track contributions, min-content/AUTO tracks, repeated fractional minmax, spanning, auto margins, and order-modified overlap. Explicit dimensions now take precedence over intrinsic text contributions when a nested grid item sizes an outer track. This fixes serialized AUTO tracks without changing earlier packages.

Case `001296_css3_grid_acceptance` has a **28,544-byte** package with 39 sections, two containers, eight tracks, five items, four clips, four text runs, six glyphs, eight commands, and six batches/draw calls. Package FNV-1a is `0x241D37DE`; reference RGBA is `0xFCA13005`. Brave confirms **6 named DOMRects**, **6/6 glyph positions**, outer tracks `158px 158px / 80px 40px`, inner tracks `32px 126px / 48px 32px`, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact, and repeated/reversed/CRLF bakes are deterministic.

Run:

```bat
py -3 tools/grid1_acceptance_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_acceptance_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_acceptance_d3d11_smoke.exe --check
```

Upstream explicit-grid acceptance is covered by `001297`; vertical text intrinsic measurement and inline-axis baseline are covered by `001298`. Complete Grid is subsequent work.

## Upstream inventory and auto-height flow

Stage 5.12.5.2 executes pinned WPT `explicit-grid-size-001.html` at revision `4ad746aa56904f76f7ae069c404c66de1e30564d`. The inventory records two supported inputs and zero pending or excluded inputs, with `.url` provenance sidecars. The localized document moves the inline style unchanged into the shared source pipeline and assigns deterministic IDs without modifying the upstream source.

Area dimensions define explicit grid tracks when template lists are absent. Default grids create one implicit track per axis; mixed template/area grids preserve declared tracks and derive the rest with AUTO sizing. Resolved auto heights shift subsequent flow siblings, eliminating zero-height overlap. The upstream `pink` keyword is supported as `0xFFC0CBFF`.

Case `001297_css3_grid_upstream` has a **48,128-byte** package with 37 sections, eleven containers, 34 tracks, 27 items, 38 commands/batches, 36 visible draw calls, FNV-1a `0x3C847B4A`, and reference RGBA `0x2D42C585`. All **27 upstream offset/size checks** and all eleven track lists match. Brave confirms **0 differing pixels / 307,200**, and D3D11/reference parity is byte-exact. Repeated/reversed/CRLF determinism and two negative manifests are covered.

Run:

```bat
py -3 tools/grid1_upstream_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_upstream_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_upstream_d3d11_smoke.exe --check
```

Vertical text intrinsic measurement and inline-axis baseline are covered by `001298`; complete CSS Grid/WPT is subsequent work.

## Vertical intrinsic sizing and baseline groups

Stage 5.12.5.3 adds `grid-auto-flow: column` through container flag `ATHENA_CSS3_GRID_CONTAINER_FLOW_COLUMN` (`0x10`) without changing the 12-byte record. Automatic placement scans column-major cells and appends implicit columns. Writing-aware intrinsic measurement maps each item's logical inline/block contribution to physical axes and applies the corresponding border and padding adjustments.

Vertical first/last baseline groups follow CSS Align compatibility rules: equal flow/preference or opposite flow/opposite preference can share a group. Group extents include border dimensions and physical margins; fallback alignment places the shared baseline at the corresponding physical start or end. The baker serializes final track sizes, item rectangles, and vertical glyph coordinates. A vertical Grid subtree receives one post-layout text transform and is excluded from the generic Writing Modes transform.

Case `001298_css3_grid_vertical_baseline` has a **31,936-byte** package with 41 sections, one container, seven tracks, six items, twelve text runs, 60 glyphs, nineteen commands, thirteen batches, and eleven visible draw calls. Package FNV-1a is `0xC2506FA8`; reference RGBA is `0xEA490625`. Brave confirms **7 named DOMRects**, **60/60 glyph positions**, and **0 differing pixels / 307,200** for transparent-glyph backgrounds and the border. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes and two negative manifests pass. Visible font raster parity and complete CSS Grid/WPT remain subsequent work.

Run:

```bat
py -3 tools/grid1_vertical_baseline_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_vertical_baseline_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_vertical_baseline_d3d11_smoke.exe --check
```
