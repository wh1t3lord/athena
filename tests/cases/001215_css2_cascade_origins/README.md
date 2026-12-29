# 001215 — CSS2 cascade origins and important declarations

## What is tested

This case validates the CSS2 origin order `UA normal < user normal < author normal < author !important < user !important < UA !important`, selector specificity, iterative imports, nested media, and invalid-selector recovery. Nine targets cover normal author precedence, user and UA important ranks, tag+ID specificity, source order, and a valid rule after an invalid selector.

Stable feature 74, `ATHENA_FEATURE_CSS_2_CASCADE_ORIGINS`, is controlled by default-on `ATHENA_CSS2_CASCADE_ORIGINS_ENABLED` and an independent extended runtime switch. Section 54 advertises it with optional word `0x0400`. Optional section 64 version 1 stores thirteen 16-byte `{node_index, rule_index, declaration_index, ids, classes, tags, flags, origin}` records.

## Inputs

- [`origins.html`](input/origins.html) — nine one-letter targets.
- [`origins.css`](input/origins.css) — default author-origin declarations, specificity, source order, imports, media, and recovery.
- [`user.css`](input/user.css) — user normal/important declarations.
- [`ua.css`](input/ua.css) — UA normal declaration.
- [`ua-important.css`](input/ua-important.css) — UA important declarations.
- [`imported.css`](input/imported.css) — iterative author import.
- [`origins.athbake`](input/origins.athbake) — source-origin directives and dependency graph.
- [`invalid.athbake`](input/invalid.athbake) — rejected feature directive with an unexpected argument.
- [`origins-v1.athb`](golden/origins-v1.athb) — 6,336-byte package with 26 sections.
- [`browser-origins.json`](golden/browser-origins.json) and [`browser-origins.png`](golden/browser-origins.png) — author-only Brave evidence at 640×480, DPR 1.
- [`origins-v1.rgba`](golden/origins-v1.rgba) — deterministic reference output.
- [`origins-v1.json`](golden/origins-v1.json) and [`origins-manifest.txt`](golden/origins-manifest.txt) — aggregate evidence and identities.

Normative references are CSS2 [`cascade`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#cascade), [`@import`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#at-import), and [`@media`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#at-media).

## Expected behavior

`normal` uses author normal `#010203` over user/UA normal. `important` and `user-important` use user important `#1f2021`. `specificity` uses author `div#specificity` with one ID and one tag. `order` and `ua-important` use UA important `#28292a` and `#2b2c2d`, the latter outranking user important. Imported, media, and recovery colors use author normal.

The browser sees only author styles, so `normal`, `specificity`, `import-order`, `media`, and `invalid-recovery` are five exact comparisons. The other four rank outcomes are explicit CSS2 spec goldens; author-only browser colors are retained as deltas rather than misrepresented as user/UA origins.

All 40 rectangle components and all nine normalized glyph-Y/codepoint checks match. The 16px fixture records nine 2px Range-to-line-box offsets. The raster comparison reports 1,884 different pixels and does not claim identical fallback contours.

## Pass criteria

- All nine colors and origin records match, including origin, important flag, ID/class/tag specificity, and declaration ownership.
- Five author comparisons match exactly, with four explicit spec-golden ranks and zero geometry/glyph deltas.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- Invalid directive input fails without output; legacy manifests omit sections 54 and 64.
- C99 default and compile-disabled smoke cover malformed records, runtime switching, two reads, and `NOT_COMPILED` behavior.
- `tools/css2_origins_evidence.py --bake <athena_bake> --smoke <athena_css2_origins_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_origins_smoke athena_css2_origins_disabled_smoke -j 4
py -3 tools/css2_origins_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_origins_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_origins_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
