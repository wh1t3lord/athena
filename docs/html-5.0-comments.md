# HTML 5.0 comment nodes

## Scope and versioned representation

Feature **49**, `ATHENA_FEATURE_HTML_5_0_COMMENTS`, adds optional comment-node support to the offline HTML5 fragment pipeline. `ATHENA_HTML50_COMMENTS_ENABLED` defaults to **1**. The `html5-comments` manifest directive opts into this behavior and sets both the optional feature bit and `ATHENA_PACKAGE_HTML5_COMMENTS` (`0x0010`) in the package flags.

Comment nodes use `ATHENA_DOM_NODE_TEXT | ATHENA_DOM_NODE_COMMENT` and keep raw comment text. The DOM section has **version 2** only for packages produced with `html5-comments`; all pre-existing packages keep version 1 and byte-identical hashes. Other section IDs and version numbers are unchanged. Older semantic loaders that do not know version 2 reject it rather than interpreting comments as ordinary text.

`athena_semantic_open_config` accepts a runtime configuration. Disabling feature 49 at runtime returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. Compiling with `ATHENA_HTML50_COMMENTS_ENABLED=0` returns `ATHENA_STATUS_NOT_COMPILED` for version 2. The existing `athena_semantic_open` remains the default-on wrapper, and matched loading performs no source parsing, DOM construction, allocation, or pointer fixups.

## Case and browser evidence

`001185_html50_comments` bakes `</html><!--abc-->` as an HTML fragment. The result contains implied `head`, `body`, and an after-body comment with text `abc`. The real **Brave Browser 159.1.101.68** capture at 640×480, DPR 1 has zero canonical DOM differences. `tools/html50_dom.py --fragment` compares children of the browser `html` element and its following siblings with the fragment root.

The wider `001180_html50_fragments` corpus now has **91 exact comparisons, nine exact Brave `innerHTML` documents, zero pending cases, and one explicit SVG/foreign-content exclusion**. Full HTML5 parsing and foreign-content conformance are outside this stage's claims.

## Validation

- C99 feature, section-version, text, after-body, and runtime-switch assertions.
- Compile-disabled consumer returning `NOT_COMPILED`.
- C++20 repeated, reordered, and CRLF-identical deterministic baking.
- Real Brave DOM parity and reproducible `comment-v1.json` / `comment-manifest.txt` evidence.
- Existing version 1 package and render regressions remain byte-identical.

Run:

```sh
py -3 tools/comment_evidence.py --check
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_comment"
```

The browser capture is refreshed only through `tools/capture_brave.py --dom`; hosted tests consume the committed capture and require no browser installation.
