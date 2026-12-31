# 001241 — CSS Fonts Level 3

## What is tested

This case covers `font-kerning`, `font-synthesis`, and `font-feature-settings`: automatic/normal/disabled kerning, weight/style synthesis combinations, inheritance and CSS-wide keywords, four-ASCII OpenType tags, `on`/`off`/integer values, duplicate replacement, and low-level `kern` precedence. It validates computed records, actual pair advances, and synthetic bold/oblique pixels.

Feature 95 adds 16-byte computed records in section 91 and 12-byte packed feature records in section 92. Each font record links to a contiguous feature range. Tags are packed big-endian and sorted by node/tag; duplicate source tags are replaced by the last value. C99 lookup performs no CSS parsing and allocates no shaping cache.

## Inputs

- [`fonts.html`](input/fonts.html) and [`fonts.css`](input/fonts.css) — nine text runs covering inherit, none, weight/style-only, duplicate tags, low-level disable, initial, and unset.
- [`fonts.athbake`](input/fonts.athbake) — the deterministic Font3 manifest.
- [`invalid-feature.css`](input/invalid-feature.css) and [`invalid-feature.athbake`](input/invalid-feature.athbake) — rejection of a tag longer than four characters.
- [`invalid-comma.css`](input/invalid-comma.css) and [`invalid-comma.athbake`](input/invalid-comma.athbake) — rejection of a missing comma between feature values.
- [`wpt/font-kerning-01.html`](input/wpt/font-kerning-01.html) — the byte-exact upstream `@supports` green-square input.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 2,539 `css/css-fonts` blobs with supported/pending/excluded status and Git identities.
- [`fonts-v1.athb`](golden/fonts-v1.athb) and [`fonts-v1.rgba`](golden/fonts-v1.rgba) — the 8,640-byte, 26-section package and reference raster.
- [`upstream-kerning-v1.athb`](golden/upstream-kerning-v1.athb) and [`upstream-kerning-v1.rgba`](golden/upstream-kerning-v1.rgba) — the 5,248-byte upstream package and raster.
- [`browser-fonts.json`](golden/browser-fonts.json) and [`browser-fonts.png`](golden/browser-fonts.png) — real Brave capture at 640×480 and DPR 1.
- [`fonts-v1.json`](golden/fonts-v1.json) and [`fonts-manifest.txt`](golden/fonts-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The package contains nine font records and ten feature records. Text produces 45 commands in one batch and one draw call. The 27 two-glyph runs check `AV`, `To`, and `Wa`: enabled kerning advances are 7px, disabled advances are 8px. A low-level `kern` value overrides `font-kerning`, and the last duplicate tag wins.

The reference font has a bounded kerning table for those pairs and one normal face. Requested bold with `synthesis: weight` adds a 1px pass; requested italic/oblique with `synthesis: style` applies a bounded shear. `synthesis: none` selects the normal face. Other OpenType tags are preserved as computed data but have no effect when the reference font lacks those features.

The upstream input executes through the real Conditional Rules binary path. `font-kerning: auto` is supported, `bogus` is rejected by the lookup, and the target square is green with no red. It produces 22 commands in two batches.

## Environment and references

The normative source is [CSS Fonts Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-fonts-3/Overview.html), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-fonts`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-fonts), tree `e2af7218fa8d475c9aad6dcc7f7f95175eff7a06`. One input executes; 637 remain pending and 1,901 are excluded with reasons. Inventory FNV-1a is `0x76C84B3C`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All nine computed profiles and all nine geometry records match. Modern Chromium additionally reports `small-caps` for initial `font-synthesis`; this is recorded as one revision delta from the documented CSS3 `weight style` profile. Full-raster difference is 13,185 channel bytes, so browser-identical pixels are not claimed.

## Pass criteria

- All nine computed records and ten packed features validate ranges, links, ordering, flags, and C99 lookup.
- All 27 pair runs have exact enabled/disabled advances; synthetic bold/oblique metrics match `108/80/108/84` dark pixels and 11/9/11/11 maximum X.
- The upstream square is exactly green; Conditional Rules return local and effective matches.
- Repeated bakes are byte-identical; both invalid manifests fail without output; malformed records are rejected.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/font3_evidence.py --bake <athena_bake> --smoke <athena_css3_fonts_smoke> --upstream-smoke <athena_css3_fonts_upstream_smoke> --check` reports zero changed files.
- D3D11 reports `UNSUPPORTED_FEATURE` for the new font profile.

Complete CSS Fonts Level 3, arbitrary font formats and shaping, ligatures, full WPT execution, and browser-identical glyph rasterization are not claimed.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_fonts_smoke athena_css3_fonts_disabled_smoke athena_css3_fonts_upstream_smoke --parallel 8
py -3 tools/font3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_fonts_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_fonts_upstream_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_fonts" --output-on-failure
```
