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

The core package has **35,520 bytes**, 32 sections, 34 records, and FNV-1a `0xF34689DD`. The pixel package has **24,192 bytes**, 32 sections, 15 records, 45 commands/batches/draw calls, and FNV-1a `0xBAB95CAA`. Reference RGBA FNV-1a is `0x272DD595`. Both load in two sequential reads.

Brave 159.1.101.68 confirms **34 core computed profiles**, **15 pixel computed profiles**, and **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA and statistics match exactly. The accepted global ceiling remains 0.1%, while this fixture requires zero differences.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Two negative manifests are rejected. Compile/runtime switches and malformed records are exercised.

Run:

```bat
py -3 tools/flexbox1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flexbox_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_flexbox_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_flexbox_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flexbox_d3d11_smoke.exe --check
```

The registry links only `display`, `flex-direction`, `flex-wrap`, `justify-content`, `align-items`, and `align-content` for CSS Flexbox Level 1 to this evidence. Broader CSS Align cases remain `IMPLEMENTING` until their own profiles are covered.
