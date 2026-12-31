# 001243 — CSS Text Decoration Level 3

## What is tested

This case covers decoration lines, styles, colors, underline positions, emphasis shapes/fill/position/color, both shorthands, CSS-wide keywords, invalid-value suppression, and shared text shadows. It validates computed records, actual fragment geometry and pixels, compile/runtime switches, and two sequential reads.

Feature 97 adds 16-byte decoration records in section 95 and 16-byte emphasis records in section 96. Existing 16-byte shadow records remain in section 66 without duplication. C99 lookup and fragment enumeration perform no CSS parsing and allocate no decoration cache.

## Inputs

- [`decor.html`](input/decor.html) and [`decor.css`](input/decor.css) — 20 targets covering solid/double/dotted/dashed/wavy lines, underline positions, every standard emphasis shape/fill, one ASCII string, none, initial, unset, shorthand, RGBA, invalid declarations, and no-lines.
- [`decor.athbake`](input/decor.athbake) — deterministic Text Decor manifest.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected manifest configurations.
- [`wpt/`](input/wpt/) — byte-exact `text-decoration-color.html`, `text-decoration-style-multiple.html`, `text-emphasis-style-001.html`, and `text-shadow/basic.html` inputs.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 747 `css/css-text-decor` blobs with supported/pending/excluded status and Git identities.
- [`decor-v1.athb`](golden/decor-v1.athb) and [`decor-v1.rgba`](golden/decor-v1.rgba) — the 19,520-byte package and reference raster.
- [`upstream-color-v1.athb`](golden/upstream-color-v1.athb), [`upstream-multiple-v1.athb`](golden/upstream-multiple-v1.athb), [`upstream-emphasis-v1.athb`](golden/upstream-emphasis-v1.athb), and [`upstream-shadow-v1.athb`](golden/upstream-shadow-v1.athb) — upstream packages.
- [`browser-decor.json`](golden/browser-decor.json) and [`browser-decor.png`](golden/browser-decor.png) — real Brave capture at 640×480 and DPR 1.
- [`decor-v1.json`](golden/decor-v1.json) and [`decor-manifest.txt`](golden/decor-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The package contains 20 decoration records, 20 emphasis records, and 18 shared shadows. The paint list has 261 commands in 76 batches/draw calls. Double lines produce two fragments; dotted/dashed/wavy use bounded periods. Every standard emphasis shape has a deterministic 5×5 mask. ASCII strings are preserved as computed data but have no rendered mark in this profile.

`unset` produces initial line/style/color because those decoration properties are non-inherited. Underline position and emphasis inherit. The shared shadow is `rgb(128,128,128) 3px 3px 0px` with zero blur.

## Environment and references

The normative source is [CSS Text Decoration Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-text-decor-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-text-decor`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-text-decor), tree `0f12b2aaf19e3bb9bf265f697b5991c31c858259`. Four inputs execute; 481 remain pending and 262 are excluded with reasons. Inventory FNV-1a is `0x32198BB3`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All 20 computed profiles match. All 20 geometry comparisons have explicit line/font metric deltas. The full-raster difference is 14,506 channel bytes.

Complete vertical writing modes, arbitrary string/grapheme emphasis shaping, font-specific decoration metrics, full WPT execution, and browser-identical decoration rasterization are not claimed.

## Pass criteria

- All 20 decoration and 20 emphasis records and 18 shared shadows validate values, ordering, owners, flags, and C99 lookup.
- Solid/double/dotted/dashed/wavy fragment counts, standard emphasis masks, and actual line pixels match the executable expectations.
- All four upstream packages pass their independent color/style/emphasis/shadow assertions.
- Repeated bakes are byte-identical; both invalid manifests fail without output; malformed records are rejected.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/decor3_evidence.py --bake <athena_bake> --smoke <athena_css3_text_decor_smoke> --upstream-smoke <athena_css3_text_decor_upstream_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_text_decor_smoke athena_css3_text_decor_disabled_smoke athena_css3_text_decor_upstream_smoke --parallel 8
py -3 tools/decor3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_text_decor_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_text_decor_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_text_decor" --output-on-failure
```
