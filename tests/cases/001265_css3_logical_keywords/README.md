# 001265 — CSS Logical Level 1 keywords

## What is tested

This case covers `float: inline-start/end`, `clear: inline-start/end`, `text-align: start/end`, and `caption-side: inline-start/end`. It validates containing-block writing mode and direction, physical/logical cascade with source order and `!important`, vertical float bounds, clear, and empty inline-block baseline/alignment.

Section 116 adds 12-byte `athena_css3_logical_keyword_t` records: preorder node, declaration index, logical property and kind, specified keyword, mapping writing mode/direction, computed physical keyword, CSS-wide flags, and reserved byte. Indexed and node/property lookup validate all fields without allocation. Feature 109 remains independently switchable at compile time and runtime.

The normative references are CSS Logical Properties Level 1 sections [caption-side](https://www.w3.org/TR/css-logical-1/#caption-side), [float and clear](https://www.w3.org/TR/css-logical-1/#float-clear), and [text-align](https://www.w3.org/TR/css-logical-1/#text-align), pinned revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`. Float/clear/caption mapping uses the containing block; text-align uses the element itself.

## Inputs

- [`keywords.html`](input/keywords.html), [`keywords.css`](input/keywords.css), and [`keywords.athbake`](input/keywords.athbake) — all eight values, cascade and caption mapping.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), and [`pixel.athbake`](input/pixel.athbake) — logical floats, clear, vertical writing, and three empty inline-block alignment cases with no visible text.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate Logical directives.
- [`keywords-v1.athb`](golden/keywords-v1.athb) and [`pixel-v1.athb`](golden/pixel-v1.athb) — deterministic packages.
- [`browser-keywords.json`](golden/browser-keywords.json) and [`browser-keywords.png`](golden/browser-keywords.png) — core Brave capture.
- [`browser-pixel.json`](golden/browser-pixel.json) and [`browser-pixel.png`](golden/browser-pixel.png) — real Brave capture at 640×480, DPR 1, using surface capture.
- [`pixel-v1.rgba`](golden/pixel-v1.rgba) and [`keywords-v1.json`](golden/keywords-v1.json) / [`keywords-manifest.txt`](golden/keywords-manifest.txt) — reference pixels and executable evidence.

## Expected behavior

The core package has **14,912 bytes**, 36 sections, 64 paint commands, and FNV-1a `0x0649151C`. Section 116 contains 28 sorted records. Physical-after uses right floats/alignment, logical-after uses inline-start, and logical `!important` uses inline-start.

The pixel package has **7,552 bytes**, 35 sections, FNV-1a `0xDA604033`, and eight records. Its eight commands have no text runs or glyphs. Reference RGBA FNV-1a is `0x253474C5`; both packages load with two sequential reads.

Brave **159.1.101.68** confirms all 24 float/clear/text-align computed values and five float positions. The float, clear, and three inline-block images have **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA is byte-identical.

Caption-side has a documented Chromium delta: `inline-start/end` and physical `left/right` compute as `top` in this Brave version. The specification enables logical values when left/right are supported; Athena supports them and performs the mapping. The four caption deltas are reported separately from the other passing behavior.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid manifests are rejected. Malformed properties, values, directions, flags, and declaration references return `UNSUPPORTED_FORMAT`; compile-disabled APIs return `NOT_COMPILED`, and runtime-off lookup returns `UNSUPPORTED_FEATURE`.

## Pass criteria

- All 28 records match their logical keywords, physical mappings, containing-block context, and declarations.
- Vertical float bounds, clear, inline-block baseline, and start/end alignment match executable and Brave evidence.
- Pixel comparison and D3D11/reference RGBA are exact; the caption Chromium delta remains explicitly documented.
- Compile/runtime switches are independent and deterministic evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_logical_keywords_smoke athena_css3_logical_keywords_disabled_smoke athena_css3_logical_keywords_pixel_smoke athena_css3_logical_keywords_d3d11_smoke --parallel 8
py -3 tools/logical1_keywords_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_keywords_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_keywords_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_keywords_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_keywords_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_logical_keywords" --output-on-failure
```

General multiline inline-block alignment and vertical table layout are outside this bounded profile. Complete Logical 1, full W3C coverage, and general browser-identical rendering are not claimed.
