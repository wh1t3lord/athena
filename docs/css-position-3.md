# CSS Positioned Layout Level 3

The normative reference is [CSS Positioned Layout Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-position-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 102 and `ATHENA_POSITION3_ENABLED` default to enabled. `athena_feature_extension_t` independently controls runtime availability. Compile-off lookup and resolvers return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects section 101.

Section 101 version 1 contains 28-byte `athena_css3_position_t` records: node/declaration/containing indices, position mode, auto/z-index flags, signed 16-bit z-index, four signed Q4 lengths, four signed Q4 percentages and a zeroed reserved field. Records are strictly sorted by node and validated before binary lookup.

The C99 API provides indexed/node lookup, physical inset resolution, and sticky offset resolution with explicit static position, box size, viewport and scroll values. Runtime data remains linear and caller-owned; no scroll manager or hidden cache is introduced.

## Cascade and layout

The parser handles static/relative/absolute/fixed/sticky, physical insets, the three inset shorthands, lengths, percentages, bounded mixed calc values, `auto`, global keywords and signed z-index. Independent declaration priorities and invalid-component suppression are preserved. Absolute records retain their containing node; fixed records use the viewport.

Relative and sticky offsets use the appropriate containing dimensions; a relative vertical percentage against an automatic containing height resolves to zero. Initial sticky layout uses its normal-flow position. Stacking order follows the validated signed z-index records. Values outside the signed 16-bit representation leave the previous declaration value intact.

The implementation does not claim a dynamic scroll manager, full sticky containment, general inline fragmentation, complete Position 3 or full browser equivalence.

## Executable evidence

Case `001248_css3_position` contains 17 records, 26 commands and 26 batches/draw calls. Its 8,704-byte package has 27 sections and FNV-1a `0xEC4C8825`; RGBA FNV-1a is `0x9A04F29D`. C99 tests cover records, containing nodes, inset/sticky resolvers, malformed data, geometry, stacking, actual pixels and two sequential reads. Compile-off and runtime-off behavior have independent checks.

The unchanged upstream `position-relative-inline-multiple-lines-001.html` executes against its reference with embedded Ahem resources. Actual/reference RGBA differs in zero bytes. Their package hashes are `0x89C4F7DA` and `0x5EBD1C1D`.

The recursive `css/css-position` inventory classifies **548 files = 1 supported / 305 pending / 242 excluded**, tree `ff2aa42ba44743473ecbb991fc353ccb0f34aadd`, inventory FNV-1a `0x3FB36351`. Pending inputs receive no PASS claim.

## Brave per-pixel gate

The 8,768-byte pixel package has 27 sections, FNV-1a `0x7F3CEA7A`; RGBA FNV-1a is `0x752F1D9D`. Transparent text and solid rectangles isolate positioning from font rasterization.

Brave 159.1.101.68 at 640×480 and DPR 1 produces **0 differing pixels out of 307,200**, with zero maximum channel delta. The required gate is `differing_pixels * 1000 <= total_pixels` (0.1%); this fixture exceeds neither the zero target nor the ceiling.

Computed checks cover ten position modes, six exact z-index values, eleven used-inset records and fourteen geometry records. Chromium returns used pixel values for selected `auto`/percentage inset properties. The out-of-int16 z-index suppression is explicitly counted separately.

## Validation

```bat
py -3 tools/position3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_position_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_position_pixel_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_position_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_position" --output-on-failure
```

The generator validates repeated bakes, rejected manifests, records and feature bits, physical preorder, the upstream reference raster, complete inventory, Brave computed values, PNG identity and the per-pixel threshold.
