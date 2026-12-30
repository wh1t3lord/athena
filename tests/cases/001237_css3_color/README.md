# 001237 — CSS Color Level 3

## What is tested

This case covers integer and percentage `rgb()`, `rgba()`, `hsl()`, `hsla()`, hexadecimal and named colors, `transparent`, `currentColor`, and `inherit`/`initial`/`unset`. It checks final foreground/background RGBA8 values, source formats, alpha flags, inheritance, malformed records, and invalid color syntax.

Feature 92 adds 16-byte records in section 87. Records contain node, declaration, property, format, bit flags, and canonical RGBA8 values. Foreground and background records are sorted by node and property, so C99 lookup does not reparse CSS or reconstruct computed style.

## Inputs

- [`color.html`](input/color.html) and [`color.css`](input/color.css) — thirteen foreground/background targets across all supported formats and defaulting states.
- [`color.athbake`](input/color.athbake) and [`invalid.athbake`](input/invalid.athbake) — valid and invalid manifests.
- [`invalid-color.css`](input/invalid-color.css) and [`invalid-color.athbake`](input/invalid-color.athbake) — malformed `rgba()` missing its alpha operand.
- [`wpt/`](input/wpt/) — five byte-exact upstream files at WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`; four execute and one remains pending.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 568 `css/css-color/` blobs with supported/pending/excluded status and Git identities.
- [`color-v1.athb`](golden/color-v1.athb) — 7,424-byte, 25-section package with FNV-1a `0x95BA9302`.
- [`color-v1.rgba`](golden/color-v1.rgba) — reference RGBA with FNV-1a `0xB0C1F775`.
- [`browser-color.json`](golden/browser-color.json) and [`browser-color.png`](golden/browser-color.png) — real Brave capture at 640×480 and DPR 1.
- [`color-v1.json`](golden/color-v1.json) and [`color-manifest.txt`](golden/color-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The package contains 47 DOM nodes, 15 rules, 32 declarations, 32 color records, 15 boxes, 12 text runs, and 12 glyphs. Reference rendering produces 22 commands in 18 batches and 18 draw calls under the existing clip-boundary policy.

`rgb(0%,50%,100%)` becomes `0x0080FFFF`. Alpha values 0.5 and 0.25 become 128 and 64. HSL dark green becomes `0x008000FF`, HSL blue becomes `0x0000FFFF`, and HSLA preserves its RGB channels and alpha. Transparent records have zero RGBA and the alpha flag.

`background-color: currentColor` uses the element foreground. Inherited `currentColor` is evaluated against the inheriting element's own foreground rather than copying the parent's background. `initial` produces black foreground and transparent background; `unset` preserves foreground inheritance and resets background.

The four upstream inputs cover integer RGB, integer RGBA, basic HSL, and inherited currentColor. `t425-hsla-basic-a.xht` remains pending because its layout uses `em` dimensions outside this color-focused profile; the main fixture covers HSLA independently.

## Environment and references

The normative source is [CSS Color Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-color-3/Overview.html), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-color`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-color), tree `54afdc6e0a8bd3bbb5f4e4089c79f5107cc3758b`. Four inputs execute in the HTML5 color profile; 344 remain pending and 220 reference/support/metadata and Color 4 gamut/mix/light-dark files are excluded with reasons.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All 13 foreground and 13 background computed colors match. The full-raster difference is 11,682 channel bytes, so browser-identical pixels are not claimed.

## Pass criteria

- All 32 section 87 records validate with correct property/declaration IDs, sorted order, formats, flags, and RGBA values.
- Thirteen foreground/background pairs match layout and Brave.
- Four WPT inputs execute with exact text/background colors and currentColor inheritance.
- Repeated bakes are byte-identical; both invalid manifests fail without output; physical preorder is valid.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/css3_color_evidence.py --bake <athena_bake> --smoke <athena_css3_color_smoke> --check` reports zero changed files.

Complete CSS Color 3, Color 4 gamut and color spaces, full WPT execution, and browser-identical rendering are not claimed.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_color_smoke athena_css3_color_disabled_smoke --parallel 8
py -3 tools/css3_color_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_color_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_color_(smoke|disabled_smoke|corpus)$" --output-on-failure
```
