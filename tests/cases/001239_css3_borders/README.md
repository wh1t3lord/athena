# 001239 — CSS Borders Level 3

## What is tested

This case covers `border-radius` and all four corner longhands, uniform and elliptical radii, percentage resolution against the border box, radius scaling, solid rounded borders, and `box-shadow` with outer/inner layers, signed offsets, blur, spread, omitted/current colors, `none`, `inherit`, `initial`, and `unset`.

Feature 94 adds 64-byte radius records in section 89 and 28-byte shadow records in section 90. Radius records contain the node/declaration links, source flags, used corner radii, solid-side bits, used border widths, and side colors. Shadow records contain node/declaration/layer links, inset/alpha/currentColor flags, offsets, blur, spread, and RGBA8. C99 lookup reads these records without reparsing CSS or rebuilding computed style.

## Inputs

- [`borders.html`](input/borders.html) and [`borders.css`](input/borders.css) — six used-radius records and six shadow records covering uniform, inherited, elliptical, percentage, longhand, scaled, and cascaded initial/unset/default styles.
- [`borders.athbake`](input/borders.athbake) — the deterministic Background3/Border3 manifest.
- [`invalid-shadow.css`](input/invalid-shadow.css) and [`invalid-shadow.athbake`](input/invalid-shadow.athbake) — negative blur rejection.
- [`invalid-shadow-count.css`](input/invalid-shadow-count.css) and [`invalid-shadow-count.athbake`](input/invalid-shadow-count.athbake) — rejection of five length operands.
- [`wpt/box-shadow-border-radius-001.html`](input/wpt/box-shadow-border-radius-001.html) — byte-exact upstream 50% radius with a 149px spread.
- [`wpt/background-clip-padding-box-with-border-radius.html`](input/wpt/background-clip-padding-box-with-border-radius.html) — byte-exact upstream padding-box corner shaping.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — the complete 1,161-file inventory with three supported inputs across Background3/Border3, 703 pending, and 455 excluded entries.
- [`borders-v1.athb`](golden/borders-v1.athb) and [`borders-v1.rgba`](golden/borders-v1.rgba) — the 5,952-byte, 27-section package and reference raster.
- [`upstream-shadow-v1.athb`](golden/upstream-shadow-v1.athb) and [`upstream-clip-v1.athb`](golden/upstream-clip-v1.athb) — executed upstream packages and their RGBA companions.
- [`browser-borders.json`](golden/browser-borders.json) and [`browser-borders.png`](golden/browser-borders.png) — real Brave capture at 640×480 and DPR 1.
- [`borders-v1.json`](golden/borders-v1.json) and [`borders-manifest.txt`](golden/borders-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The main package contains 12 commands in 10 batches and 10 draw calls. Adjacent compatible outer shadows share batches. Used percentages resolve against the actual border box; oversized radii are scaled uniformly. Border-style `none` has zero used width. Padding and content clipping subtract the corresponding border/padding insets and reduce inner radii independently on each axis.

Outer shadows are painted below the element background and clipped out of the original border shape. Inner shadows are painted above the background and below the border, inside the padding shape. Multiple layers are emitted back-to-front so the first CSS shadow remains on top. Background-only clips do not clip outer shadows or the border itself. The defaulting rule exercises both `initial` keywords, `unset` on both properties, and `none` before the final `unset` declarations produce zero radii and no shadow.

The upstream shadow package contains two commands and validates a 300px circular silhouette. The upstream clip package contains 31 commands in seven batches and verifies two green rounded squares with no red pixels. Reference blur uses the documented linear signed-edge coverage profile; browser-identical filtering is not claimed.

## Environment and references

The normative source is [CSS Backgrounds and Borders Module Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-backgrounds-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

Both WPT inputs come from revision `4ad746aa56904f76f7ae069c404c66de1e30564d`, tree `3aa5ec6e3fa55acf5eb743ef321aa67284bd6ee4`, and match their upstream Git blob identities. The combined inventory has FNV-1a `0x2506EDD8`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All eight radius/shadow styles and all eight geometry records match exactly. The full-raster difference is 5,409 channel bytes, so browser-identical pixels are not claimed.

## Pass criteria

- All six radius and six shadow records validate ranges, ordering, flags, used dimensions, side widths/colors, and C99 lookup.
- Main center/border/shadow pixels, the upstream circle, and upstream green/no-red geometry match exact expectations.
- Repeated bakes are byte-identical; both invalid manifests fail without output; malformed binary records are rejected.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/border3_evidence.py --bake <athena_bake> --smoke <athena_css3_borders_smoke> --upstream-smoke <athena_css3_borders_upstream_smoke> --acceptance-smoke <athena_css3_visual_acceptance_smoke> --check` reports zero changed files.
- D3D11 rejects the new procedural operations with `UNSUPPORTED_FEATURE`.

Complete Backgrounds and Borders Level 3, border-image, arbitrary gradient/shadow syntax, browser-identical antialiasing/filtering, full WPT execution, and browser-identical rendering are not claimed.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_borders_smoke athena_css3_borders_disabled_smoke athena_css3_borders_upstream_smoke athena_css3_visual_acceptance_smoke --parallel 8
py -3 tools/border3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_borders_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_borders_upstream_smoke.exe --acceptance-smoke build/vs26/Debug/athena_css3_visual_acceptance_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_(borders|borders_upstream|visual_acceptance)" --output-on-failure
```
