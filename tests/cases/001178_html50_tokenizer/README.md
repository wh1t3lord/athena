# 001178 — HTML 5.0 upstream tokenizer differential

## What is tested

This case compares Athena's actual offline HTML5 tokenizer with the pinned upstream `html5lib-tests` token streams. It executes **114 comparisons** from `test1.test` and `test2.test`: 75 from test1 and 39 from test2. The same `html5_next` implementation used by the baker is exercised; there is no second parser in the test runner.

Coverage includes Data and Script initial states, start/end tags, attributes and duplicate handling, comments and nested-comment EOF, DOCTYPE names/public/system identifiers and correctness, processing instructions, named/numeric character references, missing-semicolon legacy references, invalid tag openings, and character-token coalescing. Every executed token array matches upstream exactly. Parse-error codes and source locations are outside this slice.

The upstream oracle is [`html5lib/html5lib-tests`](https://github.com/html5lib/html5lib-tests) at **`c5495c539ca8a79c3c5107f5f14010bcff9a35d5`**. Its [tokenizer format](https://github.com/html5lib/html5lib-tests/blob/master/tokenizer/README.md) defines the expected token arrays. The MIT license is preserved in [`html5lib-LICENSE.txt`](input/html5lib-LICENSE.txt). This case does not substitute Brave DOM output for token-level evidence; WPT tree construction and fragment parsing receive their own Brave comparisons in the next slices.

## Inputs

- [`test1.test`](input/test1.test) — unmodified upstream test1 JSON.
- [`test2.test`](input/test2.test) — unmodified upstream test2 JSON.
- [`html5lib-LICENSE.txt`](input/html5lib-LICENSE.txt) — upstream copyright and MIT permission notice.
- [`tokenizer-v1.json`](golden/tokenizer-v1.json) — source hashes, 114 comparisons, zero differences, and the explicit limitation.

One upstream test contains a literal NUL and expects it to survive tokenization. It is recorded as **one explicit unsupported input** because Athena's validated HTML5 input profile rejects literal NUL. It is not silently counted as a pass. Numeric NUL references are different and correctly produce U+FFFD in two executed comparisons.

## Expected behavior

`athena_bake --html5-tokenize --stdin` reads bounded UTF-8 input and emits one JSON token array. `--initial-state` accepts `data`, `rawtext`, `rcdata`, `plaintext`, and `script`; `--last-start-tag` selects the appropriate raw-text end tag. Character tokens are coalesced before entity decoding and JSON output. The input limit is 65,536 bytes, with a 10-second per-case timeout in the differential runner.

Using stdin avoids Windows ANSI conversion in `main(argv)` and preserves UTF-8 exactly. The runner also sets `MSYS_NO_PATHCONV=1` for direct CLI use from Git Bash. The new test-only path creates no package and does not change the binary format, C99 ABI, package loader, or runtime DOM. Building the baker with `ATHENA_HTML50_ENABLED=0` returns `ATHENA_STATUS_NOT_COMPILED`; an independent Clang build verifies this branch.

The existing `001169_html50_parser` package and RGBA goldens remain byte-identical after the tokenizer fixes. This includes preservation of `&apos;` and the existing tree-builder treatment of comment, DOCTYPE, and processing-instruction tokens.

## Pass criteria

- `tools/html50_tokenizer_evidence.py --bake <athena_bake>` executes all applicable cases and reports **114 comparisons, 0 differences, 1 explicit unsupported**.
- `--check` reproduces the JSON and manifest with **0 changed files**.
- The CTest `athena_html50_tokenizer_corpus` passes without network access or a browser installation.
- Source hashes match the pinned files. Changing an input, expected token, parser result, or documented scope fails validation.
- Existing HTML5 deterministic bake tests remain byte-identical, and repository manifest guards pass.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake --parallel 4

py -3 tools/html50_tokenizer_evidence.py \
  --bake build/dev-zoom/Debug/athena_bake.exe --check

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_tokenizer_corpus$"

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_(smoke|cpp11_smoke|cpp20_smoke|disabled_smoke|bake_smoke)$"

py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. No downloads are needed at test time. Full parse-error locations, the complete named-entity inventory, expanded tree construction, adoption agency, and fragment parsing remain separate work.
