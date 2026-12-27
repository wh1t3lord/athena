# HTML 5.0 fragment parsing

## Scope and evidence

Stage 4.6.3.3 adds an offline fragment-parsing slice using [WPT parsing resources](https://github.com/web-platform-tests/wpt/tree/master/html/syntax/parsing/resources) at revision **`4ad746aa56904f76f7ae069c404c66de1e30564d`**. The unmodified `tests_innerHTML_1.dat` corpus and its BSD-3-Clause license are committed in `001180_html50_fragments`; `adoption01#18` is read from the existing adoption corpus without duplicating the upstream file.

The supported set contains **82 comparisons with zero DOM differences**: 81 `tests_innerHTML_1` cases across `html`, `body`, `div`, `table`, `select`, `frameset`, `caption`, `colgroup`, `tbody`, `tr`, and `td` contexts, plus the adoption-agency `div` fragment. Stage 4.11.1 adds `select#75–78` and `frameset#80`; stage 4.11.2 adds `caption#20–35`; stage 4.11.3 adds `colgroup#36–37`, `tbody#38–47`, `tr#48–58`, and `td#59–74`; stage 4.11.4 adds the empty `html#81`; stage 4.11.5 adds frameset-root `html#8`; stage 4.11.6 adds the versioned after-body comment `html#79`. Every case also validates physical preorder, parent ranges, sibling links, and subtree ends.

All cases in this selected `tests_innerHTML_1` corpus are supported. SVG foreign content is excluded. Full HTML5 fragment parsing is not claimed.

## Offline interface and linear representation

Use `athena_bake --html5-fragment <html|body|div|table|select|frameset|caption|colgroup|tbody|tr|td>` with the normal manifest and `--semantic`. Unsupported context names return `ATHENA_STATUS_UNSUPPORTED_FEATURE`; using the option with another HTML profile returns a profile mismatch. A physically disabled HTML5 feature returns `NOT_COMPILED`.

The parser creates a synthetic context on the bounded open-element stack. Context-specific rules ignore appropriate root/body/frameset tokens, prevent context end tags from popping that synthetic node, and use existing table/foster/adoption behavior. The context is removed only after EOF:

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
