# HTML 5.0 upstream tokenizer differential

## Scope

Stage 4.6.3.1 adds an offline differential harness for the actual HTML5 tokenizer in `tools/athena_bake.cpp`. The test-only `--html5-tokenize` mode exposes tokens produced by the same `html5_next` function used by document baking. It does not add a second parser, change the public C99 API, alter binary packages, or perform runtime parsing during package loading.

The corpus is pinned to [`html5lib/html5lib-tests`](https://github.com/html5lib/html5lib-tests) revision **`c5495c539ca8a79c3c5107f5f14010bcff9a35d5`**. The two committed JSON inputs retain upstream's MIT license. Token output, rather than browser DOM shape, is the correct oracle for this slice. WPT tree-construction and fragment cases follow with separate canonical Brave DOM comparisons.

## Executable coverage

There are **114 executed comparisons and zero differences**:

- `test1.test`: 75 cases covering ordinary DOCTYPE forms, start/end tags, attributes, comments, Script initial state, character references, PLAINTEXT, and malformed unquoted values.
- `test2.test`: 39 cases covering DOCTYPE public/system identifiers and force-quirks behavior, numeric references, void/self-closing tags, invalid end tags, processing instructions, quoted attribute names, and empty-end-tag recovery.

The implementation preserves actual comment data, parses DOCTYPE identifiers and correctness, folds tag/attribute names appropriately, ignores end-tag attributes, coalesces adjacent character tokens, and emits html5lib-compatible processing-instruction records. Tree construction continues to skip comment, DOCTYPE, processing-instruction, and ignored tokens.

Character references use an HTML5-only longest-match path with a separate attribute mode. Named references accept the existing lookup tables and legacy aliases; numeric references handle decimal/hexadecimal digits, optional semicolons, overflow, surrogates, and U+FFFD replacement. Legacy HTML and XHTML profiles retain their previous decoders. The existing `001169_html50_parser` package and RGBA evidence remain byte-identical.

## Input and memory contract

`athena_bake --html5-tokenize <html>` accepts short direct input. `--html5-tokenize --stdin` reads at most 65,536 UTF-8 bytes and rejects longer input. `--initial-state` accepts `data`, `rawtext`, `rcdata`, `plaintext`, or `script`; `--last-start-tag <name>` supplies the appropriate raw-text end tag.

Stdin is used by the differential runner so non-ASCII input does not pass through Windows ANSI `argv` conversion. Raw text reaches EOF even for empty trailing chunks, and comment EOF drops an unmatched trailing `--` as required by the token state. The runner has a 10-second timeout per case and sets `MSYS_NO_PATHCONV=1` for Git Bash compatibility.

No package, DOM, allocation cache, global state, or serialized pointer is created by token dump. Pending character bytes use the existing bounded Athena vector/resource policy, and output is streamed as JSON. `ATHENA_HTML50_ENABLED` remains default-on; an independent baker build with `ATHENA_HTML50_ENABLED=0` compiles and returns `ATHENA_STATUS_NOT_COMPILED` from this mode.

## Explicit limits

One upstream case expects a literal NUL in the token stream. It is listed as **one explicit unsupported input** because Athena's validated HTML5 source profile rejects literal NUL. Numeric NUL references remain supported and produce U+FFFD. Parse-error codes and locations are not compared, the complete named-entity inventory is not claimed, and full tokenizer, tree-construction, and fragment conformance remain separate stages.

## Reproduction

Case [`001178_html50_tokenizer`](../tests/cases/001178_html50_tokenizer/README.md) contains the unmodified inputs and machine-readable evidence. Run:

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake --parallel 4
py -3 tools/html50_tokenizer_evidence.py \
  --bake build/dev-zoom/Debug/athena_bake.exe --check
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_tokenizer_corpus$"
```

The test needs no network access or browser installation. `tools/check_manifests.py` validates source hashes, the comparison inventory, documented limits, and reproducible golden files. The existing HTML5 bake tests guard against package regressions.
