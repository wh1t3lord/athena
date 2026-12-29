# 001211 — CSS1 cascade, imports, media, and recovery

## What is tested

This case validates universal, descendant, ID, and multi-class selectors; selector specificity; `!important`; source order; iterative `@import` ordering with nested and duplicate imports; `all`/`screen` versus `print`/unknown media; invalid selector and declaration recovery; and three negative manifests.

Optional section 61 version 1 contains 21 sixteen-byte `{node_index, rule_index, declaration_index, ids, classes, tags, flags, reserved}` records. Section 54 advertises feature 71 with optional word `0x0080`. Each record identifies the winning author color declaration, its source rule and selector specificity without runtime cascade construction.

Brave Browser 159.1.101.68 supplies computed colors, rectangles, and Range geometry at 640×480, DPR 1. All 18 colors and all 16 glyph X/Y checks match. Geometry reports 70 exact of 72 components: the inline target has the documented 8 versus 8.796875 pixel width and 20 versus 19 pixel height deltas.

## Inputs

- [`cascade.html`](input/cascade.html) — universal/descendant/class/ID targets, specificity, media, and recovery elements.
- [`cascade.css`](input/cascade.css) — two nested imports, one duplicate import, specificity/order rules, and recovery inputs.
- [`imported.css`](input/imported.css) — nested import and imported color rule.
- [`nested.css`](input/nested.css) — nested imported rule used to verify single execution.
- [`media.css`](input/media.css) — `screen`, `all`, `print`, unknown, and nested media rules.
- [`cascade.athbake`](input/cascade.athbake) — multi-source package manifest with explicit dependencies.
- [`cycle-a.css`](input/cycle-a.css), [`cycle-b.css`](input/cycle-b.css), and [`cycle.athbake`](input/cycle.athbake) — import-cycle rejection.
- [`missing.css`](input/missing.css) and [`missing.athbake`](input/missing.athbake) — absent `absent.css` rejection.
- [`suffix.css`](input/suffix.css) and [`suffix.athbake`](input/suffix.athbake) — bounded-profile rejection of an `@import` media qualifier.
- [`browser-cascade.json`](golden/browser-cascade.json) and [`browser-cascade.png`](golden/browser-cascade.png) — real Brave evidence with pinned SHA-256.
- [`cascade-v1.athb`](golden/cascade-v1.athb), [`cascade-v1.rgba`](golden/cascade-v1.rgba), [`cascade-v1.json`](golden/cascade-v1.json), and [`cascade-manifest.txt`](golden/cascade-manifest.txt) — deterministic package, rendering, and evidence.

The normative references are CSS1 [`cascade`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#cascade), [`@import`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#at-import), [`@media`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#at-media), and [`forward-compatible parsing`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#forward-compatible-parsing).

## Expected behavior

The import graph uses an iterative 256-source DFS. Imported rules are parsed before their importer, shared imports execute once, and cycles or missing paths fail before rendering. Rule source order is intentional and is accepted by the section 61 validator.

`all` and `screen` rules participate in the screen cascade. `print` and unknown media are preserved with `ATHENA_CSS_RULE_SUPPRESSED` but skipped during layout. Nested media uses a 16-level fixed stack without recursion.

Universal `*` matches with zero specificity. `div#specificity` outranks an ID-only rule; `div #specificity` would instead select a descendant and is not used for this check. `!important` wins over ordinary declarations, and equal-specificity later rules win by order.

Invalid selectors are skipped with rollback of selector vectors. Missing-colon and malformed declarations are skipped to the next declaration or rule end. Subsequent valid declarations still apply. Unclosed structures, import cycles, missing sources, and import media qualifiers remain explicit errors.

The output contains 16 commands in one batch and one draw call. C99 smoke validates all 18 IDs, 21 records, selector/source indices, colors, malformed records, runtime switching, and two reads. Compile-disabled feature 71 returns `NOT_COMPILED` and rejects section 61.

## Pass criteria

- All 18 colors and all 16 glyph X/Y checks match; geometry reports 70 exact and two documented deltas.
- All 26 rules preserve import order, exactly three media rules are suppressed, and duplicate imports execute once.
- All three negative manifests fail without output; legacy bake without the directive emits no section 54 or 61.
- Repeated bakes are byte-identical, physical preorder is valid, and reference RGBA reproduces exactly.
- `tools/css1_cascade_evidence.py --bake <athena_bake> --smoke <athena_css1_cascade_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_cascade_smoke athena_css1_cascade_disabled_smoke -j 4
py -3 tools/css1_cascade_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_cascade_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_cascade_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
