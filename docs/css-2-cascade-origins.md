# CSS2 cascade origins

## Feature and binary model

Stable feature 74, `ATHENA_FEATURE_CSS_2_CASCADE_ORIGINS`, is controlled by default-on `ATHENA_CSS2_CASCADE_ORIGINS_ENABLED` and an independent extended runtime switch. The `css2-cascade-origins` manifest directive requires `css-profile css2`; section 54 advertises optional word `0x0400`.

Optional section 64 version 1 stores 16-byte `{node_index, rule_index, declaration_index, ids, classes, tags, flags, origin}` records. Origins are UA normal, user normal, author normal, author important, user important, and UA important. C99 `athena_css2_cascade_origin` validates element ownership, origin range, declaration range, important flags, and duplicates. Compile-disabled lookup returns `NOT_COMPILED`, and compile-disabled layout rejects the section.

`source-origin ua`, `user`, `author`, and `ua-important` are bake-local directives applied to subsequent source entries. The initial source origin defaults to author normal. Imported files retain their own origin through iterative import graph processing.

## Cascade order

The priority lookup compares origin rank before important and selector specificity:

1. UA normal.
2. User normal.
3. Author normal.
4. Author important.
5. User important.
6. UA important.

Within an origin, ID/class/tag specificity and source order follow the existing lookup. Attribute selectors count as class-level components. The computed style retains the winning origin and C99 record. No CSS parser or origin resolver runs while loading a matched binary package.

## Author and spec evidence

Case `001215_css2_cascade_origins` has nine targets, 13 origin records, 38 DOM nodes, 21 rules, 12 boxes, nine text runs, nine glyphs, and nine commands in one draw call. The package is 6,336 bytes with 26 sections and FNV-1a `0x1819B2C0`; reference RGBA is `0xC163263D`.

Brave sees only the author stylesheet, so `normal`, `specificity`, `import-order`, `media`, and `invalid-recovery` are five exact comparisons. User/UA important outcomes are explicit CSS2 spec goldens with retained author-color deltas. All 40 geometry components and all nine normalized glyph-Y/codepoint checks match. The 16px fixture records nine 2px Range-to-line-box offsets. The raster comparison reports 1,884 different pixels and does not claim identical fallback contours.

```sh
py -3 tools/css2_origins_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_origins_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_origins_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Registry behaviors `cascade-important`, `at-import`, and `at-media` link to this evidence with CSS2.0-specific `PASS`. Full CSS2.0 acceptance, additional origins, user-provided runtime stylesheets, and other properties remain independent.
