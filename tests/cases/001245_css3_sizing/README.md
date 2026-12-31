# 001245 — CSS Sizing Level 3

## What is tested

This case covers physical `width`, `height`, `min-width`, `min-height`, `max-width`, `max-height`, and `box-sizing`. It validates content-box and border-box sizing, percentages, mixed length+percentage `calc()`, min-over-max clamping, zero content floor, auto fallbacks, CSS-wide keywords, invalid-value suppression, and real rendering.

Feature 99 adds 30-byte records in section 98. Each record stores a node, six signed Q4 lengths, six signed Q4 percentages, box-sizing, auto/none flags, and a zeroed reserved field. C99 lookup performs no CSS parsing or style caching. The shared resolver applies preferred sizing and min/max constraints without allocations.

## Inputs

- [`sizing.html`](input/sizing.html) and [`sizing.css`](input/sizing.css) — 16 targets plus the inherit parent, covering content/border box, floor, percentages, mixed calc, min/max, inherit, initial, unset, invalid declarations, negative calc, auto values, and scalar multiplication.
- [`sizing.athbake`](input/sizing.athbake) — deterministic Sizing3/Border3 manifest.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected configurations.
- [`wpt/box-sizing-border-box-001.xht`](input/wpt/box-sizing-border-box-001.xht) and [`wpt/box-sizing-content-box-001.xht`](input/wpt/box-sizing-content-box-001.xht) — unmodified upstream inputs with CDATA styles.
- [`wpt/box-sizing-border-box-001-ref.xht`](input/wpt/box-sizing-border-box-001-ref.xht) and [`wpt/box-sizing-content-box-001-ref.xht`](input/wpt/box-sizing-content-box-001-ref.xht) — upstream reference outputs.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — WPT BSD-3-Clause license.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 1,044 `css/css-sizing` blobs with reviewed status and Git identities.
- [`sizing-v1.athb`](golden/sizing-v1.athb) and [`sizing-v1.rgba`](golden/sizing-v1.rgba) — the 13,376-byte package and 640×1000 reference raster.
- [`upstream-border-v1.athb`](golden/upstream-border-v1.athb), [`upstream-content-v1.athb`](golden/upstream-content-v1.athb), [`upstream-border-ref-v1.athb`](golden/upstream-border-ref-v1.athb), and [`upstream-content-ref-v1.athb`](golden/upstream-content-ref-v1.athb) — actual and reference packages.
- [`browser-sizing.json`](golden/browser-sizing.json) and [`browser-sizing.png`](golden/browser-sizing.png) — real Brave capture at 640×1000 and DPR 1.
- [`sizing-v1.json`](golden/sizing-v1.json) and [`sizing-manifest.txt`](golden/sizing-manifest.txt) — reproducible evidence and validation contract.

The upstream XHTML is preserved byte-for-byte. The evidence generator only extracts its CDATA style into an external CSS file for the baker. No JavaScript harness is used.

## Expected behavior

The main package contains 32 records, 53 commands, and 44 batches/draw calls. Package FNV-1a is `0x19921134`; RGBA FNV-1a is `0x71F011A5`.

`content-box` adds padding and borders to the specified size. `border-box` includes them and floors content at zero. Min/max clamping reapplies the minimum after the maximum. Mixed values keep separate length and percentage components. Negative computed calc values remain signed in records but used sizes clamp to zero.

Upstream border-box and content-box packages match their upstream reference RGBA exactly: **0 differing bytes**. Upstream package hashes are `0xD6F564F2` and `0x8D996370`; reference package hashes are `0x9786F288` and `0x8B0ADF99`.

## Environment and references

The normative source is [CSS Sizing Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-sizing-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-sizing`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-sizing), tree `08c07806c0c8d25afb741e4a9bc9a24670e9a86d`. Two inputs execute with zero reference-raster differences; 831 remain pending and 211 are excluded with reasons. Inventory FNV-1a is `0xC5469F6E`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×1000 and DPR 1. All 17 `boxSizing` values and all 17 DOM rectangles match. Full-raster difference is 9,136 channel bytes; browser-identical font rasterization and border filtering are not claimed.

Complete intrinsic/logical sizing, aspect ratio, complete fragmentation, full WPT execution, and browser-identical rasterization are not claimed.

## Pass criteria

- All 32 records validate values, ordering, owners, flags, C99 lookup, and two sequential reads.
- Preferred sizing, min-over-max, content floor, auto fallbacks, malformed records, runtime-off, and compile-off behavior pass.
- Both upstream documents match their reference rasters with zero differences.
- Repeated bakes are byte-identical; both invalid manifests fail without output.
- `py -3 tools/sizing3_evidence.py --bake <athena_bake> --smoke <athena_css3_sizing_smoke> --upstream-smoke <athena_css3_sizing_upstream_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_sizing_smoke athena_css3_sizing_disabled_smoke athena_css3_sizing_upstream_smoke --parallel 8
py -3 tools/sizing3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_sizing_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_sizing_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_sizing" --output-on-failure
```
