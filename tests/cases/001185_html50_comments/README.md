# 001185 — HTML 5.0 versioned comment node

## What is tested

This case verifies optional feature **49** and DOM section **version 2** for HTML5 comment nodes:

- `html5-comments` sets the optional feature bit and package flag `0x0010`;
- `</html><!--abc-->` produces implied `head`, `body`, and an after-body comment;
- comment data remains raw `abc` under `ATHENA_DOM_NODE_TEXT | ATHENA_DOM_NODE_COMMENT`;
- `athena_semantic_open_config` enforces independent runtime enable/disable;
- `ATHENA_HTML50_COMMENTS_ENABLED=0` returns `NOT_COMPILED` for version 2;
- repeated, reordered, and CRLF-identical baking is deterministic;
- real Brave DOM comparison has zero differences.

The package is 1024 bytes with 23 sections and loads in two sequential reads. Existing version 1 packages are unchanged.

## Inputs

- [`comment.html`](input/comment.html) — after-body comment fragment.
- [`comment.athbake`](input/comment.athbake) — HTML5.0/CSS3 recipe with `html5-comments`.
- [`site.css`](input/site.css) — empty deterministic stylesheet.
- [`comment-v1.athb`](golden/comment-v1.athb) — version 2 package.
- [`browser-comment.json`](golden/browser-comment.json) — actual Brave capture.
- [`dom-summary.json`](golden/dom-summary.json) — zero-difference fragment comparison.
- [`comment-v1.json`](golden/comment-v1.json) — behavior, version, browser, and scope evidence.

## Expected behavior

The fragment has `head`, `body`, then a comment with text `abc`. The comment is a text node with the comment flag; it is not a tag or an HTML text run. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile disabling returns `NOT_COMPILED`.

Full HTML5 and SVG/foreign-content conformance are outside this case's claims. The wider fragment corpus has 91 supported comparisons, nine exact Brave `innerHTML` documents, zero pending cases, and one explicit SVG exclusion.

## Pass criteria

- `athena_comment_smoke` validates feature 49, DOM v2, raw text, after-body placement, and runtime switches.
- `athena_comment_disabled_smoke` validates the compile-disabled status.
- `athena_comment_bake_smoke` reproduces the golden repeatedly, reordered, and with CRLF sources.
- `athena_comment_corpus` validates the Brave oracle and generated evidence with **0 changed files**.
- Existing package and renderer tests retain their behavior.

## Run

```sh
py -3 tools/comment_evidence.py --check

cmake --build build/dev-zoom --config Debug \
  --target athena_comment_smoke athena_comment_disabled_smoke \
  athena_comment_bake_smoke --parallel 2

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_comment"

py -3 tools/check_manifests.py
```

See [`docs/html-5.0-comments.md`](../../../docs/html-5.0-comments.md) for the version and ownership contract.
