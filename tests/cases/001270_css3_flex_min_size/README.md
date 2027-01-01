# 001270 — CSS Flexible Box Level 1 automatic minimum size

## What is tested

This case covers the automatic minimum main size of flex items: default `auto` with no serialized Sizing3 record, Ahem min-content, specified size suggestions, maximum-size clamps, zero flex basis, explicit zero/length minima, and nested column content. It also verifies inline word reflow after the final flex size is known. The normative reference is [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/), including [automatic minimum size](https://www.w3.org/TR/css-flexbox-1/#min-size-auto).

The implementation uses a bounded scratch vector of content minimum targets. All line formation and flexible-resolution clamps pass through the same automatic-minimum path; no new binary record, runtime allocation, or recursive traversal is introduced. Ahem reflow uses the existing linear text/glyph records and preserves whole-word wrapping.

## Inputs

- [`min-size.html`](input/min-size.html), [`min-size.css`](input/min-size.css), and [`min-size.athbake`](input/min-size.athbake) — nine containers, ten flex items, ten text runs, and 40 glyphs.
- [`Ahem.ttf`](input/Ahem.ttf) and [`ahem.css`](input/ahem.css) — embedded deterministic test font and declaration.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`min-size-v1.athb`](golden/min-size-v1.athb), [`min-size-v1.rgba`](golden/min-size-v1.rgba), [`min-size-v1.json`](golden/min-size-v1.json), and [`min-size-manifest.txt`](golden/min-size-manifest.txt) — deterministic executable evidence.
- [`browser-min-size.json`](golden/browser-min-size.json) and [`browser-min-size.png`](golden/browser-min-size.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with per-character metrics.

## Expected behavior

The package has **34,880 bytes**, 34 sections, and FNV-1a `0xB91D61CD`; reference RGBA is `0xE0B16FB5`. It contains 20 paint commands and 18 batches/draw calls and loads with two sequential reads.

The unbreakable five-character item retains 80px automatic minimum width even with a zero flex basis. A specified 20px width caps the content-based minimum; `max-width:48px` caps it at 48px. The breakable `AB CD` item shrinks to 40px and moves `CD` to the next line. Explicit `min-width:0` and `10px` produce the ordinary 40px shrink result, while 70px prevents further shrinking. Two nested column items retain 20px each in a 30px container.

Brave confirms all **19 named DOMRects**, all **40 glyph positions**, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both negative manifests are rejected.

## Pass criteria

- All 19 rectangles, 40 glyph positions, ten run advances, and the soft break match Brave.
- Default `auto` works without a Sizing3 record; explicit minima and maximum clamps retain their semantics.
- The package and RGBA reproduce byte-for-byte, including D3D11 parity.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_min_size_smoke athena_css3_flex_min_size_d3d11_smoke --parallel 8
py -3 tools/flexbox1_min_size_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_min_size_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_min_size_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_min_size" --output-on-failure
```

Scroll-container automatic minima, general shaping, complete intrinsic sizing, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
