# 001251 — CSS Lists and Counter Styles Level 3

## What is tested

This case validates 59 predefined counter styles through 206 exact UTF-8 oracle cases, custom `@counter-style` descriptors and lookups, `counter-set`, `counter(name, style)`, string/custom list markers, HTML/CSS reversed lists, signed `start`, and compile/runtime feature switches.

Feature 105 adds section 105 with 32-byte `athena_css3_counter_style_t` records and section 106 with 8-byte `athena_css3_counter_symbol_t` records. Predefined algorithms use shared static lookup tables; custom definitions use the versioned binary sections. Both use 16-bit names, symbols and string IDs with no allocation during lookup or formatting.

## Inputs

- [`predefined-oracle.txt`](input/predefined-oracle.txt) — 206 exact representation cases covering numeric, alphabetic, symbolic, additive, cyclic, fixed, aliases, ranges, negative values, padding, fallback and CJK systems.
- [`custom.html`](input/custom.html), [`custom.css`](input/custom.css) and [`custom.athbake`](input/custom.athbake) — four custom styles, nine symbols, `extends`, pad/range/fallback and formatted generated content with reset → increment → set ordering.
- [`lists.html`](input/lists.html), [`lists.css`](input/lists.css) and [`lists.athbake`](input/lists.athbake) — ten markers and fifty exact glyphs for string/custom markers, `counter-set: list-item`, HTML `reversed`, CSS `reversed(list-item)` and signed `start`.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css) and [`pixel.athbake`](input/pixel.athbake) — five markers and twenty-one glyphs, with transparent text and opaque list-item backgrounds for geometry-only pixel comparison.
- [`invalid-profile.athbake`](input/invalid-profile.athbake), [`duplicate.athbake`](input/duplicate.athbake) and [`duplicate.css`](input/duplicate.css) — rejected profile and duplicate custom-name configurations.
- [`custom-v1.athb`](golden/custom-v1.athb), [`lists-v1.athb`](golden/lists-v1.athb), [`pixel-v1.athb`](golden/pixel-v1.athb) and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic packages and reference output.
- [`browser-lists.json`](golden/browser-lists.json) and [`browser-lists.png`](golden/browser-lists.png) — the real Brave capture at 640×480 and DPR 1.
- [`lists-v1.json`](golden/lists-v1.json) and [`lists-manifest.txt`](golden/lists-manifest.txt) — reproducible evidence and the validation contract.

## Expected behavior

The custom package has **3,392 bytes**, 30 sections and FNV-1a `0x7AED861C`. It validates four custom records, nine symbols and 22 generated glyphs. The list package has **7,552 bytes**, 30 sections and FNV-1a `0x18DE8015`, with ten marker runs and fifty glyphs.

The geometry package has **6,208 bytes**, 33 sections and FNV-1a `0x4C502EDA`; RGBA FNV-1a is `0x87AC05C5`. Brave **159.1.101.68** produces **0 differing pixels / 307,200** for its list-item geometry. D3D11 WARP produces byte-identical RGBA with the reference backend. The threshold is `differing_pixels * 1000 <= total_pixels` (0.1%).

The pixel fixture deliberately makes text transparent: it validates list-item boxes, colors and geometry, not platform font rasterization. Exact codepoint sequences for custom counters and markers are checked separately in the C tests. General font shaping/raster parity is not claimed.

Repeated bakes, reversed source order and CRLF inputs are byte-identical. Package loading performs two sequential reads. Compile-disabled APIs return `NOT_COMPILED`; runtime-disabled lookup returns `UNSUPPORTED_FEATURE`.

## Pass criteria

- All 206 oracle cases and four custom baked styles match exact UTF-8 output, including inherited affix namespaces.
- `counter-set` executes after reset and increment, clamps to signed 16-bit limits and produces the expected generated glyphs.
- Ten list markers validate string/custom content, reversed/signed ordinals and exact codepoints.
- Invalid profiles and duplicate custom names are rejected. Compile/runtime switches remain independent.
- Brave geometry satisfies the 0.1% ceiling and is exactly zero for the committed fixture.
- `py -3 tools/lists3_evidence.py --bake <athena_bake> --smoke <athena_css3_lists_smoke> --pixel-smoke <athena_css3_lists_pixel_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_lists_smoke athena_css3_lists_disabled_smoke athena_css3_lists_pixel_smoke athena_css3_lists_d3d11_smoke --parallel 8
py -3 tools/lists3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_lists_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_lists_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_lists_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_lists" --output-on-failure
```

The supported profile is bounded to signed 16-bit counter values and 60 codepoints per representation. It supports one range interval and text symbols. Multiple range intervals, image symbols, `speak-as`, general script shaping, full implicit-counter scope behavior, and complete Lists/Counter Styles 3 are tracked separately.
