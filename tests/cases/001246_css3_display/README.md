# 001246 — CSS Display Level 3

## What is tested

This case covers outer/inner/list-item display, legacy keywords, table/ruby internal records, `none` and `contents` suppression, inherited visibility, signed order, cascade priority, invalid declarations, and real rendering.

Feature 100 adds 12-byte records in section 99. Each record stores node/declaration indices, outer and inner display, suppression/list/internal flags, visibility, signed 16-bit order, internal kind, and a reserved byte. Lookup performs no CSS parsing or style caching.

## Inputs

- [`display.html`](input/display.html) and [`display.css`](input/display.css) — 54 identified elements covering all supported keyword forms, nested suppression, visibility override/inheritance, signed order limits, CSS-wide keywords, priority, `!important`, and invalid values.
- [`display.athbake`](input/display.athbake) — deterministic Display3/Sizing3/Border3 manifest.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected configurations.
- [`wpt/display-contents-block-001.html`](input/wpt/display-contents-block-001.html) — unmodified static upstream contents test.
- [`wpt/display-contents-pass-no-red-ref.html`](input/wpt/display-contents-pass-no-red-ref.html) — upstream reference output.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — WPT BSD-3-Clause license.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 444 recursive `css/css-display` blobs with reviewed status and Git identities.
- [`display-v1.athb`](golden/display-v1.athb) and [`display-v1.rgba`](golden/display-v1.rgba) — the 23,744-byte package and 640×1600 reference raster.
- [`upstream-contents-v1.athb`](golden/upstream-contents-v1.athb) and [`upstream-contents-ref-v1.athb`](golden/upstream-contents-ref-v1.athb) — actual and reference packages.
- [`browser-display.json`](golden/browser-display.json) and [`browser-display.png`](golden/browser-display.png) — real Brave capture at 640×1600 and DPR 1.
- [`display-v1.json`](golden/display-v1.json) and [`display-manifest.txt`](golden/display-manifest.txt) — reproducible evidence and validation contract.

The upstream HTML is preserved byte-for-byte. The generator only extracts its style into an external CSS file for the baker. The reference has no style and uses an HTML-only manifest. No JavaScript harness is used.

## Expected behavior

The main package contains 61 records, 82 commands, and 80 batches/draw calls. Package FNV-1a is `0x6FB2B23F`; RGBA FNV-1a is `0xC72996A5`.

`none` removes subtree boxes and paint while retaining computed records. `contents` removes only the principal box and keeps children in flow. Visibility inherits, and a visible child can override a hidden parent. Order covers -32768 through 32767; out-of-range and fractional values are rejected transactionally.

Upstream actual/reference RGBA outputs match exactly: **0 differing bytes**. Package hashes are `0xECAD2386` and `0xE3152391`.

## Environment and references

The normative source is [CSS Display Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-display-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-display`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-display), tree `b3cab4e234da2228154a3c8ae3b0c124f4547d11`. One static input executes with zero reference-raster differences; 144 remain pending and 299 are excluded with reasons. Inventory FNV-1a is `0xEE20F81A`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×1600 and DPR 1. There are 50 exact display comparisons and four context deltas, 54/54 exact visibility comparisons, and 52 exact order comparisons plus two signed-16-bit range deltas. Contents and none have matching zero-box geometry. Full-raster difference is 133,251 channel bytes.

Flex/Grid layout and order-dependent layout, run-in/ruby layout, contextual internal blockification, `display-or-not`, full WPT execution, and browser-identical rasterization are not claimed.

## Pass criteria

- All 61 records validate ordering, owners, flags, C99 lookup, and two sequential reads.
- Computed keyword combinations, signed order, visibility inheritance, malformed records, runtime-off, and compile-off behavior pass.
- Contents and none have distinct suppression behavior; hidden text is absent and a visible override is painted.
- Upstream actual/reference RGBA has zero differences; repeated bakes are byte-identical; invalid manifests fail without output.
- `py -3 tools/display3_evidence.py --bake <athena_bake> --smoke <athena_css3_display_smoke> --upstream-smoke <athena_css3_display_upstream_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_display_smoke athena_css3_display_disabled_smoke athena_css3_display_upstream_smoke --parallel 8
py -3 tools/display3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_display_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_display_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_display" --output-on-failure
```
