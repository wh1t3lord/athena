# 000061 — Zoom reflow and transparent-text wrapping

## What is tested

A 100%-width block contains six long tokens in a 16px monospace font with `color: transparent`. The test selects the original 100% and precomputed 125% layouts, compares line counts and geometry, then renders solid backgrounds against real Brave screenshots. Transparent glyphs deliberately exclude font rasterization from this zoom test.

## Expected behavior

At 100%, the effective CSS viewport is **640×480**, the block is **640×96 CSS px**, and wrapping produces **3 lines**. At 125%, the effective viewport is **512×384**, the block is **512×96 CSS px**, and wrapping produces **6 lines**. The physical target remains 640×480, so the painted block heights are 96 and 120 pixels. Browser `Range.getClientRects()` returns 3 and 6 rectangles respectively; these are saved in `golden/browser-100.json` and `golden/browser-125.json`.

## Pass criteria

The C99 runner checks distinct text Y coordinates, the 100%-width box, transparent text commands, and solid painted boundaries. Athena and Brave match every RGBA channel at both levels with **zero tolerance**. Brave **159.1.101.67**, Windows native zoom commands, DPR 1, and `fromSurface=true` define the environment. The test does not claim general font shaping or line-height conformance.

## Run

```sh
athena_bake --manifest tests/cases/000061_zoom_wrapping/input/wrapping.athbake \
  --output tests/cases/000061_zoom_wrapping/golden/wrapping-v1.athb \
  --paint --viewport 640x480 --font-size 16 --zoom 125
athena_zoom_wrapping_smoke tests/cases/000061_zoom_wrapping/golden/wrapping-v1.athb 100 -
athena_zoom_wrapping_smoke tests/cases/000061_zoom_wrapping/golden/wrapping-v1.athb 125 -
```

Capture each level with `tools/capture_brave.py --zoom LEVEL --headful --native-zoom --geometry-selector "#wrap"`, then run `tools/compare_png.py --tolerance 0 --require-equal`. See [the zoom contract](../../../docs/document-zoom.md) and [CSS Text](https://www.w3.org/TR/css-text-3/#line-breaking).
