# CSS Inline Level 3

The normative reference is [CSS Inline Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-inline-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 101 and `ATHENA_INLINE3_ENABLED` default to enabled. `athena_feature_extension_t` independently controls runtime availability. Compile-off lookup and metric resolution return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects section 100.

Section 100 version 1 contains 16-byte `athena_css3_inline_t` records:

- node and declaration indices;
- Q4 line height and Q8 unitless number;
- packed line-fit and text-box edge metrics;
- line-height kind, text-box trim, inline-sizing and baseline-source bit flags;
- bounded Q4 initial-letter size, integer sink, alignment flags and a zeroed reserved field.

Records are strictly sorted by node and validated before binary lookup. `athena_css3_inline_metrics` computes preferred line height and selected content edges in a caller-provided font-metric profile. Existing CSS1 vertical-align records preserve baseline shifts.

## Cascade and layout

The parser handles normal, unitless, length and percentage line-height forms; line-fit and text-box edge pairs; trim shorthands and longhands; inline-sizing; baseline-source; vertical-align first/last prefixes and suffixes; and initial-letter size, sink, drop/raise and alignment. Inherited fields follow the specification. Invalid or duplicate components leave the previous computed value unchanged.

Inline trim and stretch adjust box edges without moving text. Initial-letter creates a separate enlarged first run with independent advance and sink-aware line metrics. The implementation is deliberately bounded: full initial-letter float/fragmentation, multi-line baseline selection, general font shaping and complete Inline 3 are not claimed.

## Verified evidence

Case `001247_css3_inline` contains 36 records, 37 commands and one batch/draw call. Its 14,592-byte package has 26 sections and FNV-1a `0xE1F5BF8F`; RGBA FNV-1a is `0x6AD2C3C5`. C99 tests validate records, metric resolution, legacy vertical-align, trim/stretch geometry, initial run font sizes/positions, malformed records, runtime-off and compile-off behavior, actual pixels and two sequential reads.

Two static upstream inputs, `baseline-source-inline-box.html` and `br-line-height.html`, execute with their reference documents. Their actual/reference RGBA pairs have zero differing bytes. Upstream package hashes are `0x192FF511`, `0xF3520D86`, `0xB098A4C8` and `0x0F3645D4`. Ahem CSS and font bytes remain embedded resources; no `@font-face` shaping claim is made.

The recursive `css/css-inline` inventory classifies **487 files = 2 supported / 210 pending / 275 excluded**, tree `1fa7be9a63c5565dedda68e99c9c93db63b2ef02`, inventory FNV-1a `0x676C1995`.

## Brave per-pixel gate

The pixel fixture uses transparent text and solid backgrounds so the comparison tests layout rather than platform font rasterization. It covers line-height, initial-letter span, text trim and vertical shift. Package FNV-1a is `0xBFC7A4F9`; RGBA FNV-1a is `0xA726AEC5`.

Brave 159.1.101.68 at 640×480 and DPR 1 produces **90 differing pixels out of 307,200**, ratio **0.00029296875 (0.0293%)**. The required gate is `differing_pixels * 1000 <= total_pixels` (0.1%), so it passes. The target remains zero; these 90 pixels are explicit font-metric differences, not a hidden exemption.

Computed comparisons confirm 12 line-height values, four baseline-source values, ten initial-letter values, four trim values and three inherited text-edge values. This Brave version ignores line-fit-edge, inline-sizing and initial-letter-align; its `ex`/`cap` edge keywords and vertical-align first/last shorthand also have documented support deltas. Unsupported features do not receive browser-conformance claims.

## Validation

```bat
py -3 tools/inline3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_inline_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_inline_pixel_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_inline_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_inline" --output-on-failure
```

The generator checks deterministic repeated bakes, invalid manifests, records and feature bits, physical preorder, static upstream inputs, zero-diff upstream rasters, complete inventory, computed Brave values and the per-pixel threshold.
