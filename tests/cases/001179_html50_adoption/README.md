# 001179 — HTML 5.0 extended adoption agency

## What is tested

This case compares actual baked Athena DOM trees with WPT `adoption01.dat` and `adoption02.dat` expected trees. The supported slice has **20 comparisons with zero differences**, including:

- direct and nested furthest-block adoption and no-furthest-block closing;
- active-formatting clone chains, bookmarks, and exact-node closing;
- an eight-iteration outer loop and inner-entry removal after three iterations;
- Noah's Ark three-identical-entry limit and repeated paragraph recovery;
- duplicate `a`/`nobr` recovery, address/style handling, and marquee markers;
- foster parenting and table-cell active-formatting markers;
- subsequent text placement after the new formatting clone.

Every supported package is also checked for physical preorder, valid parent ranges, first/previous/next sibling links, and exact subtree ends. Expected trees come directly from WPT; the runner does not generate them from Athena output.

The oracle is [web-platform-tests](https://github.com/web-platform-tests/wpt) revision **`4ad746aa56904f76f7ae069c404c66de1e30564d`**. WPT's BSD-3-Clause license is preserved in [`wpt-LICENSE.md`](input/wpt-LICENSE.md).

## Inputs

- [`adoption01.dat`](input/adoption01.dat) — unmodified WPT tree-construction cases.
- [`adoption02.dat`](input/adoption02.dat) — additional adoption, style, address, and marquee cases.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — upstream license.
- [`adoption-v1.json`](golden/adoption-v1.json) — supported comparisons, source hashes, behavior flags, and explicit exclusions.

The full 22-input corpus is **`IMPLEMENTING`**. SVG namespaces (`adoption01#13`) and document-fragment parsing (`adoption01#18`) are excluded and assigned to their own stages. No other pending cases remain in this supported 20-input slice.

## Expected behavior

`athena_bake --semantic` produces the same DOM as WPT for every supported input. The new formatting element is inserted immediately after the furthest block in the open stack. Active-formatting reconstruction clones only the missing suffix and respects the latest marker. Fostered descendants use the same open/active stacks and retain physical preorder.

DOM moves use linear vectors and iterative index remapping for every node reference, attributes, open elements, and active formatting. No pointer tree, recursion, or runtime DOM construction is introduced during package loading. The binary package format and public C99 API are unchanged.

## Pass criteria

- `tools/html50_adoption_evidence.py --bake <athena_bake>` reports **20 supported comparisons, 0 differences**, **0 pending**, and **2 excluded**.
- `--check` reproduces JSON and manifest with **0 changed files**.
- `athena_html50_adoption_corpus` passes without network access or a browser installation.
- Existing `001169_html50_parser` package and RGBA goldens remain byte-identical.
- Source hashes, expected-tree inventory, physical preorder checks, documented limits, and manifest guards pass.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake --parallel 2

py -3 tools/html50_adoption_evidence.py \
  --bake build/dev-zoom/Debug/athena_bake.exe --check

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_adoption_corpus$"

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_(smoke|cpp11_smoke|cpp20_smoke|disabled_smoke|bake_smoke)$"

py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. Case `001180_html50_fragments` covers the supported fragment contexts; foreign content and the remaining fragment insertion modes remain separate work.
