# 001191 — CSS1 color and background-color

## What is tested

This case validates 36 elements and 38 records in optional section 42 version 1. It covers all 16 CSS1 named colors, `#rgb`, `#rrggbb`, integer and percentage `rgb()` channels, whitespace, clamping, foreground inheritance, background initial/inherit behavior, transparent backgrounds, and invalid declaration suppression.

`color: transparent` is rejected by the CSS1 profile and preserves the preceding red declaration; Chromium accepts it and computes transparent black. This is the sole profile delta. The other 35 foreground/background pairs match Brave exactly.

Nineteen empty colored blocks provide independent render samples. The test compares each block's center pixel in Athena's reference RGBA output and Brave's `fromSurface=true` capture, avoiding glyph rasterization and UA layout differences.

## Inputs

- [`color.html`](input/color.html) — standards-mode document with stable IDs and empty colored blocks.
- [`color.css`](input/color.css) — named, hex, RGB, inheritance, transparent, clamping, and invalid declarations.
- [`color.athbake`](input/color.athbake) — HTML5 document, CSS1 profile, and `css1-color` compatibility directive.
- [`browser-color.json`](golden/browser-color.json) — Brave Browser 159.1.101.68 computed styles and DOMRects at 640×480, DPR 1.
- [`browser-color.png`](golden/browser-color.png) — real Brave capture with `fromSurface=true` and pinned SHA-256.
- [`color-v1.athb`](golden/color-v1.athb) — deterministic 14,400-byte package.
- [`color-v1.rgba`](golden/color-v1.rgba) — Athena reference RGBA output, 640×480.

Normative references are CSS1 [`color`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#color), [`background-color`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#background-color), and [color units](https://www.w3.org/TR/2008/REC-CSS1-20080411/#color-units).

## Expected behavior

`athena_css1_color` returns a 12-byte record containing a 16-bit node index, zeroed reserved field, and two RGBA8 values. Named colors and RGB channels use the same `RRGGBBAA` representation as the reference renderer. Feature 52 has independent compile-time and runtime switches.

Foreground inherits by default. Background starts transparent and is not inherited implicitly; explicit `inherit` uses the parent background. Integer RGB channels clamp to 0–255 and percentage channels clamp to 0–100%, with 50% rounding to 128. Malformed declarations do not override earlier valid values. Existing profiles retain their previous color paths.

Package loading performs two sequential reads. C99 smoke validates every computed pair, layout box, background sample, and runtime switch. The compile-disabled API returns `ATHENA_STATUS_NOT_COMPILED`.

## Pass criteria

- All 36 computed pairs match the CSS1 oracle; 35 match Brave and the transparent-color delta is exact.
- Section 42 contains 38 valid 12-byte records with no duplicates.
- All 19 center-pixel samples match between Athena, Brave, and the RGBA8 oracle.
- Repeated bakes are byte-identical and physical preorder is valid.
- Reference RGBA, browser PNG SHA-256, input hashes, and metadata hashes pass.
- `tools/css1_color_evidence.py --bake <athena_bake> --smoke <athena_css1_color_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_color_smoke athena_css1_color_disabled_smoke -j 4
py -3 tools/css1_color_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_color_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_color_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Complete CSS1 and browser-identical glyph rasterization are outside this case's support claim.
