# 001208 — CSS1 float and clear

## What is tested

This case validates `float:left`, `right`, and `none`; `clear:left`, `right`, `both`, and `none`; explicit `clear:inherit`; default non-inheritance of `float`; invalid declaration suppression; shrink-to-fit widths; normal block geometry; line shortening; and line wrapping beside sibling floats.

Optional section 57 version 1 contains 40 four-byte `{node_index, flags, reserved}` records. Optional section 54 advertises extended feature 67 with optional word `0x0008`. Independent left/right and clear flags occupy one byte; layout uses corresponding bit flags without changing the existing config or binary header ABI.

Brave Browser 159.1.101.68 supplies computed values, rectangles, and per-character Range geometry at 640×900, DPR 1. All 38 computed `float` values, all 38 computed `clear` values, and all 80 glyph-Y/codepoint checks match. Geometry reports 148 exact of 152 components. The four deltas are the widths of three auto-width floats and the X position of the right auto-width float: Athena uses an 8-pixel advance while Brave uses 8.796875 pixels.

## Inputs

- [`float.html`](input/float.html) — independent left/right, auto-width, clear, default, and invalid-value cases.
- [`float.css`](input/float.css) — float/clear declarations and `clear:both` isolation between independent cases.
- [`float.athbake`](input/float.athbake) — HTML5 document, CSS1 profile, and the `css1-float` directive.
- [`browser-float.json`](golden/browser-float.json) — real Brave computed values, rectangles, and Range geometry.
- [`browser-float.png`](golden/browser-float.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`float-v1.athb`](golden/float-v1.athb) — deterministic 14,272-byte package with 28 sections.
- [`float-v1.rgba`](golden/float-v1.rgba) — Athena 640×900 reference RGBA output.
- [`float-v1.json`](golden/float-v1.json) and [`float-manifest.txt`](golden/float-manifest.txt) — reproducible evidence and identities.

The normative references are CSS1 [`float`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#float) and [`clear`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#clear).

## Expected behavior

A left float is removed from normal flow, placed at the current left boundary, and advances that boundary by its outer width. A right float is placed against the current right boundary and reduces the available line width from the right. Auto-width floats use the bounded text-measurement profile; an explicit width remains unchanged.

A normal block retains its containing-block width and X position. Its inline content uses the shortened available width. The long left and right fixtures each produce two 20-pixel lines, with the second-line `c` glyph at `(80,20)` and `(0,60)` respectively.

`clear:left`, `right`, or `both` moves the cleared block below the corresponding float bottom and restores the available boundaries. `clear:none` does not move the block. `clear:inherit` copies the parent's value. `float` is not implicitly inherited; the child of a left float remains in normal flow unless explicitly floated. Invalid declarations preserve the previous valid value.

Independent cases begin with `clear:both` so this test does not claim full cross-parent block formatting context behavior. Nested floats, general float intrusion, complete shrink-to-fit typography, margin interaction, and all CSS2 float rules remain subsequent work.

The output contains 41 commands in one batch and one draw call. C99 smoke validates all 38 IDs, 40 records, box flags, selected geometry, two wrapped lines, malformed records, two reads, and runtime switching. Compile-disabled feature 67 returns `NOT_COMPILED` and rejects section 57.

## Pass criteria

- All 38 computed `float` and `clear` values match; all 80 glyph codepoint/Y checks match.
- Geometry reports 148 exact and four documented font-metric deltas; both wrapped-line positions match.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- The package contains 41 commands, one batch, and one draw call; malformed records are rejected.
- Raster comparison records 5,459 different pixels and does not claim browser-identical glyph shapes or horizontal advances.
- `tools/css1_float_evidence.py --bake <athena_bake> --smoke <athena_css1_float_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_float_smoke athena_css1_float_disabled_smoke -j 4
py -3 tools/css1_float_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_float_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_float_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
