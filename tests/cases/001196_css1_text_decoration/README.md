# 001196 — CSS1 text-decoration

## What is tested

This case validates 17 elements, 19 records in optional section 45 version 1, 17 text runs, 16 decoration lines, and 33 paint commands. It covers `none`, underline, overline, line-through, combined values, duplicate rejection, explicit inheritance, inline propagation, `blink`, `!important`, and invalid declaration suppression.

Each eight-byte record stores a node index, decoration bit flags, and two zero reserved fields. Records are not inherited implicitly. Ancestor line flags propagate to inline descendants during paint; `none` on a child does not erase an ancestor's decoration. Each line uses the color of the element that introduced it, so a child can add a different-colored overline while retaining its parent's underline.

Brave Browser 159.1.101.68 at 640×480, DPR 1 matches all 17 computed decoration values. Duplicate keywords invalidate the declaration. `blink` remains in computed style but Brave leaves the text static; Athena exposes a deterministic 500 ms visibility function whose initial phase matches the capture.

Sixteen positive and four negative pixel assertions compare line presence, color, and offsets in Brave and Athena. Overline, line-through, and underline use offsets of −1, +9, and +16 pixels from the run's line origin. The fixed run width differs between Athena's 32px test metric and Brave's 35.1875px monospace metric; whole-font raster identity is not claimed.

## Inputs

- [`decoration.html`](input/decoration.html) — standards-mode document with direct text and nested inline children.
- [`decoration.css`](input/decoration.css) — line flags, invalid/duplicate values, parent colors, inheritance, blink, and priority cases.
- [`decoration.athbake`](input/decoration.athbake) — HTML5 document, CSS1 profile, and `css1-decoration` directive.
- [`browser-decoration.json`](golden/browser-decoration.json) — real Brave computed styles and per-character Range rectangles.
- [`browser-decoration.png`](golden/browser-decoration.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`decoration-v1.athb`](golden/decoration-v1.athb) — deterministic 9,536-byte package with 27 sections.
- [`decoration-v1.rgba`](golden/decoration-v1.rgba) — Athena reference RGBA output.
- [`decoration-v1.json`](golden/decoration-v1.json) and [`decoration-manifest.txt`](golden/decoration-manifest.txt) — reproducible evidence and package identities.

The normative reference is CSS1 [`text-decoration`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#text-decoration).

## Expected behavior

`none` produces no line. Underline, overline, and line-through are independent bit flags and may be combined in any order. Repeating a keyword or adding an unknown token rejects the complete declaration without replacing the previous valid value. `inherit` copies the parent's computed flags, while implicit inheritance remains disabled.

Decoration commands are ordinary rect primitives linked to their source text run. The loader validates their geometry, owner color, and ancestor flags. Batches combine adjacent compatible commands; the case contains 33 commands in 26 draw calls. `athena_css1_text_decoration_visible` returns a deterministic 500 ms blink phase without global state. Runtime feature 55 rejects section 45 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled paint rejects decoration commands.

## Pass criteria

- All 17 computed records match Brave with zero differences.
- All 16 lines have the expected type, geometry, owner color, and rendered pixel.
- Twenty Brave/Athena pixel assertions pass, including four no-decoration assertions.
- All 68 glyph visibility checks pass; output contains 33 commands and 26 draw calls.
- Blink phase boundaries at 0, 499, 500, 999, and 1000 ms pass.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates feature removal.
- `tools/css1_decoration_evidence.py --bake <athena_bake> --smoke <athena_css1_decoration_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_decoration_smoke athena_css1_decoration_disabled_smoke -j 4
py -3 tools/css1_decoration_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_decoration_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_decoration_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Full browser font shaping, asynchronous animation scheduling, and complete CSS1 are outside this case's support claim.
