# 001210 — CSS1 width, height, and white-space

## What is tested

This case validates CSS1 `width` and `height` with `auto`, pixel lengths, percentages, `em`, `ex`, `pt`, `pc`, `mm`, `cm`, and `in`; explicit `inherit`; default non-inheritance; zero dimensions; negative invalid suppression; and `white-space:normal`, `pre`, and `nowrap`, including preserved newlines/double spaces, collapsed whitespace, and inheritance.

Optional section 59 version 1 contains 25 sixteen-byte dimension records. Optional section 60 version 1 contains 25 four-byte white-space records. Section 54 advertises independent features 69 and 70 with optional word `0x0060`.

Brave Browser 159.1.101.68 supplies computed styles, rectangles, and per-character Range geometry at 640×900, DPR 1. All 23 computed white-space modes and all 44 glyph-Y/codepoint checks match. Geometry reports 89 exact of 92 components: the two `ex` dimensions and the resulting root-height delta use Athena's 16px value versus Brave's 15.6875px.

## Inputs

- [`box.html`](input/box.html) — dimension/unit cases, nested inheritance, and real double-space/newline white-space inputs.
- [`box.css`](input/box.css) — physical and relative units, auto/percent/inherit, invalid negatives, and white-space modes.
- [`box.athbake`](input/box.athbake) — HTML5 document, CSS1 profile, and independent box-size/white-space directives.
- [`browser-box.json`](golden/browser-box.json) — real Brave computed styles, rectangles, and Range geometry.
- [`browser-box.png`](golden/browser-box.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`box-v1.athb`](golden/box-v1.athb) — deterministic 10,432-byte package with 29 sections.
- [`box-v1.rgba`](golden/box-v1.rgba) — Athena 640×900 reference RGBA output.
- [`box-v1.json`](golden/box-v1.json) and [`box-manifest.txt`](golden/box-manifest.txt) — reproducible evidence and identities.

The normative references are CSS1 [`width`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#width), [`height`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#height), and [`white-space`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#white-space).

## Expected behavior

Dimension records preserve `auto`, `length`, or `percent` kind and the specified value after unit conversion. Lengths use the existing bounded Q4 conversion; percentages retain their numeric percentage for containing-block resolution during layout. Width percentages resolve against the containing width, while CSS1 height percentages are rejected by this profile. `inherit` copies the parent's specified dimensions; default children start with `auto`.

`normal` collapses whitespace and permits wrapping. `nowrap` collapses whitespace but suppresses wrapping. `pre` preserves both spaces and newlines and suppresses wrapping. Each pre fixture contains `a`, two spaces, `b`, a newline, and `c`, producing two 20px lines and 40px auto height. Normal and nowrap forms produce one 20px line. Explicit and default inheritance preserve the parent's pre mode.

The output contains 32 text runs and 44 glyphs in one batch and one draw call. C99 smoke validates all dimension/white-space records, collapsed and preserved codepoints, first/last line Y, malformed records, both runtime switches, and two reads. Compile-disabled features 69 and 70 independently return `NOT_COMPILED` and reject their sections.

## Pass criteria

- All 23 computed white-space values and all 44 glyph-Y/codepoint checks match.
- Geometry reports 89 exact and three documented ex-metric deltas.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- Legacy bake without directives emits no sections 54, 59, or 60.
- `tools/css1_box_evidence.py --bake <athena_bake> --smoke <athena_css1_box_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_box_smoke athena_css1_box_disabled_smoke athena_css1_white_space_disabled_smoke -j 4
py -3 tools/css1_box_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_box_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_(box|white_space)_(smoke|disabled_smoke|corpus)$|^athena_css1_box_corpus$' --output-on-failure
```
