# 001193 — CSS1 background-position and attachment

## What is tested

This case validates 15 elements and 17 records in optional section 43 version 1. It covers default positions, `center`, percentages, pixel and physical lengths, keyword order, single-value expansion, positive and negative repeat offsets, `em`/`ex`, and fixed attachment.

The default `no-repeat` path emits one natural 1×1 image at the computed position. Positive repeat offsets shift the grid to cover the box; a negative `-3px -2px` origin produces 1206 tiles and full clipping coverage. `fixed` positions against the 640×480 viewport and clips to the element. Fourteen position/attachment values match Brave exactly. `1ex` is the sole profile delta: Athena's bounded fallback is 10px, while Chromium uses the font x-height, 8.94531px.

Twenty-eight origin/center assertions compare Athena reference RGBA with Brave's `fromSurface=true` PNG. Fractional positions are sampled by nearest pixel center so rasterization differences do not hide the underlying geometry.

## Inputs

- [`position.html`](input/position.html) — standards-mode document with stable IDs and 64×16 blocks.
- [`position.css`](input/position.css) — percentage, length, keyword, relative-unit, repeat-offset, and fixed declarations.
- [`position.athbake`](input/position.athbake) — HTML5 document, CSS1 profile, `css1-background` directive, embedded BMP, and dependency graph.
- [`pixel.bmp`](input/pixel.bmp) — the same 1×1 image with RGBA `0x40C080FF`.
- [`browser-position.json`](golden/browser-position.json) — Brave Browser 159.1.101.68 position/attachment/repeat values and DOMRects.
- [`browser-position.png`](golden/browser-position.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`position-v1.athb`](golden/position-v1.athb) — deterministic 78,208-byte package.
- [`position-v1.rgba`](golden/position-v1.rgba) — Athena reference RGBA output.

Normative references are CSS1 [`background-position`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#background-position) and [`background-attachment`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#background-attachment).

## Expected behavior

`athena_css1_background` returns signed Q4 positions and bit flags for percentage axes, repeat axes, and fixed attachment. Percentages use the remaining dimension after subtracting the 1×1 image. One value sets X and centers Y; keyword order is normalized. Lengths support `px`, `pt`, `pc`, `mm`, `cm`, `in`, `em`, and `ex`. Invalid positions leave the previous value unchanged.

Repeat grids use integer tiling with clipped partial tiles. `fixed` uses the viewport as its positioning area, while `scroll` uses the element padding box. The `css1-background` directive selects this behavior; a bake without it omits section 43. Feature 53 retains independent compile/runtime switches and two sequential reads.

## Pass criteria

- All 15 records match the Q4 oracle; 14 match Brave and the `ex` delta is exact.
- The package contains 2242 valid tile commands, 14 batches, 14 clips, and 14 draw calls.
- First-tile coordinates, negative repeat coverage, and fixed viewport clipping pass all 28 pixel assertions.
- Repeated bakes are byte-identical and physical preorder is valid.
- C99 smoke validates records, geometry, pixels, two reads, and runtime switches; compile-disabled smoke validates feature removal.
- `tools/css1_position_evidence.py --bake <athena_bake> --smoke <athena_css1_position_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_position_smoke athena_css1_position_disabled_smoke -j 4
py -3 tools/css1_position_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_position_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_position_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Full background shorthand, additional codecs, and complete CSS1 are outside this case's support claim.
