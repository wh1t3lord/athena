# 001255 — CSS Ruby Level 1

## What is tested

This case validates Ruby containers, base/annotation containers, explicit and implicit bases, annotation levels, `over`, `under`, `alternate`, horizontal `inter-character` placement, `separate`, `merge`, `auto`, all four `ruby-align` values, `ruby-span: attr(rbspan)`, XHTML-compatible `rbspan`, and computed `ruby-overhang` records.

Feature 108 adds section 111 with 20-byte `athena_css3_ruby_t` records. Each record contains a preorder node, six display/position/merge/align/overhang/span declaration links, compact flags, role, span, and overhang values. Indexed and binary node lookup validate every record before use. Compile-disabled APIs return `NOT_COMPILED`; runtime-disabled lookup returns `UNSUPPORTED_FEATURE`.

The normative reference is [CSS Ruby Layout Level 1](https://www.w3.org/TR/css-ruby-1/), using pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Inputs

- [`ruby.html`](input/ruby.html), [`ruby.css`](input/ruby.css), and [`ruby.athbake`](input/ruby.athbake) — explicit roles, pairing, positions, merge/auto, content distribution, inter-character placement, and spanning.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), and [`pixel.athbake`](input/pixel.athbake) — two implicit-base containers supported by the Chromium rendering profile.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate Ruby directives.
- [`ruby-v1.athb`](golden/ruby-v1.athb) — deterministic specification-oriented package.
- [`pixel-v1.athb`](golden/pixel-v1.athb) and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic browser-comparison package and reference pixels.
- [`browser-pixel.json`](golden/browser-pixel.json) and [`browser-pixel.png`](golden/browser-pixel.png) — real Brave capture at 640×480, DPR 1, using surface capture.
- [`browser-ruby.json`](golden/browser-ruby.json) and [`browser-ruby.png`](golden/browser-ruby.png) — capability capture documenting Chromium's explicit-base, under, and merge differences.
- [`ruby-v1.json`](golden/ruby-v1.json) and [`ruby-manifest.txt`](golden/ruby-manifest.txt) — executable evidence and validation contract.

## Expected behavior

The specification package has **39,552 bytes**, 28 sections, and FNV-1a `0x2BF7606A`. Section 111 contains 43 sorted records. The document has 45 boxes, 31 text runs, 51 glyphs, 62 commands, and 62 batches. Base and annotation boxes span their computed columns; merged annotations remain in one level; spanning bases retain distinct positions; glyph content receives exact `start`, `center`, `space-between`, or `space-around` distribution. Pairing uses bounded stack arrays for at most 32 parts and 16 groups per container.

The pixel package has **25,856 bytes**, 28 sections, FNV-1a `0xEA5C7113`, six boxes, four text runs, twelve glyphs, and eight commands. Its implicit bases have no fabricated DOM elements or runtime allocations. The first container occupies x = 0…80 and the second x = 80…112; base boxes start at y = 16 and over annotations at y = 0. Reference RGBA FNV-1a is `0xF0825BC5`; package loading performs two sequential reads.

Brave **159.1.101.68** confirms four display/computed-style results, four rectangles, and **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%). Text is transparent in the pixel fixture; exact codepoints and positions are checked separately.

The capability capture records that this Chromium build computes explicit `rb` elements as `inline`, computes `ruby-position: under` while physically placing the annotation above the base in this fixture, and has no computed `ruby-merge` value. Those unsupported paths are compared through specification-oriented binary/layout assertions rather than presented as matching browser pixels.

Repeated bakes, reversed source order, and CRLF HTML/primary CSS inputs are byte-identical; binary resource stylesheets remain unchanged. Invalid manifests are rejected. Malformed positions and declaration references in a loaded package return `UNSUPPORTED_FORMAT`.

## Pass criteria

- Forty-three sorted records match expected roles, positions, merge/alignment, span, overhang, and declaration links.
- Forty explicit boxes and 51 glyphs have exact specification-oriented coordinates.
- Implicit bases, merged annotations, spanning, and over annotations do not overlap or become clipped by solid background layers.
- Brave satisfies zero differences in the supported pixel profile; D3D11 matches reference RGBA.
- Compile/runtime switches are independent, malformed records are rejected, and deterministic evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_ruby_smoke athena_css3_ruby_disabled_smoke athena_css3_ruby_pixel_smoke athena_css3_ruby_d3d11_smoke --parallel 8
py -3 tools/ruby1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_ruby_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_ruby_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_ruby_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_ruby_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_ruby" --output-on-failure
```

The bounded profile does not implement nested Ruby pairing, general line breaking/reflow, vertical-rl inter-character glyph shaping, adjacent-text overhang shaping, complete Ruby 1, full W3C coverage, or general browser-identical font rasterization.
