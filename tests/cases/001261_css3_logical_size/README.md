# 001261 — CSS Logical Level 1 dimensions

## What is tested

This case validates `block-size`, `inline-size`, `min-block-size`, `min-inline-size`, `max-block-size`, and `max-inline-size` in horizontal and vertical writing modes. It covers lengths, percentages, mixed `calc()`, zero percentages, inheritance, invalid declarations, min/max clamps, and physical-versus-logical cascade priority.

Feature 109 adds section 112 with 12-byte `athena_css3_logical_size_t` records. Each record contains a preorder node, winning declaration index, signed Q4 length and percentage components, property, value kind, writing mode, and reserved byte. Indexed and node/property lookup validate ordering and all fields without allocation. Compile-disabled APIs return `NOT_COMPILED`; runtime-disabled lookup returns `UNSUPPORTED_FEATURE`.

The normative references are [CSS Logical Properties Level 1](https://www.w3.org/TR/css-logical-1/#dimension-properties) and [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/), using pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Inputs

- [`logical.html`](input/logical.html), [`logical.css`](input/logical.css), and [`logical.athbake`](input/logical.athbake) — horizontal/vertical dimensions, all six properties, constraints, percentages, inheritance, and cascade.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate Logical directives.
- [`logical-v1.athb`](golden/logical-v1.athb) and [`logical-v1.rgba`](golden/logical-v1.rgba) — deterministic package and reference pixels.
- [`browser-logical.json`](golden/browser-logical.json) and [`browser-logical.png`](golden/browser-logical.png) — real Brave capture at 640×480, DPR 1, using surface capture.
- [`logical-v1.json`](golden/logical-v1.json) and [`logical-manifest.txt`](golden/logical-manifest.txt) — executable evidence and validation contract.

## Expected behavior

The package has **6,144 bytes**, 34 sections, and FNV-1a `0x89BE507D`. Section 112 contains 26 sorted records. The document has twelve boxes, four background commands, no text runs, and no glyphs. Package loading performs two sequential reads. Reference RGBA FNV-1a is `0xBF9617C5`.

The horizontal box is 64×32 at `(0, 0)`. Min/max clamps produce 96×32 at `(0, 32)`. A logical `!important` declaration wins over physical `width: 96px` and produces 32×16 at `(0, 64)`. The vertical container has physical `block-size: 24px` and `inline-size: 48px`, producing 24×48 at `(0, 116)`. Parent and inherited child boxes are 72×20 at `(0, 80)`. A later physical `width: 80px` wins over the earlier logical `inline-size: 48px`, producing 80×16 at `(0, 100)`.

Physical/logical priorities are compared after all declarations, so declaration order inside a rule and `!important` do not cause an unconditional logical remap. The existing physical constraint order `[min-width, max-width, min-height, max-height]` is preserved. Writing-mode transforms and the logical mapping compose without a second DOM/layout pass or runtime cache.

Brave **159.1.101.68** confirms five display/computed/rectangle results and **0 differing pixels / 307,200** for the four colored dimension boxes. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%). The fixture has no visible text; geometry and binary records are checked independently.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid manifests are rejected. Malformed properties and declaration references in a loaded package return `UNSUPPORTED_FORMAT`.

## Pass criteria

- Twenty-six sorted records match all six properties, Q4 values, percentages, kinds, writing modes, and declaration links.
- Horizontal/vertical dimensions, constraints, inheritance, and physical/logical cascade match the expected boxes.
- Brave satisfies zero differences in the supported pixel profile; D3D11 matches reference RGBA.
- Compile/runtime switches are independent, malformed records are rejected, and deterministic evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_logical_smoke athena_css3_logical_disabled_smoke athena_css3_logical_pixel_smoke athena_css3_logical_d3d11_smoke --parallel 8
py -3 tools/logical1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_logical_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_logical_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_logical_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_logical_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_logical" --output-on-failure
```

This stage covers only the six dimension properties. Logical margins, padding, insets, borders, radii, float/clear, text-align, and caption-side remain subsequent work. Q4 storage uses the shared checked range of −32,768…32,767 quarter-units; values outside that range are rejected during baking. Complete Logical 1, full W3C coverage, and general browser-identical rendering are not claimed.
