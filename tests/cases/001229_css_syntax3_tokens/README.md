# 001229 — CSS Syntax Level 3 tokens

## What is tested

This case exercises all **27 CSS Syntax Level 3 token kinds** through two paths: a caller-owned C99 cursor and a versioned binary token section. It covers identifiers, functions, at-keywords, hashes, strings, bad strings, URLs, bad URLs, delimiters, numbers, percentages, dimensions, Unicode ranges, whitespace, CDO/CDC, punctuation, comments, and EOF.

Feature 85 and section 79 are independent of the CSS2.1 feature/section. Each 24-byte record stores source offset and size, numeric or Unicode payload, a 16-bit unit span, source index, kind, and bit flags. No pointer is serialized.

## Inputs

- [`tokens.html`](input/tokens.html) — one rendered block used to verify the normal document path.
- [`tokens.css`](input/tokens.css) — a normal declaration source with 13 records including EOF.
- [`tokens-only.css`](input/tokens-only.css) — a tokenization source with all 27 kinds and 84 records including EOF. The `source tokens` directive excludes it from semantic declaration parsing while retaining it in the package and token stream.
- [`tokens.athbake`](input/tokens.athbake) — CSS3 profile with `css-syntax3` enabled before the sources.
- [`invalid.athbake`](input/invalid.athbake) — rejected directive arguments.
- [`tokens-v1.athb`](golden/tokens-v1.athb) — 4,160-byte, 25-section package with FNV-1a `0xB800E9A3`.
- [`tokens-v1.json`](golden/tokens-v1.json) and [`tokens-manifest.txt`](golden/tokens-manifest.txt) — reproducible token inventory and validation contract.

The normative source is [CSS Syntax Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-syntax-3/Overview.bs), pinned at `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`. Browser rendering comparison is not applicable to these lexical records; the normal HTML layout remains in the package.

## Expected behavior

The cursor returns one token at a time, one EOF token, and then `ATHENA_STATUS_END_OF_STREAM`. It handles quoted `url()` as a function token, leaves a bad-string newline for the next token, distinguishes physical NUL from EOF, parses numeric payloads without locale conversion, and expands Unicode `?` ranges.

The package contains **97 token records**: 84 for the token-only source and 13 for the normal CSS source. Every kind appears at least once. Unicode records contain `U+00A0 = 160..160`, `U+1?? = 256..511`, and `U+100-1FF = 256..511`. Dimension records contain 12px and 100em with integer/exponent flags.

## Pass criteria

- Standalone checks cover every kind, numeric values, Unicode ranges, non-ASCII flags, hash ID, string quote, and runtime-disabled initialization.
- The binary lookup exposes all 27 kinds, ordered source/begin records, valid unit spans, and one EOF per CSS source.
- Two sequential C99 reads open the package without parsing or reconstruction. Compile-off APIs return `NOT_COMPILED`; compile-off package loading rejects section 79.
- Repeated bakes are byte-identical; the invalid manifest fails without output; physical preorder is valid.
- `tools/css_syntax3_evidence.py --bake <athena_bake> --smoke <athena_css_syntax3_smoke> --check` reports **0 changed files**.

The case does not claim exhaustive CSS tokenization edge cases, stylesheet/rule/declaration grammar, or complete CSS3 conformance.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css_syntax3_smoke athena_css_syntax3_disabled_smoke -j 4
py -3 tools/css_syntax3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css_syntax3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css_syntax3_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
