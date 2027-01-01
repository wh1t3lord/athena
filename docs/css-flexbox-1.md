# CSS Flexible Box Layout Level 1

Stage 5.11.1 implements the container property and bounded definite-size layout profile from [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/). It does not declare complete Flexbox conformance.

## Compile/runtime contract

Feature 110 and `ATHENA_FLEXBOX1_ENABLED` default to enabled. The feature has an independent extension-config bit and `flexbox1` baker directive. Compile-disabled C99 queries return `ATHENA_STATUS_NOT_COMPILED`; runtime-disabled queries return `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

The directive requires the CSS Level 3 manifest profile. Duplicate directives and other CSS profiles are rejected. Flexbox also enables display parsing for `flex` and `inline-flex`; existing Display3 records retain their established IDs and layout.

## Binary records

Optional section 117 stores sorted 12-byte `athena_css3_flex_container_t` records:

- preorder node and display declaration indices;
- block/inline display mode;
- direction, wrapping, justification, item alignment, and content alignment bytes;
- inline and display CSS-wide flags plus a reserved byte.

`athena_css3_flex_container_at` performs indexed access. `athena_css3_flex_container` performs binary lookup by node. Validation covers ranges, inline/display agreement, mutually exclusive CSS-wide flags, unique sorted nodes, declarations, reserved data, section version, and stride. Flex-line item counters use 16-bit indices. No pointer fixup or record allocation occurs during lookup.

The five container properties use append-only internal property IDs 244–248. Existing property IDs, package section IDs, record strides, and the four-word legacy header feature arrays are unchanged. Logical packages include an empty section 117 to exercise optional-section forward compatibility.

## Bounded layout profile

The baker computes container values through the existing cascade, including `normal`, `inherit`, `initial`, `unset`, source order, importance, and invalid-value rejection. Chromium's computed `normal`, `flow-start`, and `flow-end` values are normalized to effective Flexbox values in executable comparisons.

The current layout profile supports:

- block and inline flex containers with definite dimensions;
- `row`, `row-reverse`, `column`, and `column-reverse`;
- `nowrap`, `wrap`, and `wrap-reverse` line formation using existing item main sizes;
- `flex-start`, `flex-end`, `center`, `space-between`, `space-around`, and `space-evenly` justification;
- `stretch`, `flex-start`, `flex-end`, `center`, and empty-block/first-run baseline item alignment;
- all seven corresponding content distribution values on wrapping containers;
- automatic cross-size stretch and nested containers in reverse preorder.

Two linear passes determine lines and then place their items. Existing subtree ranges relocate boxes, text runs, glyphs, and list-image positions without recursive traversal or a parallel DOM. The binary package already contains the resulting geometry; matched loading performs no flex algorithm.

This stage leaves flex grow/shrink/basis, `order`, `align-self`, `flex`/`flex-flow`, intrinsic automatic container sizing, min/max flex resolution, general margin/border/padding interactions, and general writing-mode/RTL flex layout for subsequent numbered stages.

## Pixel snapping

Serialized boxes and paint commands preserve CSS floating-point geometry. Reference and D3D11 rendering use a section-117 lookup for direct flex-item rectangles and snap both rectangle edges to the nearest device-pixel boundary after zoom. This follows the observed Brave solid-background coverage for fractional flex positions while leaving package geometry and validation intact. The scoped proof covers solid rectangles; general antialiasing and font raster parity are separate work.

## Executable evidence

Case `001266_css3_flexbox` contains four C99 tests: core records/API, compile-disabled behavior, reference geometry/RGBA, and D3D11 parity.

The core package has **37,056 bytes**, 33 sections, 34 records, and FNV-1a `0x95BEBB32`. The pixel package has **25,024 bytes**, 33 sections, 15 records, 45 commands/batches/draw calls, and FNV-1a `0x9B0D346C`. Reference RGBA FNV-1a is `0x272DD595`. Both load in two sequential reads.

Brave 159.1.101.68 confirms **34 core computed profiles**, **15 pixel computed profiles**, and **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA and statistics match exactly. The accepted global ceiling remains 0.1%, while this fixture requires zero differences.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Two negative manifests are rejected. Compile/runtime switches and malformed records are exercised.

Run:

```bat
py -3 tools/flexbox1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flexbox_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_flexbox_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_flexbox_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flexbox_d3d11_smoke.exe --check
```

The registry links only `display`, `flex-direction`, `flex-wrap`, `justify-content`, `align-items`, and `align-content` for CSS Flexbox Level 1 to this evidence. Broader CSS Align cases remain `IMPLEMENTING` until their own profiles are covered.


## Flex items and main-axis sizing

Stage 5.11.2 adds optional section 118 with sorted 18-byte `athena_css3_flex_item_t` records. Each record stores preorder node and declaration indices, signed order, Q8 grow/shrink factors, Q4 basis length and percentage, align-self, basis kind, and shorthand/CSS-wide flags. `athena_css3_flex_item_at` and `athena_css3_flex_item` provide allocation-free indexed and binary lookup. Feature 110 controls both item and container APIs.

The item profile covers `order`, `align-self`, `flex-grow`, `flex-shrink`, `flex-basis`, `flex`, and `flex-flow`. Numeric-only flex shorthands use a canonical `0%` basis; an explicitly supplied unitless zero basis remains `0px`. Basis supports automatic/content, min-content/max-content, length, percentage, and mixed calc components. Existing Display3 order and Sizing3 min/max records are reused without changing their IDs or layouts.

A reusable bounded vector holds order-modified item indices. Stable sorting preserves preorder for equal order values. The paint builder uses the same item order in its existing stable command sort, with positioned z-index declarations taking their existing priority.

Flexible layout follows the pinned specification algorithm:

1. Form lines using clamped hypothetical main sizes.
2. Select grow or shrink once from the initial hypothetical sum.
3. Initialize target sizes to flex base sizes and freeze inflexible items at their clamped hypothetical sizes.
4. Calculate remaining free space from frozen target sizes and unfrozen flex base sizes.
5. Distribute free space by grow factors or scaled shrink factors.
6. Clamp targets, sum signed violations, and freeze only min violations for a positive total or max violations for a negative total. Zero total freezes all items.

The executable freeze fixture resolves to **60/120/120**, and the max fixture to **80/220**. Weighted shrink produces `66.6667/33.3333/0`, while equal shrink produces one third per item.

Case `001267_css3_flex_items` has a **17,728-byte** core package with 33 sections, 37 item records, and FNV-1a `0x241554B2`. Its **25,728-byte** pixel package has 33 sections, 40 item records, 39 visible commands/batches/draw calls, and FNV-1a `0x76C16717`. Reference RGBA FNV-1a is `0xA39F41A5`. Brave 159.1.101.68 confirms **37 item computed profiles**, **5 flex-flow profiles**, and all three freeze rectangles, with **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics are byte-identical.

Clip validation accepts both the stored `right - x` extent and an exact matching right/bottom edge, avoiding false rejection of either floating-point representation at fractional positions. Arbitrary malformed extents remain rejected.

Run:

```bat
py -3 tools/flexbox1_items_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_items_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_flex_items_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_flex_items_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_items_d3d11_smoke.exe --check
```

Intrinsic automatic container sizing, general margin/border/padding interactions, and general writing-mode/RTL flex layout remain stage 5.11.3 work. Complete Flexbox Level 1 and full WPT are not claimed.


## Text-free intrinsic sizing and box model

Stage 5.11.3.1 adds intrinsic auto sizing without changing the binary schema. Empty and nested auto items derive content sizes from existing linear child boxes. Whitespace-only text records with no glyphs do not force a text-layout fallback; stage 5.11.3.2 adds bounded Ahem text advances.

Inline and absolutely positioned shrink-to-fit uses the main-axis sum. Auto cross size is computed from actual flex-line cross sizes. Column auto height uses line main sizes. Row wrapping uses the sum of line cross sizes, while an unconstrained column wrap remains one line when its auto height permits all items.

Content-box basis adds padding and border exactly once; border-box basis keeps the specified outer size. Container content origin uses one border side, while inner/outer dimensions include both sides. Min/max clamps continue to use the existing Sizing3 records and total-violation freezing.

Case `001268_css3_flex_intrinsic` has a **22,400-byte** package with 34 sections, 11 containers, 24 items, and FNV-1a `0x1DE087FE`. Reference RGBA FNV-1a is `0x9139CE75`. Brave confirms all **23 named DOMRects**, including nested auto height **45px**, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, and two negative manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_intrinsic_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_intrinsic_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_intrinsic_d3d11_smoke.exe --check
```

General shaping and complete intrinsic min/max sizing remain subsequent work; writing-mode/RTL coverage is added by case `001269` below.


## Writing modes, RTL, and Ahem intrinsic text

Stage 5.11.3.2 composes Flexbox with the existing linear Writing Modes transform. Horizontal RTL reverses row main-start; vertical-lr and vertical-rl use the corresponding inline/block axes, with column-reverse following the block axis. Automatic dimensions and cross-axis stretching resolve the physical CSS declarations after the logical-axis transform, so a vertical item with definite inline size and automatic block size stretches in the physical cross axis.

The bounded Ahem profile uses full-em advances for item/container sizing and preserves Q4 run advances in the existing layout records. The layout loader accepts these advances only when feature 110 appears in either the required or optional versioned feature bitmap. Baseline alignment uses the baked glyph runs; the 10px/20px fixture places its items at Y=8/0. A vertical two-glyph fixture keeps its unbroken word on one inline line and records vertical/sideways flags without a soft break.

Case `001269_css3_flex_writing` has a **45,696-byte** package with 35 sections, 13 containers, 33 items, nine text runs, 20 glyphs, 42 commands/batches/draw calls, and FNV-1a `0x406FE355`. Reference RGBA FNV-1a is `0x6C285765`. Brave 159.1.101.68 confirms all **46 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, two negative manifests are rejected, and a feature-bitmap negative check rejects unowned text advances.

Run:

```bat
py -3 tools/flexbox1_writing_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_writing_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_writing_d3d11_smoke.exe --check
```

General shaping, complete intrinsic min/max-content sizing, full Flexbox Level 1, and full WPT are not claimed.


## Automatic minimum size and word reflow

Stage 5.11.3.3.1 adds a bounded scratch vector of automatic minimum content targets. Missing Sizing3 records retain the default `min-width:auto`/`min-height:auto` behavior; explicit lengths disable the automatic mode. The content minimum respects specified size suggestions and existing maximum clamps, and participates in every hypothetical-size and flexible-resolution clamp.

Ahem max/min-content uses full-em advances across all runs of an item. Whole words are treated as unbreakable even when the initial block layout wrapped individual glyphs. After the final flex size and position are known, the bounded linear reflow places unbroken words on one line and wraps breakable text at whitespace. `AB CD` therefore occupies two lines at 40px, while `ABCDE` stays on one line at its automatic 80px minimum.

Case `001270_css3_flex_min_size` has a **34,880-byte** package with 34 sections, nine containers, ten items, ten text runs, 40 glyphs, 20 commands, and 18 batches/draw calls. Package FNV-1a is `0xB91D61CD`, RGBA FNV-1a is `0xE0B16FB5`. Brave confirms **19 named DOMRects**, **40/40 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. The writing fixture retains the same RGBA and receives package identity `0x406FE355` after correcting its vertical unbroken-word reflow.

Run:

```bat
py -3 tools/flexbox1_min_size_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_min_size_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_min_size_d3d11_smoke.exe --check
```

Scroll-container automatic minima, anonymous items, vertical auto margins, general shaping, and complete Flexbox remain subsequent work.


## Auto margins and intrinsic percentage/calc basis

Stage 5.11.3.3.2 adds auto-margin lookup from the existing section 97 side masks. Normal-flow resolved auto margins are treated as zero throughout flex base, line formation, free-space, and clamp calculations. Each main-axis auto slot receives an equal share of positive remaining free space before justification. Cross-axis auto margins use the available line cross space instead of normal item alignment. Negative free space produces zero auto margins, and reverse placement uses the corresponding physical start/end sides.

The inline intrinsic container retains its max-content main size while percentage and calc basis resolve against that size. This produces a 10px `25%` item and a 30px `calc(20px + 25%)` item in 40px containers.

Case `001271_css3_flex_margins` has a **12,544-byte** package with 33 sections, 11 containers, 12 items, 12 commands/batches/draw calls, and FNV-1a `0x441AFCDF`. Reference RGBA FNV-1a is `0x2A7F77C5`. Brave confirms **23 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both negative manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_margins_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_margins_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_margins_d3d11_smoke.exe --check
```

Vertical auto margins are covered below; anonymous items, baseline sets, scroll-container automatic minima, general shaping, and complete Flexbox remain subsequent work.


## Vertical auto margins

Stage 5.11.3.3.2.2 maps physical margin bits to logical axes before auto-slot distribution. Vertical-lr/vertical-rl select the block start; `direction` selects the inline start; flex reverse and wrap-reverse select the corresponding main/cross end. The existing section 97 records and Writing Modes transform produce the final physical boxes without another layout tree.

Case `001272_css3_flex_vertical_margins` has a **10,112-byte** package with 34 sections, eight containers/items, eight commands/batches/draw calls, and FNV-1a `0xEB3C9D7F`. Reference RGBA is `0xD41B8BC5`. Brave confirms **16 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_vertical_margins_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_vertical_margins_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_vertical_margins_d3d11_smoke.exe --check
```

Anonymous direct-text items are covered below; baseline sets, scroll-container automatic minima, general inline-sequence wrapping, shaping, and complete Flexbox remain subsequent work.


## Anonymous text flex items

Stage 5.11.3.3.2.2.2 creates bake-time scratch boxes for nonempty direct text nodes. The bounded vector has 16-bit indices and binary lookup; anonymous boxes participate in intrinsic basis, min/max clamps, line formation, baseline, and final placement. They do not become DOM nodes, serialized layout boxes, or section 118 records. Final target coordinates are written to scratch before the existing linear text reflow.

Case `001273_css3_flex_anonymous` has a **29,120-byte** package with 34 sections, four containers, four element records, six anonymous items, seven text runs, 15 glyphs, 11 commands, 10 batches/draw calls, and FNV-1a `0x57B08503`. Reference RGBA is `0xB65008C5`. Brave confirms **8 named DOMRects**, **15/15 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_anonymous_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_anonymous_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_anonymous_d3d11_smoke.exe --check
```

General inline-sequence wrapping, scroll-container automatic minima, shaping, and complete Flexbox remain subsequent work.


## First and last baseline sets

Stage 5.11.3.3.3 adds `first baseline` and `last baseline` using bit `0x10` in existing container/item records. The alignment value remains `baseline`; old packages retain their meaning. First-baseline groups use the first text run. Last-baseline groups use the last nonempty run, the line bottom, and maximum descent. Independent groups support `align-self` overrides and inherited automatic alignment.

Auto cross height is computed from text line records, so two 10px lines occupy 20px. Relocation now follows DOM subtree ranges: a trailing empty `<br>` no longer excludes the following text run from translation.

Case `001274_css3_flex_baselines` has a **32,896-byte** package with 36 sections, five containers, ten items, 13 glyphs, 22 commands, 18 batches/draw calls, and FNV-1a `0xA0178CC7`. Reference RGBA is `0x470D24C5`. Brave confirms **15 named DOMRects**, **13/13 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_baselines_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_baselines_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_baselines_d3d11_smoke.exe --check
```

General inline-sequence wrapping, scroll-container automatic minima, shaping, and complete Flexbox remain subsequent work.


## Static-position rectangles

Stage 5.11.3.4 excludes absolute and fixed children from flex line formation and section 118. For an absolute child whose containing block is the flex container, automatic main-axis offsets use `justify-content`; automatic cross-axis offsets use `align-items`. Single-item space-around centers, reverse uses the corresponding main-start, and specified insets are preserved. Fixed children are not aligned by the flex container.

Case `001275_css3_flex_static_position` has an **8,448-byte** package with 33 sections, seven containers, one actual flex item, 14 out-of-flow boxes, eight commands/batches/draw calls, and FNV-1a `0x58B0A501`. Reference RGBA is `0x586A24E5`. Brave confirms **15 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_static_position_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_static_position_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_static_position_d3d11_smoke.exe --check
```

Vertical static positioning is covered below; general inline-sequence wrapping, shaping, and complete Flexbox remain subsequent work.


## Scroll-container automatic minimum

Stage 5.11.3.5 resolves the automatic minimum to zero when either physical overflow axis is hidden, scroll, or auto. A single hidden axis computes the other axis to auto, so axis-specific declarations are covered without relying on the shorthand. Visible and clip retain the content-based minimum. The same rule applies to the column main axis.

The paint builder preserves strictly ordered clip lookup when a solid background follows precomputed overflow clips: an existing clip is reused instead of appending a duplicate or out-of-order record. The fixture exercises this path through the real package loader and both renderers.

Case `001276_css3_flex_scroll_min` has a **34,432-byte** package with 37 sections, nine containers/items, 26 overflow records, eight ordered clips, 11 text runs, 39 glyphs, 13 commands, 11 batches, four draw calls, and FNV-1a `0x3FB16F4D`. Reference RGBA is `0xBB21DBC5`. Brave confirms **18 named DOMRects**, **39/39 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_scroll_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_scroll_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_scroll_d3d11_smoke.exe --check
```

Complete intrinsic min/max-content contributions, general inline-sequence wrapping, shaping, full Flexbox Level 1, and full WPT remain subsequent work.


## Min/max-content flex basis

Stage 5.11.3.6 adds `min-content` and `max-content` as append-only basis kinds 5 and 6 in the existing 18-byte item record. Numeric Q4 fields remain zero and old package records retain their meaning. C99 validation accepts the new kinds and rejects nonzero numeric fields for them.

Min-content uses the longest unbreakable word. Max-content measures the unwrapped DOM text node instead of selecting the widest already soft-wrapped run. A scoped reflow for these two basis kinds updates final glyph positions after flex sizing while preserving the existing CSS Text3 paths for other bases. Specified width does not replace either intrinsic basis; the usual shrink and explicit min/max clamps still apply.

Case `001277_css3_flex_content_basis` has a **34,304-byte** package with 37 sections, eight containers/items, eight ordered clips, 24 text runs, 40 glyphs, 32 commands, 16 batches/draw calls, and FNV-1a `0xC69B9368`. Reference RGBA is `0xFDB0AAC5`. Brave confirms **16 named DOMRects**, **40/40 glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_content_basis_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_content_basis_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_content_basis_d3d11_smoke.exe --check
```

Nested intrinsic contributions, general inline-sequence wrapping, shaping, full Flexbox Level 1, and full WPT remain subsequent work.


## Column intrinsic block size

Stage 5.11.3.7 covers min/max-content in column flex containers. With a stretched 40px inline size, `AB CD` occupies two 16px lines, so both intrinsic block sizes are 32px. Specified height does not replace either basis, and existing Sizing3 records still supply explicit min/max clamps.

The intrinsic text helpers now measure block extent from the first run top to the last run bottom. Runs sharing a line, including a standalone whitespace run, no longer add independent line heights. This fixes the previous 48px result while leaving the general cross-size and baseline helpers unchanged.

Case `001278_css3_flex_column_content` has a **32,064-byte** package with 37 sections, six containers/items, six ordered clips, 18 text runs, 30 glyphs, 24 commands, 12 batches/draw calls, and FNV-1a `0x26349C5B`. Reference RGBA is `0xA1156A85`. Brave confirms **12 named DOMRects**, **30/30 glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_column_content_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_column_content_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_column_content_d3d11_smoke.exe --check
```

Deep inline sequences are covered below; general vertical writing modes, general inline-sequence wrapping, shaping, full Flexbox Level 1, and full WPT remain subsequent work.


## Nested intrinsic contributions

Stage 5.11.3.8 measures direct text children through the existing sizing clamp, so padding and border contribute once and a nested maximum size limits the parent's contribution. Specified siblings retain their definite sizes. Column contributions sum the resulting child block sizes.

After flex placement, a bounded direct-child pass resizes auto boxes, reflows text, computes block extent, and positions following siblings. Parent direct-text reflow yields to this nested pass instead of overwriting child coordinates. Text commands also use a bounded ancestor lookup when their own clip is absent, keeping command and batch clip keys consistent with the loader.

Case `001279_css3_flex_nested_content` has a **35,520-byte** package with 38 sections, six containers/items, eight ordered clips, 19 text runs, 31 glyphs, 34 commands, 22 batches/draw calls, and FNV-1a `0x307A431A`. Reference RGBA is `0x3DB29285`. Brave confirms **21 named DOMRects**, **31/31 glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_nested_content_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_nested_content_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_nested_content_d3d11_smoke.exe --check
```

Deep inline sequences are covered below; general vertical writing modes, general inline-sequence wrapping, shaping, full Flexbox Level 1, and full WPT remain subsequent work.


## Mixed inline sequences

Stage 5.11.3.9 adds inline max-content summation for direct text and inline-block children, shrink-to-fit child widths, trailing-space contribution, baseline alignment, and bounded inline wrapping. The existing text reflow accepts an optional cursor and line height, so no second layout tree or persistent cache is created.

Trailing collapsed whitespace is excluded from the inline-block's own width but retained as inter-element spacing. Baseline adjustment applies only while the inline-block remains on the current line and is rolled back when a following sibling wraps.

`ATHENA_LAYOUT_INLINE_SEQUENCE` is an append-only `0x0100` layout flag. Background-only clips are suppressed for marked sequences when both overflow modes are visible, allowing a child to paint beyond the parent's bottom edge. Real overflow and position clips still apply.

Case `001280_css3_flex_inline_sequence` has a **35,904-byte** package with 38 sections, six containers/items, eight ordered clips, 24 text runs, 52 glyphs, 40 commands, 32 batches/draw calls, and FNV-1a `0xF9C11252`. Reference RGBA is `0xBD79BF85`. Brave confirms **20 named DOMRects**, **40/40 non-whitespace glyph positions**, and **0 differing pixels / 307,200**. Twelve whitespace records, including one zero-area collapsed record, are reviewed separately. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_inline_sequence_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_inline_sequence_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_inline_sequence_d3d11_smoke.exe --check
```

Deep nested inline sequences are covered below; general vertical writing modes, shaping, full Flexbox Level 1, and full WPT remain subsequent work.


## Vertical intrinsic sizing

Stage 5.11.3.10 covers min/max-content in vertical-lr and vertical-rl writing modes for row and column flex containers. Vertical rows produce 32px min-content and 80px max-content heights, while vertical columns stretch to 32px width. Existing item records and two-read loading are unchanged.

Vertical text is reflowed before the Writing Modes transform. The scoped vertical-rl correction is applied after that transform, because changing pre-transform X would alter final Y. This preserves exact physical glyph coordinates without a second layout tree.

Case `001281_css3_flex_vertical_intrinsic` has a **32,512-byte** package with 38 sections, six containers/items, six ordered clips, 18 text runs, 30 glyphs, 24 commands, 12 batches/draw calls, and FNV-1a `0x27857940`. Reference RGBA is `0x1D57BDC5`. Brave confirms **12 named DOMRects**, **30/30 glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_vertical_intrinsic_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_vertical_intrinsic_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_vertical_intrinsic_d3d11_smoke.exe --check
```

Nested vertical intrinsic contributions and deep inline sequences are covered below; vertical static positioning is covered above. Shaping, full Flexbox Level 1, and full WPT remain subsequent work.


## Vertical static-position children

Stage 5.11.3.11 resolves absolute static positions after the Writing Modes transform. Main-axis auto offsets use `justify-content`, cross-axis auto offsets use `align-items`, and physical insets retain their CSS meaning. Fixed children and specified insets remain outside flex line formation.

Case `001282_css3_flex_vertical_static` has a **7,808-byte** package with 35 sections, five containers, one actual flex item, six commands/batches/draw calls, and FNV-1a `0xD0156817`. Reference RGBA is `0xB564B3A5`. Brave confirms **11 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_vertical_static_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_vertical_static_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_vertical_static_d3d11_smoke.exe --check
```

Nested vertical intrinsic contributions and deep inline sequences are covered below; shaping, full Flexbox Level 1, and full WPT remain subsequent work.

## Deep inline interactions and bounded acceptance

Stage 5.11.3.12 measures nested inline sequences bottom-up over the existing preorder DOM range. Shrink-to-fit widths and auto heights include nested text, padding, border, and inter-element whitespace exactly once. Preorder placement then resolves nested cursors and baselines without recursion, a second layout tree, persistent caches, or new binary records.

The max-content item is 150px wide with a 70×22px padded outer inline-block. The min-content item is 38px wide, its outer box wraps to 38×38px, and the following sibling begins at Y=54. Nested vertical max/min-content items have 86px and 38px block sizes. Existing `001280` mixed-inline and `001281` vertical-intrinsic goldens remain byte-exact regression gates.

Case `001283_css3_flex_deep_inline` has a **34,176-byte** package with 39 sections, four containers/items, eight ordered clips, 16 text runs, 28 glyphs, 32 commands, 26 batches/draw calls, and FNV-1a `0x13DCA029`. Reference RGBA is `0xB06B3545`. Brave confirms **16 named DOMRects**, **20/20 non-whitespace glyph positions**, and **0 differing pixels / 307,200**. Eight whitespace records, including one collapsed record, are reviewed separately. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Run:

```bat
py -3 tools/flexbox1_deep_inline_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_deep_inline_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_deep_inline_d3d11_smoke.exe --check
```

This is acceptance evidence for the bounded deep-inline and nested-vertical profile. General writing-mode inline layout, shaping, full Flexbox Level 1, and full WPT remain subsequent work.
