# 001247 — CSS Inline Level 3

## What is tested

This case covers line-height forms, line-fit/text-box edges, trim, inline-sizing, baseline-source, vertical-align, and initial-letter size/sink/alignment. It validates inheritance, invalid declarations, binary lookup, metric resolution, inline box geometry and real rendering.

Feature 101 adds 16-byte records in section 100. Each record stores node/declaration indices, Q4 line height, Q8 number, packed edges, bit flags, bounded initial-letter size/sink/alignment and a zeroed reserved field. Compile and runtime switches are independent.

## Inputs

- [`inline.html`](input/inline.html) and [`inline.css`](input/inline.css) — 36 element records covering inheritance, all supported keyword forms, invalid values and five initial-letter layouts.
- [`inline.athbake`](input/inline.athbake) — deterministic Inline3 manifest.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css) and [`pixel.athbake`](input/pixel.athbake) — transparent-text/solid-background per-pixel fixture. Unsupported inline-sizing and cap/ex scenes are explicitly excluded from this browser comparison.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected configurations.
- [`wpt/baseline-source-inline-box.html`](input/wpt/baseline-source-inline-box.html) and [`wpt/baseline-source-inline-box-ref.html`](input/wpt/baseline-source-inline-box-ref.html) — upstream baseline input and reference.
- [`wpt/br-line-height.html`](input/wpt/br-line-height.html) and [`wpt/br-line-height-ref.html`](input/wpt/br-line-height-ref.html) — upstream forced-break input and reference.
- [`wpt/ahem.css`](input/wpt/ahem.css) and [`wpt/Ahem.ttf`](input/wpt/Ahem.ttf) — pinned external font resources embedded in each upstream package.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — WPT BSD-3-Clause license.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 487 recursive `css/css-inline` blobs with reviewed status and Git identities.
- [`inline-v1.athb`](golden/inline-v1.athb) and [`inline-v1.rgba`](golden/inline-v1.rgba) — main package and 640×1000 raster.
- [`pixel-v1.athb`](golden/pixel-v1.athb) and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — pixel package and 640×480 raster.
- [`upstream-baseline-v1.athb`](golden/upstream-baseline-v1.athb), [`upstream-baseline-ref-v1.athb`](golden/upstream-baseline-ref-v1.athb), [`upstream-br-v1.athb`](golden/upstream-br-v1.athb) and [`upstream-br-ref-v1.athb`](golden/upstream-br-ref-v1.athb) — actual/reference packages.
- [`browser-inline.json`](golden/browser-inline.json), [`browser-inline.png`](golden/browser-inline.png), [`browser-inline-pixel.json`](golden/browser-inline-pixel.json) and [`browser-inline-pixel.png`](golden/browser-inline-pixel.png) — real Brave captures.
- [`inline-v1.json`](golden/inline-v1.json) and [`inline-manifest.txt`](golden/inline-manifest.txt) — reproducible evidence and validation contract.

Upstream HTML is preserved byte-for-byte. The generator only extracts inline style into an external CSS file and copies the pinned font resources. No JavaScript harness is used.

## Expected behavior

The main package contains 36 records, 37 commands and one batch/draw call. Package FNV-1a is `0xE1F5BF8F`; RGBA FNV-1a is `0x6AD2C3C5`.

Trim and stretch change only inline box edges. Initial-letter creates a separate enlarged run without changing subsequent glyph font sizes. Invalid declarations do not partially modify computed style.

Both upstream actual/reference pairs have **zero differing RGBA bytes**. Upstream package hashes are `0x192FF511`, `0xF3520D86`, `0xB098A4C8` and `0x0F3645D4`.

## Environment and references

The normative source is [CSS Inline Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-inline-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-inline`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-inline), tree `1fa7be9a63c5565dedda68e99c9c93db63b2ef02`. Two static inputs execute with zero reference-raster differences; 210 remain pending and 275 are excluded with reasons. Inventory FNV-1a is `0x676C1995`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. The per-pixel comparison has **90 differing pixels / 307,200 = 0.0293%**, below the required **0.1%** ceiling. These remaining font-metric differences are recorded; the target is zero.

Computed comparisons confirm 12 line-height, four baseline-source, ten initial-letter, four trim and three inherited text-edge values. This Brave version does not support line-fit-edge, inline-sizing or initial-letter-align; `ex`/`cap` and vertical-align first/last shorthand have documented support deltas.

Complete initial-letter float/fragmentation, multi-line baseline selection, general shaping, complete Inline 3, full WPT execution and browser-identical rendering are not claimed.

## Pass criteria

- All 36 records validate ordering, owners, flags, C99 lookup and two sequential reads.
- Metric resolution, inherited values, trim/stretch geometry, initial runs, malformed records, runtime-off and compile-off pass.
- Both upstream actual/reference RGBA pairs match exactly; repeated bakes are byte-identical; invalid manifests fail without output.
- Brave per-pixel comparison satisfies `90 * 1000 <= 307200`; a result above 0.1% is a failure.
- `py -3 tools/inline3_evidence.py --bake <athena_bake> --smoke <athena_css3_inline_smoke> --pixel-smoke <athena_css3_inline_pixel_smoke> --upstream-smoke <athena_css3_inline_upstream_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_inline_smoke athena_css3_inline_disabled_smoke athena_css3_inline_upstream_smoke athena_css3_inline_pixel_smoke --parallel 8
py -3 tools/inline3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_inline_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_inline_pixel_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_inline_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_inline" --output-on-failure
```
