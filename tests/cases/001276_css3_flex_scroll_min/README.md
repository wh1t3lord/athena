# 001276 — CSS Flexible Box Level 1 scroll-container automatic minimum

## What is tested

This case covers automatic minimum main sizes for flex items that establish scroll containers, axis-specific overflow, `overflow: clip`, and column flex directions. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/#min-size-auto) and [CSS Overflow Module Level 3](https://www.w3.org/TR/css-overflow-3/#overflow-properties).

Every item has `flex-basis: 0px`, so the result isolates the automatic minimum instead of the specified basis. A hidden, scroll, or auto value on either physical overflow axis makes the automatic minimum zero. `clip` does not establish a scroll container and retains the content-based minimum.

## Inputs

- [`scroll.html`](input/scroll.html), [`scroll.css`](input/scroll.css), and [`scroll.athbake`](input/scroll.athbake) — nine containers/items with embedded Ahem font resources.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`scroll-v1.athb`](golden/scroll-v1.athb), [`scroll-v1.rgba`](golden/scroll-v1.rgba), [`scroll-v1.json`](golden/scroll-v1.json), and [`scroll-manifest.txt`](golden/scroll-manifest.txt) — deterministic executable evidence.
- [`browser-scroll.json`](golden/browser-scroll.json) and [`browser-scroll.png`](golden/browser-scroll.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed rectangles and per-character metrics.

## Expected behavior

The package has **34,432 bytes**, 37 sections, nine container records, nine item records, 26 overflow records, eight ordered clips, 11 text runs, and 39 glyphs. It contains 13 commands and 11 batches; empty clips reduce actual rendering to four draw calls. Package FNV-1a is `0x3FB16F4D`, RGBA FNV-1a is `0xBB21DBC5`, and loading performs two sequential reads.

`visible` and `clip` row items retain their **80px** content minimum. Hidden, scroll, auto, x-hidden, and y-hidden row items have **0px** width. Both column scroll-container items have **0px** height. A single hidden axis computes the other axis to auto, which still establishes a scroll container. All nine containers and all 18 named rectangles are checked.

The paint builder reuses an existing ordered overflow clip when a later solid background layer would otherwise append a duplicate or out-of-order clip. The loader accepts the resulting package without pointer fixups or additional parsing.

Brave confirms all **18 named DOMRects**, **39/39 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, embedded Ahem resources remain unchanged, and both invalid manifests are rejected.

## Pass criteria

- All 18 rectangles, 39 glyphs, overflow modes, zero-basis item records, and strictly ordered clips match.
- Every hidden/scroll/auto axis combination produces a zero automatic main-axis minimum; visible and clip retain 80px content minima.
- Package and RGBA identities reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches the reference backend.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_scroll_smoke athena_css3_flex_scroll_d3d11_smoke --parallel 8
py -3 tools/flexbox1_scroll_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_scroll_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_scroll_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_scroll" --output-on-failure
```

Complete intrinsic min/max-content contributions, general inline-sequence wrapping, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
