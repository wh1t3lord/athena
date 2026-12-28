# 001190 — CSS1 font properties and selector groups

## What is tested

This case validates 51 computed font values and 53 records in each of optional sections 39 version 2 and 40 version 1. It covers inherited and declared families, family lists and generic families, numeric and relative weights, style, variant, selector groups, absolute and relative font sizes, CSS length units, percentages, unitless zero, explicit `inherit`, repeated declarations, and invalid input.

The CSS1 relative-weight model changes the inherited numeric weight by 100 and clamps it to 100–900. Font sizes use a fixed UA table of 9, 10, 13, 16, 18, 24, and 32 px; `smaller` and `larger` select adjacent entries. The bounded `ex` fallback is half of the parent font size. Every relative declaration uses the parent's computed size, even when an earlier declaration on the same element specified another size.

Six profile deltas are recorded explicitly: two relative weights, CSS1-only `font-variant: normal` versus modern `all-small-caps`, Chromium's 1.2 scaling for `smaller` and `larger`, and its font-metric value for `ex`. The other 45 values match Brave exactly. The generic-family fixture specifies 16 px so its family comparison is independent of Chromium's fixed-pitch default size preference.

## Inputs

- [`font.html`](input/font.html) — nested elements with stable IDs for every comparison.
- [`font.css`](input/font.css) — linked declarations for all supported font longhands, selector groups, cascade order, inheritance, and invalid input.
- [`font.athbake`](input/font.athbake) — HTML5 document and CSS1 profile.
- [`browser-font.json`](golden/browser-font.json) — real Brave Browser 159.1.101.68 `getComputedStyle` results at 640×480, DPR 1.
- [`font-v1.athb`](golden/font-v1.athb) — deterministic 25,792-byte package with optional sections 39 version 2 and 40 version 1.

The normative references are CSS1 [`font-family`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-family), [`font-weight`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-weight), [`font-style`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-style), [`font-variant`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-variant), and [`font-size`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-size).

## Expected behavior

`athena_css1_font` returns an eight-byte record with a 16-bit node index, optional family string ID, numeric weight, and style/variant flags. `athena_css1_font_size` returns an eight-byte section 40 record whose `size_q4` stores 1/16 CSS-pixel units; both reserved fields are zero. The family API returns a borrowed string, and the style API returns independent flags. Matched loading performs two sequential reads without allocation, parsing, or pointer fixups.

Selector alternatives share one declaration list and use the maximum specificity of the list. `GROUP_START` and `PART_LAST` are validated for every alternative, and lookup part indices remain consistent with selector parts.

Disabling feature 51 at runtime rejects either font section. Compile-disabled APIs return `ATHENA_STATUS_NOT_COMPILED`; re-enabling the runtime feature restores direct lookup.

## Pass criteria

- All 51 computed values match the CSS1 oracle with zero unexpected differences.
- Forty-five values match Brave exactly; all six documented deltas have the recorded Chromium values.
- Both sections contain 53 deterministic eight-byte records with valid node ownership and reserved fields.
- Repeated bakes are byte-identical and physical preorder is valid.
- C99 smoke validates values, selector alternatives, borrowed families, cascade baselines, two reads, and runtime switches; compile-disabled smoke validates feature removal.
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
