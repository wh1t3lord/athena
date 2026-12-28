# 001187 — HTML 5.0 full-document nodes

## What is tested

This case validates DOM section version 3 and optional feature 50 for DOCTYPE, processing-instruction, and comment nodes. The document contains `DOCTYPE html`, `<?COMMENT?>`, a before-root comment, implied `head/body`, nested lists, and an after-body comment.

The C99 consumer checks feature bits 49 and 50, two sequential reads, 17 linear nodes, exact node shapes, parent links, names, targets, and text. Runtime disabling of feature 50 returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`; disabling feature 49 is also rejected because this document contains comments. A separate compile-disabled library returns `ATHENA_STATUS_NOT_COMPILED`.

The full WPT/html5lib `tests1.dat` corpus contains **112 supported comparisons with zero differences and zero pending/excluded inputs**. Fourteen feature-specific fixtures match **Brave Browser 159.1.101.68** at 640×480, DPR 1, with zero DOM differences.

## Inputs

- [`document.html`](../001186_html50_tree/input/document.html) and [`document.athbake`](../001186_html50_tree/input/document.athbake) — the shared input and manifest with `html5-comments` and `html5-document-nodes`.
- [`browser-document.json`](../001186_html50_tree/golden/browser-document.json) — real Brave canonical DOM with DOCTYPE type 10, PI type 7, and comment type 8.
- [`document-v1.athb`](golden/document-v1.athb) — the versioned binary package loaded directly by the C99 test.
- [`document-v1.json`](golden/document-v1.json) — package identity, node inventory, source hashes, browser environment, and scope.

Public/system DOCTYPE identifiers and foreign content are outside this slice. The supported binary representation uses `name_id` for the lowercase DOCTYPE name and PI target, and `text_id` for comment/PI data. No pointer fixup or parsing occurs during package loading. Existing DOM v1/v2 packages and C99 ABI remain unchanged.

## Expected behavior

`athena_semantic_open` accepts DOM v3 when feature 50 is compiled and enabled. `athena_semantic_open_config` independently validates feature 50 and feature 49 only when comment nodes are present. `DOCTYPE` is `TEXT | DOCTYPE` with `name_id="html"` and no text; PI is `TEXT | PI` with target `COMMENT` and empty data; comments are `TEXT | COMMENT`. The after-body comment is a child of `html`, not a document-level sibling.

The binary package uses section version 3, package flags `0x0031`, and 17 nodes in physical preorder. A compile-disabled implementation rejects the same package with `NOT_COMPILED`.

## Pass criteria

- C99 default and compile-disabled tests pass on VS2013 and newer supported compilers.
- `athena_document_bake_smoke` produces byte-identical repeated, reordered, and CRLF-normalized packages.
- `tools/document_evidence.py --check` reports **0 changed files** and validates the binary identity, all three node types, after-body placement, and browser comparison.
- `athena_html50_tree_corpus` reports **112 supported comparisons, 0 differences, 0 pending, and 0 excluded**.
- All 14 browser comparisons have zero DOM differences. Existing DOM v1/v2 packages and public C99 ABI remain unchanged.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_document_smoke athena_document_disabled_smoke athena_document_bake_smoke

ctest --test-dir build/vs26 -C Debug --output-on-failure \
  -R "athena_(document|html50_tree)"

py -3 tools/document_evidence.py --check
py -3 tools/check_manifests.py
```

Use equivalent executable paths without `.exe` on non-Windows hosts. Browser capture is needed only to refresh the pinned reference; the normal test suite is offline.
