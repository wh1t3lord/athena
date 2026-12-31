# CSS Generated Content Module Level 3

The normative reference is [CSS Content Level 3](https://www.w3.org/TR/css-content-3/), with pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a` from the CSS Working Group repository.

## Feature and binary model

Feature 106 and `ATHENA_CONTENT3_ENABLED` default to enabled. Runtime feature selection is independent. Compile-off APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 107 stores 16-byte named-string records: node and declaration indices, interned name ID, UTF-8 offset and size, assignment node, kind, flags, and reserved bits. Section 108 stores 16-byte content operations with kind flags, optional name ID, and 16-bit text/glyph ranges. Section 109 stores the shared UTF-8 pool. All offsets remain package-relative and all records are linear in preorder.

The C99 API provides indexed named-string access, latest-assignment lookup at or before a preorder node, borrowed UTF-8 access, and indexed content-operation access. Queries validate record versions, strides, indices, assignment order, string bounds, and feature state without allocating or changing package state.

## Generated content behavior

The implemented `string-set` grammar evaluates literals, `attr()`, existing counters, `contents`, `content(text)`, `content(before)`, `content(after)`, and `content(first-letter)`. `string(name)` supports `first`, `last`, and `first-except`; `start` uses the first assignment in the current non-paged flow. Later sibling elements can resolve earlier assignments through the same preorder model used by generated layout.

Generated values flush into their owning pseudo-element before subsequent DOM whitespace is processed. Each visible `string()` or `content()` operation records its own generated text/glyph range. Evaluation for `string-set` uses the bounded scratch path and does not emit duplicate layout glyphs. Recursive `content(before)` and `content(after)` expansion is limited to depth eight, and the named UTF-8 pool is limited to 65,535 bytes.

The current profile does not implement page-aware entry/exit selection, `content(marker)`, or bookmark properties. These boundaries are explicit in the executable evidence; complete Content 3 and full W3C coverage are not claimed.

## Brave comparison

The committed package is **7,808 bytes**, has 33 sections, and has FNV-1a `0xB6F84621`. It contains three named strings, seven content operations, 37 pooled UTF-8 bytes, fifteen text runs, and 92 exact glyphs. Reference RGBA FNV-1a is `0xABF5BDC5`.

Brave 159.1.101.68 at 640×480 and DPR 1 reports **0 differing pixels / 307,200** for four full-width block backgrounds at y = 0, 16, 32, and 48. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%).

The pixel fixture uses transparent text and validates block geometry only. Exact codepoints, generated ownership, and operation ranges are asserted independently. General font shaping/raster parity is not claimed.

Chromium currently computes `string()` as `none` outside page-margin boxes and rejects `content()` in a `content` declaration. The evidence records these two browser deltas. The visible geometry oracle is therefore separate from the executable specification behavior; no browser-generated-string raster equivalence is claimed.

## Validation

```bat
py -3 tools/content3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_content_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_content_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_content_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_content_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_content" --output-on-failure
```

Repeated bakes, reversed source order, and CRLF sources produce identical packages. Two invalid manifests are rejected. Compile-disabled and runtime-disabled behavior is covered independently. See [`tests/cases/001252_css3_content`](../tests/cases/001252_css3_content) for inputs, golden data, and detailed pass criteria.
