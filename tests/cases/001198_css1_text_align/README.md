# 001198 — CSS1 text-align

## What is tested

This case validates 14 block-container elements, 16 records in optional section 47 version 1, 52 text runs, and 87 glyph positions. It covers left, center, right, justify, natural wrapping, a left final line, no-whitespace input, inheritance, mixed-case keywords, and invalid declaration suppression.

Center and right shift the complete line after excluding trailing whitespace. Justify distributes remaining width across internal whitespace glyphs only. Forced breaks and the final line remain left. Block containers align their complete line once, including inline descendants, without recursively shifting nested runs.

The existing text-run Q4 width field stores justified whitespace advances. Paint commands and text decoration therefore use the same geometry as glyphs, while legacy packages keep zero in that field and the old width formula.

Brave Browser 159.1.101.68 matches all 14 computed modes and all 87 glyph positions at 640×480, DPR 1. The justified first line adds 4.8125px to each of two spaces; the second line stays left. Center starts are rounded to a whole CSS pixel by the browser and are handled explicitly by the oracle.

The package contains 52 commands in one batch and one draw call. C99 smoke validates 68 visible non-space glyphs, every run width, and deterministic RGBA.

## Inputs

- [`align.html`](input/align.html) — fixed-width block containers, natural wrap, and block children.
- [`align.css`](input/align.css) — alignment modes, widths, inheritance, mixed-case keyword, and invalid declaration.
- [`align.athbake`](input/align.athbake) — HTML5 document, CSS1 profile, and `css1-align` directive.
- [`browser-align.json`](golden/browser-align.json) — real Brave computed styles, block rectangles, and per-character Range geometry.
- [`browser-align.png`](golden/browser-align.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`align-v1.athb`](golden/align-v1.athb) — deterministic 10,560-byte package with 27 sections.
- [`align-v1.rgba`](golden/align-v1.rgba) — Athena reference RGBA output.
- [`align-v1.json`](golden/align-v1.json) and [`align-manifest.txt`](golden/align-manifest.txt) — reproducible evidence and package identities.

The normative reference is CSS1 [`text-align`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#text-align).

## Expected behavior

`left`, `center`, `right`, and `justify` are inherited and case-insensitive. `inherit` copies the parent mode. Unknown declarations leave the previous valid mode unchanged. Alignment is performed only for block containers, so nested inline content is never shifted twice.

Center and right use the remaining inline width after trailing whitespace is excluded. Justify applies only to wrapped lines and distributes the remainder across internal spaces. The final line and forced breaks are not justified. Whitespace run widths include the distributed amount, while word advances and binary record sizes remain unchanged.

Runtime feature 57 rejects section 47 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects aligned packages. A bake without `css1-align` omits section 47 and preserves legacy run widths and positions.

## Pass criteria

- All 14 computed modes and 87 glyph positions match Brave with zero differences.
- Center/right offsets, justified space advances, trailing-space exclusion, and final-line behavior pass.
- Every run's Q4 width and paint command width matches its glyphs.
- Output contains 52 commands in one batch and one draw call; all 68 visible-glyph checks pass.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates feature removal.
- `tools/css1_align_evidence.py --bake <athena_bake> --smoke <athena_css1_align_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_align_smoke athena_css1_align_disabled_smoke -j 4
py -3 tools/css1_align_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_align_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_align_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Full browser text shaping, complex line breaking, and complete CSS1 are outside this case's support claim.
