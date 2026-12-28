# 001194 — CSS1 background shorthand

## What is tested

This case validates eight elements and ten records in each of sections 42 and 43 version 1. It covers full shorthand, `none` reset, per-longhand `!important`, declarations after shorthand, color-only values, repeat with offsets, and invalid shorthand suppression.

The full example combines a hex color, embedded URL, `no-repeat`, `fixed`, and `right bottom`. Reset restores transparent color, no image, repeat on both axes, scroll, and zero percentage positions. Important color/image declarations survive a non-important shorthand. Subsequent longhands replace only their own values. All eight computed results match Brave exactly.

The package contains 72 commands, eight batches, four clips, and eight draw calls. Fourteen pixel assertions compare Athena reference RGBA with Brave's `fromSurface=true` capture, including reset output, important color, fixed viewport clipping, and repeat offsets.

## Inputs

- [`shorthand.html`](input/shorthand.html) — standards-mode document with stable IDs and 64×16 blocks.
- [`shorthand.css`](input/shorthand.css) — full/reset/important/after/color/repeat/invalid declarations.
- [`shorthand.athbake`](input/shorthand.athbake) — HTML5 document, CSS1 profile, `css1-color` and `css1-background` directives, embedded BMP, and dependency graph.
- [`pixel.bmp`](input/pixel.bmp) — 1×1 image with RGBA `0x40C080FF`.
- [`browser-shorthand.json`](golden/browser-shorthand.json) — Brave Browser 159.1.101.68 background values and DOMRects at 640×480, DPR 1.
- [`browser-shorthand.png`](golden/browser-shorthand.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`shorthand-v1.athb`](golden/shorthand-v1.athb) — deterministic 6,656-byte package.
- [`shorthand-v1.rgba`](golden/shorthand-v1.rgba) — Athena reference RGBA output.

The normative reference is CSS1 [`background`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#background).

## Expected behavior

The shorthand resets background color, image, repeat, attachment, and position before applying tokens in any order. Each expanded longhand keeps an independent cascade priority, including `!important`. URLs and other tokens are interned during CSS parsing; matched lookup uses numeric IDs and two sequential reads.

`none` resets every component. An invalid token rejects the entire shorthand without partially modifying prior declarations. A later longhand updates only its own value. Feature 52 and feature 53 reject their respective sections when disabled, and compile-disabled APIs return `ATHENA_STATUS_NOT_COMPILED`. A bake without directives omits both sections.

## Pass criteria

- All eight shorthand results match the CSS1 oracle and Brave with zero differences.
- Reset, important, after-shorthand, color-only, repeat-offset, and invalid cases pass.
- The package contains 72 valid commands, eight batches, four clips, and eight draw calls.
- All 14 pixel assertions match Athena and Brave.
- Repeated bakes are byte-identical and physical preorder is valid.
- C99 smoke validates records, geometry, pixels, two reads, and independent runtime switches; compile-disabled smoke validates feature removal.
- `tools/css1_shorthand_evidence.py --bake <athena_bake> --smoke <athena_css1_shorthand_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_shorthand_smoke athena_css1_shorthand_disabled_smoke -j 4
py -3 tools/css1_shorthand_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_shorthand_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_shorthand_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Additional codecs and complete CSS1 are outside this case's support claim.
