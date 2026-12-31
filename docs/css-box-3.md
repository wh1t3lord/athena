# CSS Box Level 3

The normative reference is [CSS Box Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-box-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 98 and `ATHENA_BOX3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off lookup returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects section 97.

The `box3` manifest directive requires compiled CSS Syntax 3 and CSS Values 3 support for the offline baker. Loaded packages need neither parser nor evaluator. Existing CSS1 sections 50/51 and their binary behavior are unchanged.

Section 97 version 1 uses 20-byte `athena_css3_box_edges_t` records:

- `uint16_t node_index`;
- four signed Q4 absolute lengths in top/right/bottom/left order;
- four signed Q4 percentages, where 16 means 1%;
- `ATHENA_CSS3_BOX_MARGIN` or `ATHENA_CSS3_BOX_PADDING`;
- a four-bit auto-margin mask.

Records are strictly sorted by `(node, kind)`. C99 `athena_css3_box_at` and `athena_css3_box` validate the complete section before binary lookup. `athena_css3_box_side` resolves one side against containing-block width and clamps used padding to a non-negative value. Its auto result is zero because automatic distribution belongs to layout; the baked box already contains the resolved automatic position.

## Bounded calculation and cascade

The baker uses the existing CSS Values parser with a local 64-record RPN buffer and a 32-entry stack. Each stack item has only a float length, float percentage, and small kind. Addition and subtraction can produce a mixed length+percentage value. Multiplication/division preserve type rules, nested parentheses and precedence are bounded to 32 levels, and malformed expressions suppress the declaration without exceptions or dynamic allocation.

Simple negative padding is invalid. Computed calc components remain signed and used padding is clamped at resolution. Longhands require exactly one component value. Shorthands are parsed transactionally into stack arrays before the existing per-side cascade priorities are updated. `initial`, non-inherited `unset`, and explicit `inherit` retain the two-component representation.

The layout and binary lookup share the same Q4 inputs. Percentages use containing-block width, including vertical sides. This profile intentionally uses Q4 fixed point and half-font-size `ex`/`ch` metrics; browser font metrics and Chromium's finer geometry are not reproduced exactly.

## Verified evidence

Case `001244_css3_box` contains 41 records, 62 commands, and 42 batches/draw calls. Its 14,976-byte package has 25 sections and FNV-1a `0x1341D44F`; RGBA FNV-1a is `0x932FA245`. C99 tests validate every record, used side, malformed records, runtime-disabled lookup, compile-disabled loading, actual pixels, and two sequential reads.

Two unmodified WPT sources provide 8 margin and 13 padding computed vectors. The evidence generator extracts their declarations and expected resolved values into static HTML/CSS, then performs deterministic repeated bakes and independent C99 assertions. The JavaScript harness is not executed and is not counted as such. Package hashes are `0x045E9337` and `0x7F8C13D6`.

The complete `css/css-box` inventory classifies **106 files = 2 supported / 30 pending / 74 excluded**, tree `3bffb11377cb204c5ffc5cdd7c071459bbb09422`, inventory FNV-1a `0x147F3B7D`.

Brave 159.1.101.68 at 640×1000 and DPR 1 produces 156 exact computed sides, 18 reviewed `ex`/Q4 deltas, and two auto-side comparisons. One DOM rectangle matches exactly and 21 accumulated block-geometry differences are explicit. Full-raster difference is 287,971 channel bytes. Complete margin collapsing, font-specific `ex` metrics, complete fragmentation, full WPT, and browser-identical layout/rasterization are not claimed.

## Validation

```bat
py -3 tools/box3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_box_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_box_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_box" --output-on-failure
```

The generator checks deterministic repeated bakes, invalid manifests, physical preorder, records and feature bits, upstream vectors, complete inventory, Brave computed styles and DOM rectangles, and reference RGBA.
