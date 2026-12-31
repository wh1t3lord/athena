# 001240 — CSS3 visual acceptance

## What is tested

This case verifies one combined Color3, Background3, and Borders3 document. It checks feature-bit composition, independent runtime switches, canonical color records, layered backgrounds, rounded gradients, solid rounded borders, outer shadows, and deterministic reference RGBA. It links the focused evidence rather than duplicating the individual module conformance cases.

## Inputs

- [`acceptance.html`](input/acceptance.html) and [`acceptance.css`](input/acceptance.css) — one target with foreground/background colors, a linear gradient, an 8px rounded border, and an outer shadow.
- [`acceptance.athbake`](input/acceptance.athbake) — the combined `color3`, `background3`, and `border3` manifest.
- [`acceptance-v1.athb`](golden/acceptance-v1.athb) and [`acceptance-v1.rgba`](golden/acceptance-v1.rgba) — the 3,200-byte, 28-section package and reference raster.
- [`../001237_css3_color/golden/color-v1.json`](../001237_css3_color/golden/color-v1.json), [`../001238_css3_background/golden/background-v1.json`](../001238_css3_background/golden/background-v1.json), and [`../001239_css3_borders/golden/borders-v1.json`](../001239_css3_borders/golden/borders-v1.json) — linked focused evidence, WPT inventories, and Brave captures.

## Expected behavior

The optional feature bitmap is 28,672: Color3 4,096, Background3 8,192, and Border3 16,384 in the second extension word. The package contains ten computed color records, two background layers, one radius record, one shadow record, and five commands in five batches and five draw calls.

Disabling Border3 at runtime rejects radius lookup while Background3 and Color3 lookups continue to succeed. Rounded gradient sampling uses the same inner radius as the solid background. The border, gradient, and outer shadow pixels are checked exactly.

## Environment and references

The combined fixture uses the same pinned CSS Color/Backgrounds specification revisions and Brave 159.1.101.68 environment as the linked cases. The package has FNV-1a `0x0A6CAC92`; RGBA has FNV-1a `0x016FB9C5`. Registry links cover only implemented properties; other CSS3 properties and unexecuted WPT inputs remain pending.

## Pass criteria

- Two sequential C99 reads open 28 sections with the exact feature bitmap.
- Color, background, radius, and shadow APIs return their canonical records.
- Runtime switches are independent; compile-off modules reject their own sections.
- The border pixel is `0x102030FF`, the gradient sample is `0x030405FF`, and the shadow sample is `0x040506FF`.
- Repeated bakes and the shared Border3 evidence generator report zero changed files.

Complete CSS3, full WPT execution, and browser-identical rendering are not claimed.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_visual_acceptance_smoke --parallel 8
build/vs26/Debug/athena_css3_visual_acceptance_smoke.exe tests/cases/001240_css3_visual_acceptance/golden/acceptance-v1.athb
py -3 tools/border3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_borders_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_borders_upstream_smoke.exe --acceptance-smoke build/vs26/Debug/athena_css3_visual_acceptance_smoke.exe --check
```
