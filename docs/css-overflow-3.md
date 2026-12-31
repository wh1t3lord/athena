# CSS Overflow Level 3

The normative reference is [CSS Overflow Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-overflow-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 103 and `ATHENA_OVERFLOW3_ENABLED` default to enabled. `athena_feature_extension_t` independently controls runtime availability. Compile-off lookup and resolvers return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects section 102.

Section 102 version 1 contains 14-byte `athena_css3_overflow_t` records: node/declaration indices, physical x/y modes, clip origin, scroll-behavior/gutter flags, signed Q4 clip margin, text-overflow start/end and a zeroed reserved field. Records are strictly sorted by node and validated before binary lookup.

C99 APIs provide indexed/node lookup, axis-aware clip resolution and bounded programmatic scroll clamping. Clip inputs are three caller-owned rectangles. Scroll inputs are content, viewport and requested offsets; no global scroll state, animation manager or hidden cache is introduced.

## Cascade and layout

The parser handles `overflow`, x/y longhands, flow longhands, `visible | hidden | clip | scroll | auto | overlay`, clip-margin visual-box origins and signed lengths, `text-overflow: clip | ellipsis`, scroll-behavior and scrollbar-gutter. A specified visible axis computes to auto when the other axis is scrollable. Global keywords and invalid-component suppression are supported.

Clip-margin can expand a clip-only box; scroll containers clamp it to the padding edge. Axis bits in existing paint-clip records preserve the old record size. Background uses the parent clip only on the element that created the overflow clip; descendants retain that clip.

Classic stable gutters reserve 15px on the inline end, and both edges with `stable both-edges`. The content area shrinks while border-box geometry and the padding clip edge remain intact. Overflow-dependent auto gutter selection is not claimed.

Text commands use an append-only ellipsis flag and 16-bit kept-glyph count. The reference and D3D11 paths replace the next glyph with U+2026 using a built-in fallback. Original layout glyph data remains unchanged. Full BiDi/general shaping is outside this stage.

## Executable evidence

Case `001249_css3_overflow` contains 21 records, 25 commands and 25 batches/draw calls. Its 11,008-byte package has 32 sections and FNV-1a `0x89A12EB8`; RGBA FNV-1a is `0x4A598359`. C99 tests validate records, axis resolvers, nested clips, malformed data, runtime-off and compile-off behavior, actual pixels and two sequential reads. A 64px/8px-advance text case verifies seven retained glyphs followed by U+2026.

The unchanged upstream `overflow-clip-margin-visual-box-and-value.html` executes against its reference. Actual/reference RGBA differs in zero bytes. Their package hashes are `0x259BB3EA` and `0xB0627A63`.

The recursive `css/css-overflow` inventory classifies **1,616 files = 1 supported / 1,100 pending / 515 excluded**, tree `df0779d4f242ea404832d3b85ade20b81831801b`, inventory FNV-1a `0x6890C619`. Pending inputs receive no PASS claim.

## Brave per-pixel gate

The 6,976-byte pixel package has 32 sections, FNV-1a `0xE271B2F8`; RGBA FNV-1a is `0x9D8BC0F9`. Solid rectangles isolate axis clipping, negative margins and classic gutter reservation from font rasterization.

Brave 159.1.101.68 at 640×480 and DPR 1 produces **0 differing pixels out of 307,200**, with zero maximum channel delta. The required gate is `differing_pixels * 1000 <= total_pixels` (0.1%). The same comparison verifies the child at `(10,190,70,30)` and twelve target computed profiles; all eighteen geometry records match.

## D3D11 reference parity

A separate RECT/TEXT-only fixture avoids the current backend's rounded-border limitation. Its 4,736-byte package has 28 sections and FNV-1a `0xBAEDA5F3`, with six commands and six draw calls. `athena_css3_overflow_d3d11_smoke` compares real D3D11 WARP and reference RGBA byte-for-byte, including crossed-axis clips and U+2026, and validates identical command/batch/draw-call counts.

## Validation

```bat
py -3 tools/overflow3_evidence.py --bake build/vs26/Debug/athena_bake.exe --package-smoke build/vs26/Debug/athena_css3_overflow_package_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_overflow_pixel_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_overflow_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_overflow" --output-on-failure
```

The generator validates repeated bakes, rejected manifests, records and feature bits, physical preorder, the upstream reference raster, complete inventory, Brave computed values, PNG identity and the per-pixel threshold. Dynamic scroll management, smooth animation, rounded clip corners, complete Overflow 3 and browser-identical guarantees are not claimed.
