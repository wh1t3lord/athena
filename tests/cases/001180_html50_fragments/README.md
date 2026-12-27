# 001180 — HTML 5.0 fragment contexts

## What is tested

This case compares actual Athena fragment packages with independently parsed WPT expected trees. The supported slice contains **82 comparisons with zero differences**:

- `tests_innerHTML_1#1–8` across `body`, `div`, and `html` contexts, including frameset-root handling and empty-document `#81`;
- `tests_innerHTML_1#9–19` across the `table` context;
- `tests_innerHTML_1#20–35` across the `caption` context;
- `tests_innerHTML_1#36–37` across the `colgroup` context;
- `tests_innerHTML_1#38–47` across the `tbody` context;
- `tests_innerHTML_1#48–58` across the `tr` context;
- `tests_innerHTML_1#59–74` across the `td` context;
- `tests_innerHTML_1#75–78` across the `select` context;
- `tests_innerHTML_1#80` across the `frameset` context;
- `tests_innerHTML_1#79` and the empty `html#81` document;
- `adoption01#18` for active-formatting/adoption recovery in a `div` fragment.

Every package is checked for exact document children, physical preorder, parent ranges, first/previous/next sibling links, and subtree ends. The synthetic context element is not serialized.

The oracle is [web-platform-tests](https://github.com/web-platform-tests/wpt) revision **`4ad746aa56904f76f7ae069c404c66de1e30564d`**. The complete `tests_innerHTML_1.dat` file and WPT BSD-3-Clause license are committed unchanged. `adoption01.dat` is referenced from `001179_html50_adoption` without duplicating it.

## Inputs

- [`tests_innerHTML_1.dat`](input/tests_innerHTML_1.dat) — unmodified WPT fragment cases.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — upstream license.
- [`fragment-v1.json`](golden/fragment-v1.json) — comparisons, source hashes, behavior flags, explicit pending cases, and scope limits.

All cases in this selected `tests_innerHTML_1` corpus are supported. Case `html#79` enables optional feature 49 and DOM section version 2 for its after-body comment. SVG foreign content is excluded. Full HTML5 fragment parsing and runtime parsing during matched loading are not claimed.

## Expected behavior

`athena_bake --semantic --html5-fragment <context>` accepts `html`, `body`, `div`, `table`, `select`, `frameset`, `caption`, `colgroup`, `tbody`, `tr`, and `td`. It produces a normal semantic package with a document root and all fragment children. Context end tags do not pop the synthetic context, body/div fragments ignore appropriate root/body/frameset starts, and table fragments share the existing foster/adoption stacks.

At EOF the context is replaced by its children, its linear record is erased, indices are remapped iteratively, and subtree ranges are recomputed. The C99 ABI and binary package format are unchanged.

## Pass criteria

- `tools/html50_fragment_evidence.py --bake <athena_bake>` reports **82 supported comparisons, 0 differences**, **0 pending**, and **1 excluded**.
- `--check` reproduces JSON and manifest with **0 changed files**.
- `athena_html50_fragment_corpus` passes without network access or a browser installation, including three negative checks for unsupported context, profile mismatch, and duplicate options.
- Existing HTML5 package and RGBA goldens remain byte-identical.
- Source hashes, expected-tree inventory, physical preorder checks, scope limits, and manifest guards pass.

## Run

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake --parallel 2

py -3 tools/html50_fragment_evidence.py \
  --bake build/dev-zoom/Debug/athena_bake.exe --check

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_(fragment_corpus|adoption_corpus|bake_smoke)$"

py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. Broader tree-construction and foreign-content corpora belong to separate work in `TASKS.md`; matched binary loading never invokes this parser.
