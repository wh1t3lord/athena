# 001190 — CSS1 font properties and selector groups

## What is tested

This case validates 27 computed font values and 29 records in optional section 39 version 2. It covers inherited and declared families, family lists and generic families, `normal`, `bold`, numeric weights, `bolder`, `lighter`, explicit `inherit`, `italic`, `oblique`, `small-caps`, selector groups, and invalid declarations.

The CSS1 relative model advances or reduces the inherited numeric weight by 100, clamped to 100–900. `bolder` at 900 remains 900. Three profile deltas are recorded explicitly: `400 → 500`, `700 → 800`, and CSS1-only `font-variant: normal` versus modern `all-small-caps`. The other 24 computed values match Brave exactly.

## Inputs

- [`font.html`](input/font.html) — nested elements with stable IDs for every comparison.
- [`font.css`](input/font.css) — linked declarations for families, weights, style, variant, selector groups, inheritance, and invalid input.
- [`font.athbake`](input/font.athbake) — HTML5 document and CSS1 profile.
- [`browser-font.json`](golden/browser-font.json) — real Brave Browser 159.1.101.68 `getComputedStyle` results at 640×480, DPR 1.
- [`font-v1.athb`](golden/font-v1.athb) — deterministic package with optional section 39 version 2.

The normative references are [CSS1 `font-family`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-family), [`font-weight`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-weight), [`font-style`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-style), and [`font-variant`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-variant).

## Expected behavior

`athena_css1_font` returns an eight-byte record with a 16-bit node index, optional family string ID, numeric weight from 100 to 900, and style/variant flags in the previous reserved field. `athena_css1_font_family` returns the borrowed family string. `athena_css1_font_style` returns the independent style and variant flags. No allocation, runtime parsing, or pointer fixup occurs during matched loading. Package loading uses two sequential reads.

Selector alternatives share one declaration list and use the maximum specificity of the matching list. `GROUP_START` and `PART_LAST` are validated for every alternative, and lookup part indices remain consistent with selector parts.

Disabling feature 51 at runtime rejects the font section. The compile-disabled API returns `ATHENA_STATUS_NOT_COMPILED`. Re-enabling the runtime feature restores direct lookup.

## Pass criteria

- All 27 computed values match the CSS1 oracle with zero unexpected differences.
- Twenty-four values match Brave exactly; all three documented deltas have the recorded Chromium values.
- Repeated bakes are byte-identical and physical preorder is valid.
- C99 smoke validates all values, selector alternatives, borrowed families, two reads, and runtime switches; compile-disabled smoke validates feature removal.
- `tools/css1_font_evidence.py --bake <athena_bake> --check` reports **0 changed files**.
- Input, package, and browser-metadata hashes pass.

## Run

From the repository root with a configured `build/vs26`:

```sh
cmake --build build/vs26 --config Debug --target athena_bake -j 4
py -3 tools/css1_font_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_font_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Complete CSS1 and glyph rasterization are not claimed by this case.
