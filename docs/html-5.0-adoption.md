# HTML 5.0 extended adoption agency

## Scope and evidence

Stages 4.6.3.2.1–4.6.3.2.2 implement a supported adoption-agency slice using [WPT tree-construction resources](https://github.com/web-platform-tests/wpt/tree/master/html/syntax/parsing/resources) at revision **`4ad746aa56904f76f7ae069c404c66de1e30564d`**. `adoption01.dat` and `adoption02.dat` are committed unchanged with the WPT BSD-3-Clause license.

The supported set contains **20 comparisons with zero DOM differences**. `tools/html50_adoption_evidence.py` parses expected WPT trees independently, invokes the actual baker, compares canonical DOM trees, and validates physical preorder, parent ranges, child/sibling links, and subtree ends. The full 22-input corpus remains **`IMPLEMENTING`**: SVG foreign content (`adoption01#13`) and document fragments (`adoption01#18`) are explicit exclusions.

Supported behavior includes direct and nested furthest-block adoption, no-furthest-block closing, exact-node formatting closure, clone chains, bookmarks, an eight-iteration outer loop, inner-loop removal after three iterations, Noah's Ark three-identical-entry limit, repeated paragraphs, duplicate `a`/`nobr` recovery, foster parenting, table-cell markers, and marquee recovery.

## Linear tree changes

`html5_move_subtree` moves contiguous records and remaps every node reference, attribute owner, open-element entry, and active-formatting entry. Subtree size is computed iteratively from current child/sibling links because `subtree_end` is stale for open nodes. A move that already occupies its destination changes links without rotating records.

The new formatting clone is inserted immediately **after** the furthest block in the open stack. The append boundary for a last child is found iteratively from the nearest ancestor with a next sibling. Physical insertion position and logical next sibling are tracked separately, and the last-child cursor is updated with each insertion.

Active-formatting lookup stops at the most recent marker. Cell and marquee markers prevent reconstruction across their scopes; table closing does not incorrectly erase the marquee marker. Reconstruction clones only the missing suffix of the active list. Foster insertion uses the same open/active stacks as adoption and remaps all affected indices.

A final iterative pass recomputes subtree ranges. No pointer tree, recursion, package-layout change, C99 API change, or runtime DOM construction is added. Existing HTML5 package and RGBA goldens remain guarded for byte identity.

## Reproduction

Case [`001179_html50_adoption`](../tests/cases/001179_html50_adoption/README.md) contains the unmodified inputs and machine-readable evidence. Run:

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake --parallel 2
py -3 tools/html50_adoption_evidence.py \
  --bake build/dev-zoom/Debug/athena_bake.exe --check
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_adoption_corpus$"
```

The test needs no network access or browser installation. `tools/check_manifests.py` validates source hashes, supported inventory, exclusions, scope, and reproducible golden files. Existing HTML5 bake tests guard against package regressions. Case `001180_html50_fragments` covers the supported fragment contexts; full foreign-content and remaining fragment insertion modes remain separate stages.
