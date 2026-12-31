# 001252 — CSS Content Level 3

## What is tested

This case validates named `string-set` assignments, `content(text)`, `content(before)`, `content(first-letter)`, `string(name)` with `first`, `last`, and `first-except`, the `contents` grammar path, existing `attr()` and counter expansion, generated-text ownership, and independent compile/runtime feature switches.

Feature 106 adds section 107 with 16-byte `athena_css3_named_string_t` records, section 108 with 16-byte `athena_css3_content_t` operations, and section 109 with a bounded UTF-8 byte pool. Lookup uses preorder node indices and 16-bit names, offsets, sizes, text ranges, and glyph ranges without allocating during package queries.

The normative reference is [CSS Generated Content Module Level 3](https://www.w3.org/TR/css-content-3/), using the pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Inputs

- [`content.html`](input/content.html), [`content.css`](input/content.css), and [`content.athbake`](input/content.athbake) — three named assignments, seven content operations, fifteen text runs, and ninety-two exact glyphs.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected profile and duplicate-directive configurations.
- [`content-v1.athb`](golden/content-v1.athb) and [`content-v1.rgba`](golden/content-v1.rgba) — the deterministic package and reference output.
- [`browser-content.json`](golden/browser-content.json) and [`browser-content.png`](golden/browser-content.png) — the real Brave capture at 640×480, DPR 1, using surface capture.
- [`content-v1.json`](golden/content-v1.json) and [`content-manifest.txt`](golden/content-manifest.txt) — reproducible evidence and the validation contract.

## Expected behavior

The package has **7,808 bytes**, 33 sections, and FNV-1a `0xB6F84621`. Section 107 contains three records; section 108 contains seven operations; section 109 contains 37 UTF-8 bytes. Package loading performs two sequential reads. The reference RGBA FNV-1a is `0xABF5BDC5`.

The four block boxes have full viewport width and start at y = 0, 16, 32, and 48 with height 16. Generated `Meta` and `I` belong to `#intro::after` at y = 16. They must not spill into the following DOM whitespace node or create another block line. The exact glyph sequence and every operation's text/glyph range are checked in C99.

Brave **159.1.101.68** produces **0 differing pixels / 307,200** for the four opaque block backgrounds. D3D11 WARP produces byte-identical RGBA with the reference backend. The threshold is `differing_pixels * 1000 <= total_pixels` (0.1%). Text is transparent in this pixel fixture; exact codepoints are checked separately, and general font shaping/raster parity is not claimed.

Chromium currently computes `string()` as `none` outside page-margin boxes and rejects `content()` inside a `content` declaration. Those browser limitations are recorded explicitly. The pixel oracle therefore covers block geometry, while the named-string and `content()` behavior is covered by exact executable records and glyphs rather than presented as a browser raster comparison.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Compile-disabled APIs return `NOT_COMPILED`; runtime-disabled lookup returns `UNSUPPORTED_FEATURE`.

## Pass criteria

- Three named records match `Chapter 1: Loomings`, `Meta`, and `SecondOverride`, including preorder lookup from later sibling elements.
- Seven operations have the expected kinds, and visible operations reference valid generated text/glyph ranges.
- All 92 codepoints match exactly; generated `MetaI` remains attached to `#intro` at y = 16.
- The four block rectangles match Brave, with zero differing pixels for the committed capture.
- Invalid profiles and duplicate directives are rejected; compile/runtime switches remain independent.
- `py -3 tools/content3_evidence.py --bake <athena_bake> --smoke <athena_css3_content_smoke> --pixel-smoke <athena_css3_content_pixel_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_content_smoke athena_css3_content_disabled_smoke athena_css3_content_pixel_smoke athena_css3_content_d3d11_smoke --parallel 8
py -3 tools/content3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_content_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_content_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_content_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_content_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_content" --output-on-failure
```

The supported profile bounds nested `content(before)`/`content(after)` expansion to depth eight and the named UTF-8 pool to 65,535 bytes. `string(start)` uses the first assignment in the current non-paged flow. Page-aware start/entry/exit selection, `content(marker)`, bookmark properties, complete Content 3, and full W3C coverage remain outside this stage.
