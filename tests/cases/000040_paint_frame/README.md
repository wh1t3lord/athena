# 000040 — Precomputed display list and batching

## What is tested

- Versioned `PAINT`, `PAINT_BATCHES`, and `PAINT_CLIPS` sections loaded through the normal two-read package path.
- Fifteen ordered commands covering rectangle, text, and image primitives, with float geometry, RGBA8 colors, and 16-bit box/source/clip links.
- Seven maximal consecutive batches keyed by pipeline, atlas resource, clip, and alpha blending.
- Two pixel resources referenced by `background-image: url(...)`: two consecutive commands share resource index 2 and one batch; resource index 1 starts another batch.
- One root clip and one nested clip. The nested record is intersected with its parent and has zero visible height.
- Direct text glyph lookup through the embedded layout image, exact profile matching, resource/source ownership, and complete batch coverage.
- Rejection of missing clips, invalid text/resource links, wrong atlas keys, invalid batch ranges, and broken clip parents.
- C99, C++11, and C++20 consumers; C++20 additionally checks `ATHENA_TEXT` with `char8_t`.

The display list follows the paint-order and clipping concepts in [CSS 2.1 Appendix E](https://www.w3.org/TR/CSS21/zindex.html) and [CSS Overflow Module Level 3](https://www.w3.org/TR/css-overflow-3/). This case tests the bounded data-oriented subset, not complete CSS painting. An atlas page is currently identified by its resource index; atlas allocation and texture creation belong to later stages.

## Expected behavior

- Command 0 paints the body rectangle. Text before `#main` is unclipped, the `#main` rectangle and its text/images use clip 0, and text after `#main` is unclipped again.
- Commands 9 and 10 use resource 2 and form one two-command image batch. Command 11 uses resource 1 with nested clip 1. Text command colors preserve the cascade results from the layout image.
- Batch 0 contains one unclipped rect, batch 1 four unclipped text runs, batch 2 one clipped rect, batch 3 three clipped text runs, batch 4 two clipped images, batch 5 one nested-clip image, and batch 6 three unclipped text runs.
- Clip 0 is `(12,56,616,64)`. Clip 1 has parent 0, depth 1, and `(18,144,32,0)` after intersection. The commands retain their source rectangles; the backend applies the clip.
- The golden is 5,504 bytes with FNV-1a `0x79B5E5E0`. Repeated and reverse-order real baker invocations reproduce it exactly. Earlier golden packages remain unchanged.
- Raw RGBA fixture resources are referenced, not decoded or uploaded by this stage. GPU drawing and screenshot comparison are introduced in stages 3.3 and 3.4.

## Pass criteria

All three consumer targets return zero and print `athena paint ... smoke: success`. Every command, batch, glyph subview, clip, resource index, and malformed-input assertion passes. Opening and looking up the frame performs no painting, batching, allocation, or recursive traversal.

## Run

```sh
athena_paint_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
athena_paint_cpp11_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
athena_paint_cpp20_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
```

Regenerate and compare:

```sh
athena_bake --manifest tests/cases/000040_paint_frame/input/paint.athbake --output paint.athb --paint
cmp paint.athb tests/cases/000040_paint_frame/golden/paint-v1.athb
```
