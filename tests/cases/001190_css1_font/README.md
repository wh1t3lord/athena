# 001190 — CSS1 font properties and selector groups

## What is tested

This case validates 70 computed font values and 72 records in each of optional sections 39 version 2, 40 version 1, and 41 version 1. It covers inherited and declared families, numeric and relative weights, style, variant, absolute and relative sizes, CSS length units, percentages, unitless zero, shorthand expansion, line-height, selector groups, repeated declarations, `!important`, and invalid input.

The CSS1 relative-weight model changes the inherited numeric weight by 100 and clamps it to 100–900. Font sizes use a fixed UA table of 9, 10, 13, 16, 18, 24, and 32 px; `smaller` and `larger` select adjacent entries. The bounded `ex` fallback is half of the parent font size. Relative declarations retain the parent's precise value during cascade; binary records store 1/16 CSS-pixel sizes.

`font` resets and expands style, variant, weight, size, line-height, and family independently. Every longhand keeps its own cascade priority, including `!important`. `/line-height` accepts the CSS1 forms. A numeric line height passes its factor to children, while lengths and percentages pass the computed length. Relative line heights use the final precise font size of the element.

Seven profile deltas are recorded explicitly: three relative-weight mappings, CSS1-only `font-variant: normal` versus modern `all-small-caps`, Chromium's 1.2 scaling for `smaller` and `larger`, and its font-metric value for `ex`. The other 63 values match Brave exactly. The generic-family fixture specifies 16 px so its family comparison is independent of Chromium's fixed-pitch default size preference.

## Inputs

- [`font.html`](input/font.html) — nested elements with stable IDs for every comparison.
- [`font.css`](input/font.css) — declarations for longhands, shorthand, selector groups, cascade order, `!important`, inheritance, and invalid input.
- [`font.athbake`](input/font.athbake) — HTML5 document and CSS1 profile.
- [`browser-font.json`](golden/browser-font.json) — real Brave Browser 159.1.101.68 `getComputedStyle` results at 640×480, DPR 1.
- [`font-v1.athb`](golden/font-v1.athb) — deterministic 40,640-byte package with optional sections 39 version 2, 40 version 1, and 41 version 1.

The normative references are CSS1 [`font-family`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-family), [`font-weight`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-weight), [`font-style`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-style), [`font-variant`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-variant), [`font-size`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-size), [`font`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font), and [`line-height`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#line-height).

## Expected behavior

`athena_css1_font` returns family, weight, and style/variant flags. `athena_css1_font_size` returns `size_q4` in 1/16 CSS-pixel units. `athena_css1_line_height` returns an eight-byte record containing used `height_q4`, inherited `number_q8`, and kind flags: normal, resolved length, or numeric factor. All three sections contain 72 deterministic eight-byte records with validated ownership and flags.

Shorthand family text is interned while parsing CSS. Layout uses the computed line height for block and inline frames, including zero-height lines. Zero font sizes are accepted by layout validation only when versioned section 40 is present. Matched loading performs two sequential reads without allocation, parsing, or pointer fixups.

Selector alternatives share one declaration list and use maximum list specificity. Disabling feature 51 at runtime rejects any of the three font sections. Compile-disabled APIs return `ATHENA_STATUS_NOT_COMPILED`; re-enabling the runtime feature restores direct lookup.

## Pass criteria

- All 70 computed values match the CSS1 oracle with zero unexpected differences.
- Sixty-three values match Brave exactly; all seven documented deltas have the recorded Chromium values.
- Numeric factor inheritance, per-longhand `!important`, post-shorthand overrides, and final-size relative line heights pass.
- C99 smoke validates section 41 and eight block heights, including 28.8125 px and zero; compile-disabled smoke validates feature removal.
- Repeated bakes are byte-identical and physical preorder is valid.
- `tools/css1_font_evidence.py --bake <athena_bake> --check` reports **0 changed files**.
- Input, package, and browser-metadata hashes pass.

## Run

From the repository root with a configured `build/vs26`:

```sh
cmake --build build/vs26 --config Debug --target athena_bake -j 4
py -3 tools/css1_font_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_font_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Complete CSS1 and glyph rasterization are outside this case's support claim.
