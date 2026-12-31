# 001244 — CSS Box Level 3

## What is tested

This case covers all ten physical Box 3 margin/padding properties, one-to-four-component shorthands, single-component longhands, automatic margins, mixed length+percentage `calc()`, containing-width percentages, non-negative used padding, CSS-wide keywords, comments, precedence, canonical units, and invalid-value suppression.

Feature 98 adds versioned 20-byte records in section 97. Each record stores a node, four signed Q4 lengths, four signed Q4 percentages, a margin/padding kind, and an auto-side mask. Sorted `(node, kind)` records support binary C99 lookup without CSS parsing or a style cache. The used-side helper resolves percentages against containing-block width and clamps used padding to zero.

## Inputs

- [`box.html`](input/box.html) and [`box.css`](input/box.css) — 22 elements covering basic values, percentages, mixed calc, auto, inherit/initial/unset, override order, malformed longhands/shorthands, precedence, scalar multiplication, units, comments, and zero.
- [`box.athbake`](input/box.athbake) — deterministic Box 3 manifest.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected configurations.
- [`wpt/parsing/margin-computed.html`](input/wpt/parsing/margin-computed.html) and [`wpt/parsing/padding-computed.html`](input/wpt/padding-computed.html) — unmodified WPT sources with 8 margin and 13 padding vectors.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — WPT BSD-3-Clause license.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 106 `css/css-box` blobs with reviewed status and Git identities.
- [`box-v1.athb`](golden/box-v1.athb) and [`box-v1.rgba`](golden/box-v1.rgba) — the 14,976-byte package and 640×1000 reference raster.
- [`upstream-margin-v1.athb`](golden/upstream-margin-v1.athb) and [`upstream-padding-v1.athb`](golden/upstream-padding-v1.athb) — statically expanded upstream packages.
- [`browser-box.json`](golden/browser-box.json) and [`browser-box.png`](golden/browser-box.png) — real Brave capture at 640×1000 and DPR 1.
- [`box-v1.json`](golden/box-v1.json) and [`box-manifest.txt`](golden/box-manifest.txt) — reproducible evidence and validation contract.

The WPT JavaScript harness is not executed. Its declaration vectors and independent expected resolved values are extracted and expanded into static HTML/CSS before baking. This transformation is recorded in the evidence.

## Expected behavior

The package contains 41 records, 62 commands, and 42 batches/draw calls. Package FNV-1a is `0x1341D44F`; RGBA FNV-1a is `0x932FA245`. Mixed values retain both Q4 components, so `calc(10% - 40px)` does not collapse into a single scalar. Padding clamps only at used-value resolution; its computed record remains signed.

Malformed declarations are transactional. In particular, a longhand with multiple component values leaves the previous computed value intact. Non-inherited `unset` produces initial zero, while explicit `inherit` preserves the parent's length and percentage components.

## Environment and references

The normative source is [CSS Box Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-box-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-box`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-box), tree `3bffb11377cb204c5ffc5cdd7c071459bbb09422`. Two files are supported through static expansion; 30 remain pending and 74 are excluded with reasons. Inventory FNV-1a is `0x147F3B7D`. Upstream package hashes are `0x045E9337` and `0x7F8C13D6`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×1000 and DPR 1. There are 156 exact computed sides, 18 reviewed `ex`/Q4 deltas, and two auto-side comparisons. One DOM rectangle matches exactly; 21 accumulated block-geometry differences are recorded. Full-raster difference is 287,971 channel bytes.

Complete margin collapsing, font-specific `ex` metrics, complete fragmentation, full WPT execution, and browser-identical layout/rasterization are not claimed.

## Pass criteria

- All 41 records validate values, ordering, owners, kinds, auto masks, C99 lookup, and two sequential reads.
- Used-side calculations, negative-padding clamps, auto distribution in baked layout, malformed-record rejection, and actual pixels pass.
- All 8 margin and 13 padding upstream vectors pass independent C99 checks.
- Repeated bakes are byte-identical; both invalid manifests fail without output.
- Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED` and rejects the package.
- `py -3 tools/box3_evidence.py --bake <athena_bake> --smoke <athena_css3_box_smoke> --upstream-smoke <athena_css3_box_upstream_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_box_smoke athena_css3_box_disabled_smoke athena_css3_box_upstream_smoke --parallel 8
py -3 tools/box3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_box_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_box_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_box" --output-on-failure
```
