# HTML 5.0 basic adoption agency

## Scope and evidence

Stage 4.6.3.2.1 implements a supported adoption-agency slice using [WPT tree-construction resources](https://github.com/web-platform-tests/wpt/tree/master/html/syntax/parsing/resources) at revision **`4ad746aa56904f76f7ae069c404c66de1e30564d`**. `adoption01.dat` and `adoption02.dat` are committed unchanged with the WPT BSD-3-Clause license.

The supported set contains **13 comparisons with zero differences**. `tools/html50_adoption_evidence.py` parses expected WPT trees independently, invokes the actual baker, and compares the resulting preorder DOM. The full 22-input corpus is **`IMPLEMENTING`**, not a completed conformance claim.

Supported behavior includes direct furthest-block adoption, no-furthest-block closing, exact-node formatting closure, nested active-formatting entries, clone chains, bookmarks, inner-loop removal after three iterations, and text following the new formatting clone.

## Linear tree changes

`html5_move_subtree` moves contiguous records and remaps node indices, attribute owners, open-element entries, and active-formatting entries. Subtree size is computed iteratively from current child/sibling links because `subtree_end` is stale for open nodes. Open insertion retains the existing last child rather than dropping it.

The adoption implementation finds the last matching active-formatting entry, finds the first special block below it, tracks the original furthest block through reorder operations, and inserts the new formatting clone before that block in the open stack. Non-active inner entries are removed; active entries are cloned with attributes. After three inner iterations, subsequent active entries are removed as required by the algorithm.

No pointer tree, recursion, package-layout change, C99 API change, or runtime DOM construction is added. Existing HTML5 package and RGBA goldens remain byte-identical.

## Explicit pending and excluded cases

The following remain pending and are not silently counted as passing:

- `adoption01#5` and `#14`: nested/deep special-block clone layering;
- `adoption01#6` and `#11`: foster parenting and table-cell integration;
- `adoption01#17`: repeated paragraph/formatting recovery;
- `adoption02#2`: address/style and duplicate formatting recovery;
- `adoption02#3`: `nobr`, table, and marquee recovery.

`adoption01#13` requires SVG/foreign-content namespaces. `adoption01#18` requires document-fragment parsing and belongs to stage 4.6.3.3. These two exclusions are explicit in the evidence.

## Reproduction

Case [`001179_html50_adoption`](../tests/cases/001179_html50_adoption/README.md) contains the unmodified inputs and machine-readable evidence. Run:

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake --parallel 4
py -3 tools/html50_adoption_evidence.py \
  --bake build/dev-zoom/Debug/athena_bake.exe --check
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_adoption_corpus$"
```

The test needs no network access or browser installation. `tools/check_manifests.py` validates source hashes, supported inventory, pending/excluded cases, scope, and reproducible golden files. Existing HTML5 bake tests guard against package regressions.
