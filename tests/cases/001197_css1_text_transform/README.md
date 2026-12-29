# 001197 — CSS1 text-transform

## What is tested

This case validates 18 elements, 20 records in optional section 46 version 1, 54 text runs, and 187 transformed glyph codepoints. It covers `none`, `capitalize`, `uppercase`, `lowercase`, word boundaries, default and explicit inheritance, case-insensitive keywords, and invalid declaration suppression.

The mapping profile includes ASCII, Latin-1 letters, basic Greek, and Cyrillic. `capitalize` uppercases only the first codepoint of each word and preserves the rest. All mappings are one-to-one and are applied while baking glyphs; matched binary loading performs no Unicode processing or DOM string rewriting.

Brave Browser 159.1.101.68 supplies computed `textTransform` values and rendered `innerText` at 640×480, DPR 1. All 18 computed values and all 18 rendered-text comparisons match exactly. Examples include `HElLo WOrLd` for capitalize, Cyrillic `ПРиВеТ МИр`, Latin-1 `HÉLLO ÄÖÜ`, and Greek `ΑΒΓ ΔΕΖ`.

The package contains 54 commands in one batch and one draw call. C99 smoke validates every glyph codepoint and 187 visible glyphs. Non-ASCII characters use Athena's documented fallback raster; browser and Athena typography are not claimed to be pixel-identical.

## Inputs

- [`transform.html`](input/transform.html) — mixed-case ASCII, Latin-1, Greek, and Cyrillic direct text with nested inline children.
- [`transform.css`](input/transform.css) — transform modes, inheritance, mixed-case keyword, and invalid declaration cases.
- [`transform.athbake`](input/transform.athbake) — HTML5 document, CSS1 profile, and `css1-transform` directive.
- [`browser-transform.json`](golden/browser-transform.json) — real Brave computed styles, rendered `innerText`, and Range metrics.
- [`browser-transform.png`](golden/browser-transform.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`transform-v1.athb`](golden/transform-v1.athb) — deterministic 13,120-byte package with 27 sections.
- [`transform-v1.rgba`](golden/transform-v1.rgba) — Athena reference RGBA output.
- [`transform-v1.json`](golden/transform-v1.json) and [`transform-manifest.txt`](golden/transform-manifest.txt) — reproducible evidence and package identities.

The normative reference is CSS1 [`text-transform`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#text-transform).

## Expected behavior

`none` preserves codepoints. `uppercase` and `lowercase` transform every mapped codepoint. `capitalize` affects only word starts, including the word after whitespace. The property inherits by default, `inherit` copies the parent mode, and invalid declarations leave the previous valid mode unchanged.

Each eight-byte record stores a node index, one transform mode, and zero reserved fields. Layout records retain their existing sizes and widths because all supported mappings are one-to-one. Runtime feature 56 rejects section 46 when disabled; compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects transformed packages. A bake without `css1-transform` omits section 46 and preserves original codepoints.

## Pass criteria

- All 18 computed modes and 18 rendered browser strings match with zero differences.
- Every one of 187 binary glyph codepoints matches the independent oracle.
- Capitalize word boundaries, inheritance, mixed-case keywords, and invalid suppression pass.
- Output contains 54 commands in one batch and one draw call; all 187 visible-glyph checks pass.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- C99 smoke validates malformed records, two reads, and runtime switching; compile-disabled smoke validates feature removal.
- `tools/css1_transform_evidence.py --bake <athena_bake> --smoke <athena_css1_transform_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_transform_smoke athena_css1_transform_disabled_smoke -j 4
py -3 tools/css1_transform_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_transform_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_transform_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Multi-codepoint mappings, the complete Unicode case database, full browser shaping, and complete CSS1 are outside this case's support claim.
