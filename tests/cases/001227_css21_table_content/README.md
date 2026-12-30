# 001227 — CSS2.1 table captions and generated markers

## What is tested

This case validates the CSS2.1 revisions to `caption-side` and generated markers. CSS2.0 accepts `caption-side: left/right` and `marker-offset: 8px`; CSS2.1 suppresses the removed caption values, falls back to `top` or `bottom`, and gives the generated marker a zero offset.

The fixture contains three one-cell tables and one generated `::before` marker. It reuses feature 84 and section 78 together with the CSS2 table/content sections 70 and 71. The general revision-delta fixture `001225` already covers the removed `speak` values and other shared CSS2.1 changes.

## Inputs

- [`table-content.html`](input/table-content.html) and [`table-content.css`](input/table-content.css) — three captions and one generated `*` marker.
- [`table-content.athbake`](input/table-content.athbake) — CSS2.1 profile with table, content, and revision features.
- [`invalid.athbake`](input/invalid.athbake) — rejected `css21` directive with an unexpected argument.
- [`table-content-v1.athb`](golden/table-content-v1.athb) — 8,448-byte, 28-section package with FNV-1a `0xF93578DF`.
- [`browser-table-content.json`](golden/browser-table-content.json) and [`browser-table-content.png`](golden/browser-table-content.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`.
- [`table-content-v1.rgba`](golden/table-content-v1.rgba), [`table-content-v1.json`](golden/table-content-v1.json), and [`table-content-manifest.txt`](golden/table-content-manifest.txt) — independent rendering and reproducible evidence.

Normative references are CSS2.1 [`caption-side`](https://www.w3.org/TR/2011/REC-CSS2-20110607/tables.html#propdef-caption-side) and the CSS2.1 [`::before` generated-content model](https://www.w3.org/TR/2011/REC-CSS2-20110607/generate.html#before-after-content). The CSS2.0 comparison uses the corresponding CSS2 [`caption-side`](https://www.w3.org/TR/2008/REC-CSS2-20080411/tables.html#propdef-caption-side) and [`marker-offset`](https://www.w3.org/TR/2008/REC-CSS2-20080411/generate.html#propdef-marker-offset) definitions.

## Expected behavior

For `cap-left`, the invalid CSS2.1 `left` declaration is suppressed and the caption remains at the top. For `cap-right`, `bottom` is applied first and the later invalid `right` declaration does not replace it. `cap-top` remains a normal top caption without a suppression flag.

The CSS2.0 comparison package is baked independently from the same HTML/CSS. It preserves `left`, `right`, `marker_offset_q4=128`, and marker X `-16`. CSS2.1 stores `marker_offset_q4=0`, emits glyph `*` at X `-8`, and places `cap-right` at Y `64`.

Athena intentionally uses its bounded table metrics: tables are 40px high while the pinned browser uses 36px, and the bottom caption is at Y `64` instead of browser Y `56`. These differences are measured rather than hidden.

## Pass criteria

- The package contains 37 DOM nodes, 8 rules, 19 boxes, 8 text runs, 8 glyphs, 44 commands, 12 batches, 15 table records, one content record, and 20 revision records.
- All three computed caption-side values match Brave. Geometry comparison records 17 exact components and 15 explicit deltas; the generated marker codepoint is exact.
- Repeated bakes are byte-identical; the invalid manifest fails without output; physical preorder is valid.
- Default C99 smoke validates two sequential reads, revision records, bottom-caption placement, marker geometry, and actual 640×480 RGBA rendering. Compile-disabled smoke rejects lookup and layout with feature 84 removed.
- The independent CSS2.0 package is 7,360 bytes with FNV-1a `0x2756A3BF`. Athena RGBA has FNV-1a `0x8C3CF9B5`; 729 pixels differ from Brave.
- `tools/css21_table_content_evidence.py --bake <athena_bake> --smoke <athena_css21_table_content_smoke> --check` reports **0 changed files**.

This case does not claim complete table layout, complete generated content, browser pixel identity, or complete CSS2.1 conformance.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css21_table_content_smoke athena_css21_table_content_disabled_smoke -j 4
py -3 tools/css21_table_content_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css21_table_content_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css21_table_content_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
