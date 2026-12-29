# 001214 — CSS2 attribute selectors, combinators, and pseudo-classes

## What is tested

This case validates CSS2 attribute presence, exact, whitespace-inclusive, and dash matching; empty quoted values; child and adjacent combinators; `first-child`; inherited `lang`; `hover`; `focus`; negative selectors; and invalid-rule recovery. Two deterministic packages cover idle and simultaneous hover/focus states.

Stable feature 73, `ATHENA_FEATURE_CSS_2_SELECTORS`, is controlled by default-on `ATHENA_CSS2_SELECTORS_ENABLED` and an independent extended runtime switch. Optional section 63 version 1 stores nine 12-byte `{rule_index, part_index, name_id, value_id, kind, reserved}` records. Section 54 advertises feature 73 with optional word `0x0200`. Presence uses an invalid value ID, language records use an invalid name ID, and empty quoted strings use the shared empty string record.

## Inputs

- [`selectors.html`](input/selectors.html) — 22 one-letter targets with attributes, siblings, and inherited language.
- [`selectors.css`](input/selectors.css) — all selector forms, negative rules, and a malformed attribute selector followed by valid recovery.
- [`idle.athbake`](input/idle.athbake) — CSS2 selector profile without hover/focus state.
- [`active.athbake`](input/active.athbake) — `selector-hover hover-target` and `selector-focus focus-target`.
- [`invalid.athbake`](input/invalid.athbake) — rejected directive with an unexpected argument.
- [`idle-v1.athb`](golden/idle-v1.athb) and [`active-v1.athb`](golden/active-v1.athb) — 10,432-byte packages with 25 sections.
- [`browser-idle.json`](golden/browser-idle.json), [`browser-active.json`](golden/browser-active.json), and matching PNGs — real Brave captures at 640×480, DPR 1.
- [`idle-v1.rgba`](golden/idle-v1.rgba) and [`active-v1.rgba`](golden/active-v1.rgba) — deterministic reference renders.
- [`selectors-v1.json`](golden/selectors-v1.json) and [`selectors-manifest.txt`](golden/selectors-manifest.txt) — aggregate evidence and identities.

Normative references are CSS2 [`attribute selectors`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#attribute-selectors), [`selector syntax`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#selector), and [`pseudo-classes`](https://www.w3.org/TR/1998/REC-CSS2-19980512/#pseudo-classes).

## Expected behavior

Attribute names use the shared lowercase HTML lookup. Exact values compare interned IDs, `~=` matches one whitespace-separated token, and `|=` matches the full value or a hyphen-prefixed value. Quoted and unquoted values share the string pool. The empty exact value is valid. Invalid selectors roll back parts, lookup entries, classes, and CSS2 attribute records before the next valid rule.

Child matching follows only the direct parent; adjacent matching follows the previous element sibling while skipping text nodes. `first-child` skips non-element nodes. Language lookup walks `lang` through ancestors. Hover and focus are per-element bake-local states remapped with final string IDs. Other elements and idle variants retain the universal `#111111` color.

Each package contains 80 DOM nodes, 23 valid rules, 26 boxes, 22 text runs, 22 visible glyphs, and 22 commands in one batch/draw call. Idle and active colors match all 22 Brave computed values. All 96 rectangle components per variant (192 total) and all 44 glyph-Y/codepoint checks match after normalizing the documented 2px Range-to-line-box font-leading offset. The documented raster comparison reports 16,079 different pixels; browser-identical fallback contours are not claimed.

## Pass criteria

- All 44 computed colors, 192 total geometry components (96 per variant), and 44 normalized glyph-Y/codepoint checks match.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- The invalid directive fails without output; a legacy manifest without `css2-selectors` omits sections 54 and 63.
- C99 default and compile-disabled smoke cover records, malformed data, runtime switches, two reads, and `NOT_COMPILED` behavior.
- `tools/css2_selectors_evidence.py --bake <athena_bake> --smoke <athena_css2_selectors_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_selectors_smoke athena_css2_selectors_disabled_smoke -j 4
py -3 tools/css2_selectors_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_selectors_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_selectors_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
