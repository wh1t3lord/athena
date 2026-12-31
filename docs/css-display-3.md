# CSS Display Level 3

The normative reference is [CSS Display Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-display-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 100 and `ATHENA_DISPLAY3_ENABLED` default to enabled. `athena_feature_extension_t` independently controls runtime availability. Compile-off lookup returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects section 99.

The `display3` manifest directive requires the CSS3 manifest profile. Section 99 version 1 contains 12-byte `athena_css3_display_t` records:

- node and display declaration indices;
- outer display: block, inline, or run-in;
- inner display: flow, flow-root, table, flex, grid, or ruby;
- bit flags for list-item, none, contents, and internal display;
- visible, hidden, or collapse visibility;
- signed 16-bit order, internal display kind, and a zeroed reserved byte.

Records are strictly sorted by node and validated before binary lookup. Every element, including descendants of `display:none`, retains its computed record. Box generation and paint are separate decisions.

## Cascade and box behavior

The bounded keyword table accepts outer/inner combinations, list-item, legacy inline-block/table/flex/grid values, and all table/ruby internal keywords. Duplicate or incompatible components leave the previous computed value unchanged. `initial`, `inherit`, `unset`, priority, and `!important` use the existing cascade storage.

`none` suppresses the element subtree's boxes and paint. `contents` uses a transparent iterative frame: the element has no principal box, background, border, or geometry, while its children remain in flow with inherited styles. Visibility inherits by default; a descendant can override a hidden ancestor with `visible`. Paint uses binary lookup over the same records.

`order` accepts the complete signed 16-bit range. Out-of-range and fractional values do not modify the previous value. Flex/Grid order-dependent layout, Flex/Grid algorithms, run-in layout, ruby layout, contextual internal blockification, and the separate `display-or-not` property remain pending.

## Verified evidence

Case `001246_css3_display` contains 61 records, 82 commands, and 80 batches/draw calls. Its 23,744-byte package has 27 sections and FNV-1a `0x6FB2B23F`; RGBA FNV-1a is `0xC72996A5`. C99 tests validate all computed values, malformed records, runtime-off and compile-off behavior, box suppression, text visibility, actual pixels, and two sequential reads.

The unmodified WPT `display-contents-block-001.html` executes against `display-contents-pass-no-red-ref.html`. Their RGBA outputs have zero differing bytes. Package hashes are `0xECAD2386` and `0xE3152391`. The complete recursive `css/css-display` inventory classifies **444 files = 1 supported / 144 pending / 299 excluded**, tree `b3cab4e234da2228154a3c8ae3b0c124f4547d11`, inventory FNV-1a `0xEE20F81A`.

Brave 159.1.101.68 at 640×1600 and DPR 1 confirms 50 exact display values, 54/54 visibility values, and 52 exact order values. Four display deltas cover Chromium blockification of run-in and three out-of-context ruby internal values. Two order deltas are explicit signed-16-bit range decisions. Zero-box geometry matches for contents and none. Full-raster difference is 133,251 channel bytes; browser-identical layout and font rasterization are not claimed.

## Validation

```bat
py -3 tools/display3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_display_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_display_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_display" --output-on-failure
```

The generator checks deterministic repeated bakes, invalid manifests, physical preorder, records and feature bits, static upstream input, zero-diff reference raster, complete inventory, Brave computed values, and actual RGBA.
