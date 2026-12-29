# CSS1 cascade, imports, media, and recovery

## Binary and feature model

Stable feature 71, `ATHENA_FEATURE_CSS_1_CASCADE`, is controlled by default-on `ATHENA_CSS1_CASCADE_ENABLED` and an independent extended runtime switch. Section 54 advertises it with optional word `0x0080`.

Section 61 version 1 contains sixteen-byte records with node, winning rule/declaration, ID/class/tag specificity, important flags, and a reserved word. The C99 `athena_css1_cascade` lookup validates element ownership, rule/declaration ranges, important bits, and duplicates. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the section.

Rules retain `ATHENA_CSS_RULE_SUPPRESSED` for non-active media. The semantic validator accepts only this new bit and permits intentional import source ordering when section 61 exists; all earlier source-order behavior remains unchanged for legacy packages.

## Iterative import graph

Initial `@import` statements are collected from CSS sources with bounded quote/parenthesis handling and exact source lookup. A fixed 256-entry DFS stack parses imported sources before their importers, preserves import order, executes shared imports once, and rejects cycles or missing paths. The main build skips sources already parsed through the graph.

The implementation does not recurse and does not require an additional runtime DOM or CSS parser. Import media qualifiers such as `@import "nested.css" screen` are outside this bounded profile and return an explicit format error.

## Media and selector cascade

`@media` uses a 16-level fixed stack. `all` and `screen` activate nested rules; `print` and unknown media preserve rules with the suppressed flag but exclude them from `gather_rules`. EOF with an open media block is rejected.

Universal selectors are accepted and match with zero specificity. Descendant matching continues through the existing linear parent lookup. Selector groups use maximum specificity; important bits, ID/class/tag counts, and source order determine the winning color declaration.

The specificity fixture uses `div#specificity` to outrank an ID-only rule. The spaced `div #specificity` form selects a descendant instead and is deliberately not used for that comparison.

## Recovery and compatibility

Invalid selectors are skipped with rollback of selector-part, lookup, and class vectors. Malformed declarations, including a missing colon, are skipped by bounded scanners to the next semicolon or rule close. Later valid declarations still apply. Unclosed structures and the negative import manifests remain errors.

Legacy packages without `css1-cascade` preserve the original strict behavior and emit no section 54 or 61. The section 61 binary validator accepts intentional import source order only for this profile.

## Brave comparison and verification

Case `001211_css1_cascade` contains 18 IDs, 21 records, 26 rules, three suppressed media rules, 40 DOM nodes, 20 boxes, 16 text runs, 16 glyphs, and 16 commands in one draw call. All 18 colors and all 16 glyph X/Y checks match Brave. Geometry reports 70 exact of 72 components, with the two inline font-metric deltas.

The 8,896-byte package contains 29 sections. C99 default and compile-disabled smoke tests cover records, sources, specificity, malformed records, two reads, and runtime switches. Repeated bake, three negative manifests, legacy behavior, physical preorder, browser/input identities, and generated evidence are deterministic.

The raster comparison reports 1,104 different pixels, 576 nonwhite Athena pixels, and 640 nonwhite Brave pixels. It documents fallback glyph rasterization rather than claiming identical contours.

```sh
py -3 tools/css1_cascade_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_cascade_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_cascade_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Pseudo-elements/anchor states are covered by case `001212`; the final inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
