# 001179 — HTML 5.0 basic adoption agency

## What is tested

This case compares actual baked Athena DOM trees with WPT `adoption01.dat` and `adoption02.dat` expected trees. The supported slice has **13 comparisons with zero differences**:

- direct furthest-block adoption and no-furthest-block closing;
- nested active-formatting entries and exact-node closing;
- cloned formatting chains and bookmark placement;
- `u/i/code` inner-loop behavior, including active-entry removal after three iterations;
- subsequent text placement after the new formatting clone.

The supported inputs are `adoption01#1–4`, `#7–10`, `#12`, `#15`, `#16`, and `adoption02#1`, `#4`. Expected trees come directly from WPT; the runner does not generate them from Athena output.

The oracle is [web-platform-tests](https://github.com/web-platform-tests/wpt) revision **`4ad746aa56904f76f7ae069c404c66de1e30564d`**. WPT's BSD-3-Clause license is preserved in [`wpt-LICENSE.md`](input/wpt-LICENSE.md).

## Inputs

- [`adoption01.dat`](input/adoption01.dat) — unmodified WPT tree-construction cases.
- [`adoption02.dat`](input/adoption02.dat) — additional adoption, style, address, and marquee cases.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — upstream license.
- [`adoption-v1.json`](golden/adoption-v1.json) — supported comparisons, source hashes, and explicit pending/excluded inventories.

The full 22-input corpus is **`IMPLEMENTING`**, not complete. Seven advanced cases remain pending: nested special-block layering (`adoption01#5`, `#14`), foster parenting (`#6`, `#11`), repeated paragraph recovery (`#17`), address/style recovery (`adoption02#2`), and `nobr`/marquee recovery (`adoption02#3`). SVG namespaces (`adoption01#13`) and document-fragment parsing (`adoption01#18`) are excluded from this slice and assigned to their own stages.

## Expected behavior

`athena_bake --semantic` produces the same preorder DOM as WPT for every supported input. Active formatting entries are not deduplicated. Furthest-block tracking remains attached to the original block through preorder reindexing. `newElement` is inserted before the furthest block in the open stack, so subsequent text follows the clone instead of being merged into it.

DOM moves use linear vectors and iterative index remapping for nodes, attributes, open elements, and active formatting. No pointer tree, recursion, or runtime DOM construction is introduced during package loading. The binary package format and public C99 API are unchanged.

## Pass criteria

- `tools/html50_adoption_evidence.py --bake <athena_bake>` reports **13 supported comparisons, 0 differences**, **7 pending**, and **2 excluded**.
- `--check` reproduces JSON and manifest with **0 changed files**.
- `athena_html50_adoption_corpus` passes without network access or a browser installation.
- Existing `001169_html50_parser` package and RGBA goldens remain byte-identical.
- Source hashes, expected-tree inventory, documented limits, and manifest guards pass.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake --parallel 4

py -3 tools/html50_adoption_evidence.py \
  --bake build/dev-zoom/Debug/athena_bake.exe --check

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_adoption_corpus$"

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_(smoke|cpp11_smoke|cpp20_smoke|disabled_smoke|bake_smoke)$"

py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. Full adoption agency, advanced foster parenting, SVG namespaces, and fragment parsing remain separate work.
