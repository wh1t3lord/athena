# 001199 — CSS1 text-indent

## What is tested

This case validates 18 elements, 20 records in optional section 48 version 1, 60 text runs, and 99 glyph positions. It covers unitless zero, positive and negative lengths, `em`, `ex`, `pt`, `pc`, positive and negative percentages, default and explicit inheritance, invalid suppression, first-line-only indentation, and composition with center alignment.

Each eight-byte record stores a node index, signed Q4 indent, percentage flag, and zero reserved field. Lengths use the existing bounded CSS1 unit parser. Percent values are resolved against the block's content width at bake time.

Only the first line receives the indent. Subsequent lines begin at the original left edge. Center and justify use the resulting cursor and available width, so indentation is not applied twice. A shared wrapping fix keeps trailing space on the previous line and wraps the following word instead.

Brave Browser 159.1.101.68 supplies computed values and per-character Range rectangles at 640×480, DPR 1. Sixteen computed values match exactly. The two documented deltas are `1ex = 8px` in Athena versus 7.84375px in Chromium, and Q4 `1pt = 1.3125px` versus Chromium's computed 1.33333px/Range 1.328125px. Of 99 glyph positions, 97 match exactly and the other two are the first glyphs of those cases.

The package contains 60 commands in one batch and one draw call. C99 smoke checks 78 visible non-space glyphs, including a partially clipped negative-indent glyph, and deterministic RGBA.

## Inputs

- [`indent.html`](input/indent.html) — fixed-width blocks, block children, a three-line wrapping fixture, and center alignment.
- [`indent.css`](input/indent.css) — signed lengths, percentages, units, inheritance, and invalid declarations.
- [`indent.athbake`](input/indent.athbake) — HTML5 document, CSS1 profile, and both `css1-align` and `css1-indent` directives.
- [`browser-indent.json`](golden/browser-indent.json) — real Brave computed styles, block rectangles, and Range geometry.
- [`browser-indent.png`](golden/browser-indent.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`indent-v1.athb`](golden/indent-v1.athb) — deterministic 12,800-byte package with 28 sections.
- [`indent-v1.rgba`](golden/indent-v1.rgba) — Athena reference RGBA output.
- [`indent-v1.json`](golden/indent-v1.json) and [`indent-manifest.txt`](golden/indent-manifest.txt) — reproducible evidence and package identities.

The normative reference is CSS1 [`text-indent`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#text-indent).

## Expected behavior

Zero and unitless zero produce no indentation. Positive values move the first line right; negative values move it left and may clip it. Percentage indents resolve against the block's content width. The property inherits by default, `inherit` copies the parent computed value, and invalid declarations leave the previous valid value unchanged.

The indent is applied only when a block starts. Wrapped and forced-break lines start without it. Center alignment uses the remaining width after accounting for the indent. Runtime feature 58 rejects section 48 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the indented package. A bake without `css1-indent` omits section 48 and preserves the legacy first-line origin.

## Pass criteria

- Computed comparison reports 16 exact values and two documented deltas; glyph comparison reports 97 exact positions and two deltas.
- Positive/negative lengths, percentages, inheritance, invalid suppression, center composition, and three-line wrapping pass.
- Every run's paint width matches its glyph range; trailing space stays on the previous line.
- Output contains 60 commands in one batch and one draw call; all 78 visible-glyph checks pass.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates feature removal.
- `tools/css1_indent_evidence.py --bake <athena_bake> --smoke <athena_css1_indent_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_indent_smoke athena_css1_indent_disabled_smoke -j 4
py -3 tools/css1_indent_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_indent_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_indent_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Full browser font metrics, complex line breaking, and complete CSS1 are outside this case's support claim.
