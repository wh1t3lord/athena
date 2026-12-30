# CSS2.1 table captions and generated markers

## Revision behavior

Case `001227_css21_table_content` exercises CSS2.0 and CSS2.1 from the same source without changing existing public records. Feature 84 and section 78 retain the revision bits; sections 70 and 71 retain the table and generated-content data.

CSS2.1 suppresses `caption-side: left/right`. An invalid later value does not erase an earlier valid `bottom`, while `left` without another valid value leaves the initial `top`. The caption record stores the effective side and the delta record stores `ATHENA_CSS21_CAPTION_SUPPRESSED`. Caption style resolution uses the same default-style, rule-gathering, and cascade path as the other table nodes.

CSS2.0 still serializes `left/right` and the signed Q4 `marker-offset`. CSS2.1 ignores the removed property and serializes zero. Existing binary IDs, strides, and CSS2.0 goldens remain unchanged.

## Bounded layout and browser comparison

The fixture has 37 DOM nodes, 8 rules, 19 boxes, 8 runs, 8 glyphs, 44 commands, and 12 draw calls. Its self-contained package is 8,448 bytes in 28 sections with FNV-1a `0xF93578DF`. Two sequential C99 reads open the matched package without parsing or reconstruction.

Brave 159.1.101.68 at 640×480, DPR 1, and `fromSurface=true` confirms all three computed caption sides: `top`, `bottom`, and `top`. The generated marker codepoint is `*`.

Athena's bounded table model uses 40px-high tables and places the bottom caption at Y `64`; Brave uses 36px-high tables and places it at Y `56`. The evidence therefore records 17 exact geometry components and 15 deltas. Independent Athena RGBA has FNV-1a `0x8C3CF9B5`, with 729 differing pixels. Browser pixel identity and full browser table metrics are not claimed.

The independent CSS2.0 package is 7,360 bytes in 26 sections with FNV-1a `0x2756A3BF`. It preserves `left/right`, `marker_offset_q4=128`, and marker X `-16`; CSS2.1 uses zero offset and marker X `-8`.

## Validation

```sh
py -3 tools/css21_table_content_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css21_table_content_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css21_table_content_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The generator checks deterministic repeated baking, invalid-manifest rejection, physical preorder, both revisions, Brave metadata/PNG identity, two-read C99 rendering, and reference RGBA reproduction. A separate compile-disabled executable verifies `NOT_COMPILED` and feature rejection.
