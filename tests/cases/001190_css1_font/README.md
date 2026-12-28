# 001190 — CSS1 font-family and font-weight

## What is tested

This case validates the CSS1 computed font cascade with 17 element IDs. It covers inherited and declared families, family lists and generic families, `normal`, `bold`, numeric weights, `bolder`, `lighter`, explicit `inherit`, and an invalid out-of-range declaration. The package contains **19 eight-byte font records** in optional section 39.

The CSS1 relative model advances or reduces the inherited numeric weight by 100, clamped to 100–900. `bolder` at 900 remains 900. Two values intentionally differ from Chromium's computed mapping: `400 → 500` and `700 → 800`. These are recorded as **two CSS1 profile deltas**, not hidden mismatches. The other 15 computed values match Brave exactly.

## Inputs

- [`font.html`](input/font.html) — nested elements with stable IDs for every comparison.
- [`font.css`](input/font.css) — linked declarations for families, numeric and relative weights, inheritance, and invalid input.
- [`font.athbake`](input/font.athbake) — HTML5 document and CSS1 profile.
- [`browser-font.json`](golden/browser-font.json) — real Brave Browser 159.1.101.68 `getComputedStyle` results at 640×480, DPR 1.
- [`font-v1.athb`](golden/font-v1.athb) — deterministic package with optional section 39.

The normative references are [CSS1 `font-family`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-family) and [CSS1 `font-weight`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#font-weight).

## Expected behavior

`athena_css1_font` returns an eight-byte record with a 16-bit node index, optional family string ID, and numeric weight from 100 to 900. `athena_css1_font_family` returns the borrowed family string, using `"Times New Roman"` for the default. No allocation, runtime parsing, or pointer fixup occurs during matched loading. Package loading uses two sequential reads.

Disabling feature 51 at runtime rejects the font section. The compile-disabled API returns `ATHENA_STATUS_NOT_COMPILED`. Re-enabling the runtime feature restores direct lookup.

## Pass criteria

- All 17 computed values match the CSS1 oracle with zero unexpected differences.
- Fifteen values match Brave exactly; the two documented numeric-step deltas have the recorded Chromium values.
- Repeated bakes are byte-identical and physical preorder is valid.
- C99 smoke validates all relative values, borrowed families, two reads, and runtime switches; compile-disabled smoke validates feature removal.
- `tools/css1_font_evidence.py --bake <athena_bake> --check` reports **0 changed files**.
- Input, package, and browser-metadata hashes pass.

## Run

From the repository root with a configured `build/vs26`:

```sh
cmake --build build/vs26 --config Debug --target athena_bake -j 4
py -3 tools/css1_font_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_font_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

This is a computed-font slice. Complete CSS1 and glyph rasterization are not claimed by this case.
