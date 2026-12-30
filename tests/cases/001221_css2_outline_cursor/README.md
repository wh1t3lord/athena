# 001221 — CSS2 outline and cursor

## What is tested

This case validates every CSS2 `outline-style` (`none`, `dotted`, `dashed`, `solid`, `double`, `groove`, `ridge`, `inset`, `outset`), width keywords and lengths, `invert`, `currentColor`, direct colors, shorthand, `inherit`, hidden/zero suppression, all 17 CSS2 cursor keywords, and `url()` fallback. It also checks that outlines expand only paint geometry and never change layout boxes.

Stable features 80 and 81, `ATHENA_FEATURE_CSS_2_OUTLINE` and `ATHENA_FEATURE_CSS_2_CURSOR`, have independent default-on compile macros and extended runtime switches. Section 54 advertises optional words `0,3` for features 80/81. Section 73 stores 21 12-byte outline records; section 74 stores 21 4-byte cursor records.

## Inputs

- [`outline.html`](input/outline.html) — seventeen outline/cursor targets with one direct text run per target except the parent container.
- [`outline.css`](input/outline.css) — all outline styles, invert/currentColor, shorthand, inheritance, hidden/zero suppression, and cursor values.
- [`outline.athbake`](input/outline.athbake) — independent CSS2 outline and cursor opt-ins.
- [`invalid.athbake`](input/invalid.athbake) — rejected outline directive with an unexpected argument.
- [`outline-v1.athb`](golden/outline-v1.athb) — 49,728-byte package with 26 sections and FNV-1a `0x0B8DFF0A`.
- [`browser-outline.json`](golden/browser-outline.json) and [`browser-outline.png`](golden/browser-outline.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`, with computed outline/cursor styles and Range metrics.
- [`outline-v1.rgba`](golden/outline-v1.rgba) — deterministic reference output with FNV-1a `0xED881079`.
- [`outline-v1.json`](golden/outline-v1.json) and [`outline-manifest.txt`](golden/outline-manifest.txt) — aggregate evidence and identities.

Normative references are CSS2 [`outline`](https://www.w3.org/TR/1998/REC-CSS2-19980512/ui.html#propdef-outline), [`outline-width`](https://www.w3.org/TR/1998/REC-CSS2-19980512/ui.html#propdef-outline-width), [`outline-style`](https://www.w3.org/TR/1998/REC-CSS2-19980512/ui.html#propdef-outline-style), [`outline-color`](https://www.w3.org/TR/1998/REC-CSS2-19980512/ui.html#propdef-outline-color), and [`cursor`](https://www.w3.org/TR/1998/REC-CSS2-19980512/ui.html#propdef-cursor).

## Expected behavior

The first nine targets cover all outline styles with independent widths and colors. The solid target uses `invert`, producing black paint in the CSS2 profile. The shorthand target is dashed at 1px. The inherited child reproduces the parent's 1px solid color. Hidden style and zero width produce no outline commands.

All 17 cursor values map to compact numeric lookups. The dotted target carries `url("missing.cur"), crosshair`, so its record is `crosshair` with `ATHENA_CSS2_CURSOR_URI_FALLBACK`. Core does not require a native cursor resource or OS window.

The package has 49 DOM nodes, 19 rules, 20 boxes, 16 text runs/glyphs, 1,306 commands, and 21 batches/draw calls. Brave matches 43 of 51 outline width/style/color values, all 17 cursor values, all 72 owner-rectangle components, all 16 codepoints and all 16 glyph-X positions. Three deltas come from explicit `invert` shorthand; five more are the CSS2 initial `outline-color:invert`, which Chromium replaces with `currentColor`. Sixteen glyph-Y positions differ because of fallback font and Range metrics. Raster comparison reports 22,883 different pixels and does not claim identical contours.

## Pass criteria

- Every outline/cursor lookup matches width, style, RGBA, flags, and numeric cursor value.
- Fragment generation covers all outline styles and rejects `hidden`; outline commands preserve owner layout rectangles.
- Repeated bakes are byte-identical; invalid directives fail without output; legacy manifests omit sections 54, 73, and 74.
- C99 default and compile-disabled smoke cover malformed records, independent runtime switches, two sequential reads, and `NOT_COMPILED` behavior.
- `tools/css2_outline_evidence.py --bake <athena_bake> --smoke <athena_css2_outline_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_outline_smoke athena_css2_outline_disabled_smoke -j 4
py -3 tools/css2_outline_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_outline_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_outline_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
