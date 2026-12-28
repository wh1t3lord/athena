# HTML 5.0 fragment parsing

## Scope and evidence

Stage 4.6.3.3 adds an offline fragment-parsing slice using [WPT parsing resources](https://github.com/web-platform-tests/wpt/tree/master/html/syntax/parsing/resources) at revision **`4ad746aa56904f76f7ae069c404c66de1e30564d`**. The unmodified `tests_innerHTML_1.dat` and `tests4.dat` corpora and their BSD-3-Clause license are committed in `001180_html50_fragments`; `tests6.dat` is shared with `001186_html50_tree` without duplication, and `adoption01#18` is read from the existing adoption corpus.

The supported set contains **104 comparisons with zero DOM differences**: 81 `tests_innerHTML_1` cases, the adoption-agency `div` fragment, nine `tests4.dat` contexts, and 13 `tests6.dat` contexts. Stage 4.11.21 adds raw-text contexts; stage 4.11.24 adds multiline input handling and scoped colgroup text suppression. Every case validates physical preorder, parent ranges, sibling links, and subtree ends. Twenty-two independent Brave captures evaluate `element.innerHTML = source` and compare the resulting childNodes with zero differences at 640×480, DPR 1, using **Brave Browser 159.1.101.68**.

All cases in these selected files are supported. SVG foreign content is excluded. Full HTML5 fragment parsing is not claimed.

## Offline interface and linear representation

Use `athena_bake --html5-fragment <context>` with the normal manifest and `--semantic`. The 17 accepted contexts are `html`, `body`, `div`, `table`, `select`, `frameset`, `caption`, `colgroup`, `tbody`, `tr`, `td`, `textarea`, `style`, `plaintext`, `head`, `title`, and `script`. Unsupported context names return `ATHENA_STATUS_UNSUPPORTED_FEATURE`; using the option with another HTML profile returns a profile mismatch. A physically disabled HTML5 feature returns `NOT_COMPILED`.

The parser creates a synthetic context on the bounded open-element stack. Raw-text contexts initialize RCDATA/RAWTEXT/PLAINTEXT with no appropriate end-tag name, so source such as `</script>` remains text inside the fragment. The context is removed only after EOF:

- its children replace its position among root and foster siblings;
- its linear record is erased without recursion;
- every affected node/attribute index is remapped;
- subtree ranges are recomputed.

The resulting ordinary semantic package has a document root and all fragment children. No context wrapper is serialized, no pointer tree is built, and the binary package/C99 ABI is unchanged. Matched package loading performs no parsing or fragment construction.

## Reproduction

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake --parallel 2
py -3 tools/html50_fragment_evidence.py \
  --bake build/dev-zoom/Debug/athena_bake.exe --check
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_fragment_corpus$"
```

The test is offline and deterministic. `tools/check_manifests.py` validates source hashes, supported/pending inventories, scope limits, CTest registration, and reproducible golden files. Existing HTML5 package and RGBA goldens remain regression guards.
