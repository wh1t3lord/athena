# 001254 — CSS Writing Modes Level 3

## What is tested

This case validates inherited writing-mode records, `horizontal-tb`, `vertical-lr`, `vertical-rl`, `mixed`, `upright`, `sideways`, `text-combine-upright: none/all`, SVG legacy `glyph-orientation-vertical: auto/0deg/90deg/0/90`, `direction`, and the extended `normal/embed/override/bidi-override/isolate/isolate-override/plaintext` bidi values.

Feature 107 adds section 110 with 16-byte `athena_css3_writing_mode_t` records. Each record contains a preorder node, four optional declaration indices, writing mode, text orientation, combination, glyph orientation, direction, and bidi state. Indexed and binary node lookup validate all fields without allocation. Compile-disabled APIs return `NOT_COMPILED`; runtime-disabled lookup returns `UNSUPPORTED_FEATURE`.

The normative reference is [CSS Writing Modes Level 3](https://www.w3.org/TR/css-writing-modes-3/), using pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Inputs

- [`writing.html`](input/writing.html), [`writing.css`](input/writing.css), and [`writing.athbake`](input/writing.athbake) — two vertical inline-block roots, six 16×32 columns, inheritance/defaulting, invalid declarations, combined text, and RTL glyphs.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate Writing3 directives.
- [`writing-v1.athb`](golden/writing-v1.athb) and [`writing-v1.rgba`](golden/writing-v1.rgba) — deterministic package and reference pixels.
- [`browser-writing.json`](golden/browser-writing.json) and [`browser-writing.png`](golden/browser-writing.png) — real Brave capture at 640×480, DPR 1, using surface capture.
- [`writing-v1.json`](golden/writing-v1.json) and [`writing-manifest.txt`](golden/writing-manifest.txt) — executable evidence and validation contract.

## Expected behavior

The package has **6,336 bytes**, 27 sections, and FNV-1a `0xA3A95824`. Section 110 contains 13 records, including suppressed head/link elements retained by Display3. The document has ten boxes, six text runs, twelve glyphs, and twelve commands. Reference RGBA FNV-1a is `0xB494C5C5`; package loading performs two sequential reads.

The left root progresses `vertical-lr` from x = 0 to 32; the right root progresses `vertical-rl` from x = 80 back to 48. Each column is 16×32. `direction: rtl` reverses inline glyphs bottom-to-top without moving the block background away from y = 0. Combined glyphs share one position. Text runs carry the vertical flag; glyphs carry vertical, upright, sideways, and combined flags with exact coordinates.

The linear transform swaps bounded physical dimensions, maps preorder boxes/text/glyphs, and corrects inline-block flow origins without a second layout engine or hidden cache. Inheritance, flow-origin correction, and block-versus-inline direction behavior are covered by regression checks.

Brave **159.1.101.68** confirms eight display/rectangle/direction results and produces **0 differing pixels / 307,200** for the six colored columns. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%). Text is transparent in the pixel fixture; exact glyph positions and flags are checked separately, and font shaping/rotated contours are not claimed.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid manifests are rejected. Malformed writing-mode and bidi values in a loaded package return `UNSUPPORTED_FORMAT`.

## Pass criteria

- Thirteen sorted records match the expected inherited writing/orientation/combination/glyph/direction/bidi values.
- Eight vertical boxes and twelve glyphs have exact coordinates and flags.
- `vertical-lr`, `vertical-rl`, combined text, RTL inline order, and inline-block flow origins are correct.
- Brave geometry and colors satisfy zero differences; D3D11 matches reference RGBA.
- Compile/runtime switches are independent, malformed records are rejected, and deterministic evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_writing_smoke athena_css3_writing_disabled_smoke athena_css3_writing_pixel_smoke athena_css3_writing_d3d11_smoke --parallel 8
py -3 tools/writing3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_writing_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_writing_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_writing_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_writing_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_writing" --output-on-failure
```

The bounded profile does not implement full UAX#50 script orientation, complex font shaping, rotated font contours, Level 4 `digits` or sideways writing-mode values, or vertical table/Flex/Ruby layout. Complete Writing Modes 3, full W3C coverage, and general browser-identical text rasterization are outside this stage.
