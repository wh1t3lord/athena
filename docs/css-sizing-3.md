# CSS Sizing Level 3

The normative reference is [CSS Sizing Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-sizing-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 99 and `ATHENA_SIZING3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off lookup and resolution return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects section 98.

The `sizing3` manifest directive requires compiled CSS Syntax 3 and CSS Values 3 support for the offline baker. Loaded packages perform no parsing or calculation. Existing CSS2 sizing records and behavior are preserved.

Section 98 version 1 uses 30-byte `athena_css3_sizing_t` records:

- `uint16_t node_index`;
- six signed Q4 lengths: width, height, min-width, min-height, max-width, max-height;
- six signed Q4 percentages in the same order;
- `ATHENA_CSS3_BOX_SIZING_CONTENT_BOX` or `ATHENA_CSS3_BOX_SIZING_BORDER_BOX`;
- auto/none bit flags and a zeroed reserved field.

Records are strictly sorted by node and validated before binary lookup. `athena_css3_sizing_resolve` evaluates one preferred dimension and applies min/max with a final minimum pass. Undefined percentage bases use the explicit auto fallback. Negative computed components remain signed; used size is clamped to zero. Computed default border-radius records may carry the invalid-declaration sentinel, which is valid generated data.

## Bounded cascade and layout

The existing Box3 evaluator supplies a 64-record RPN buffer, 32 stack entries, and two independent components per value. Physical properties use existing priority slots 64/65 and 83–86. `box-sizing` uses append-only property ID 148. Invalid declarations do not partially update computed style.

Content-box adds padding and borders to the specified size. Border-box includes them and floors the content area at zero. Percentage width uses containing-block width. Percentage height uses containing-block content height, excluding the parent's borders and padding. The close-box path has a single Sizing3 resolver; legacy CSS2 clamping is not applied again.

## Verified evidence

Case `001245_css3_sizing` contains 32 records, 53 commands, and 44 batches/draw calls. Its 13,376-byte package has 26 sections and FNV-1a `0x19921134`; RGBA FNV-1a is `0x71F011A5`. C99 tests validate all records, used sizing, layout boxes, malformed records, runtime-disabled lookup, compile-disabled loading, actual pixels, and two sequential reads.

Two unmodified XHTML inputs exercise border-box and content-box 50% sizing with float and absolute-position behavior. Their actual and upstream-reference RGBA outputs have **zero differing bytes**. Actual package hashes are `0xD6F564F2` and `0x8D996370`; reference package hashes are `0x9786F288` and `0x8B0ADF99`.

The complete `css/css-sizing` inventory classifies **1,044 files = 2 supported / 831 pending / 211 excluded**, tree `08c07806c0c8d25afb741e4a9bc9a24670e9a86d`, inventory FNV-1a `0xC5469F6E`.

Brave 159.1.101.68 at 640×1000 and DPR 1 confirms all 17 `boxSizing` values and all 17 DOM rectangles. Full-raster difference is 9,136 channel bytes. Complete intrinsic/logical sizing, aspect ratio, complete fragmentation, full WPT, and browser-identical rasterization are not claimed.

## Validation

```bat
py -3 tools/sizing3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_sizing_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_sizing_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_sizing" --output-on-failure
```

The generator checks deterministic repeated bakes, invalid manifests, physical preorder, records and feature bits, upstream XHTML, zero-diff reference rasters, complete inventory, Brave `boxSizing` and DOM rectangles, and reference RGBA.
