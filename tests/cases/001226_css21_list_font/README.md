# 001226 — CSS2.1 list markers and system fonts

## What is tested

This case validates 54 ordered-list boundary markers and 12 system-font cascade cases. It covers `decimal-leading-zero`, lower/upper Roman, lower Greek, lower/upper Latin, lower Alpha aliases, Armenian, Georgian, bounded positive `ol start`, Roman fallback above 3999, Armenian/Georgian fallback above 9999, system-font inheritance, longhand reset, specificity, source order, and invalid shorthand suppression.

Feature 84 and section 78 are shared with `001225`; no duplicate binary feature or section is introduced. The new evidence focuses on marker sequences and cascade behavior rather than repeating the general revision-delta fixture.

## Inputs

- [`ranges.html`](input/ranges.html) and [`ranges.css`](input/ranges.css) — 54 list items across bounded `ol start` ranges and 12 system-font targets.
- [`ranges.athbake`](input/ranges.athbake) — CSS2.1 profile and feature opt-in.
- [`invalid.athbake`](input/invalid.athbake) — rejected `css21` directive with an unexpected argument.
- [`ranges-v1.athb`](golden/ranges-v1.athb) — 28,160-byte, 26-section package with FNV-1a `0xEB343336`.
- [`browser-ranges.json`](golden/browser-ranges.json) and [`browser-ranges.png`](golden/browser-ranges.png) — Brave 159.1.101.68 capture at 640×900, DPR 1, `fromSurface=true`.
- [`ranges-v1.rgba`](golden/ranges-v1.rgba), [`ranges-v1.json`](golden/ranges-v1.json), and [`ranges-manifest.txt`](golden/ranges-manifest.txt) — independent RGBA, aggregate evidence, and content identities.

Normative references are CSS2.1 [`list-style-type`](https://www.w3.org/TR/2011/REC-CSS2-20110607/generate.html#propdef-list-style-type), [`list-style`](https://www.w3.org/TR/2011/REC-CSS2-20110607/generate.html#propdef-list-style), and [`system fonts`](https://www.w3.org/TR/2011/REC-CSS2-20110607/fonts.html#propdef-font), together with HTML's ordered-list `start` attribute.

## Expected behavior

The fixture explicitly checks transitions 9/10, 24/25/26/27, 98/99/100, 701/702/703, 999/1000, 3998/3999/4000, and 9998/9999/10000. This avoids thousands of DOM elements while preserving actual list ordinals. Invalid `start="bad"` falls back to the first item.

Roman values above 3999 and Armenian/Georgian values above 9999 use decimal markers. Greek and Latin alphabets use their bounded alphabetic lookup; Latin aliases produce the same glyphs as the corresponding Alpha forms. All 54 marker codepoint sequences match the hand-written specification oracle, and all 54 computed `list-style-type` values match Brave.

All **216/216 list rectangle components** match Brave. System-font records retain keyword IDs through inheritance and shorthand priority; explicit `font-family` clears the system keyword. The browser's resolved system families remain host-dependent. One line-height metric delta is recorded: the pinned browser resolves `font: caption` to 18px while Athena's bounded fallback keeps the explicit 16px line height.

## Pass criteria

- All 54 marker sequences, 12 system-font cascade records, 85 IDs, 127 DOM nodes, 87 boxes, 65 runs, and 195 glyphs match the reviewed inventory.
- Repeated bakes are byte-identical; the invalid manifest fails without output; physical preorder is valid.
- Brave matches all 54 list-style values and 216 geometry components, with zero geometry deltas.
- Default C99 smoke validates two sequential reads, every marker and cascade record, and actual 640×900 RGBA rendering. Compile-disabled smoke rejects lookup and layout with feature 84 removed.
- Independent RGBA has FNV-1a `0xE2B81785`; the comparison records **12,322 different pixels** without claiming pixel identity.
- `tools/css21_list_font_evidence.py --bake <athena_bake> --smoke <athena_css21_list_font_smoke> --check` reports **0 changed files**.

The profile does not claim negative or reversed list starts, unrestricted counter ranges, complete system-font metrics, or complete CSS2.1 conformance.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css21_list_font_smoke athena_css21_list_font_disabled_smoke -j 4
py -3 tools/css21_list_font_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css21_list_font_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css21_list_font_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
