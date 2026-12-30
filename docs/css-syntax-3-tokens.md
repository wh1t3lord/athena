# CSS Syntax Level 3 tokens

## C99 cursor and binary records

`ATHENA_CSS_SYNTAX3_ENABLED` defaults to enabled. Feature 85 has an independent runtime switch in `athena_feature_extension_t`. Compile-off cursor and lookup APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off cursor initialization returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

`athena_css_syntax_cursor_init` borrows the input byte view. `athena_css_syntax_next` returns tokens without allocation, locale conversion, recursion, or mutable global state. After the EOF token, the next call returns `ATHENA_STATUS_END_OF_STREAM`.

Section 79 stores 24-byte records: 32-bit source offset/size, numeric or Unicode payload, 16-bit unit offset/size and source index, plus 8-bit kind and flags. `athena_css_syntax_tokens` returns a contiguous source subview using binary lookup; `athena_css_syntax_token_at` validates and copies one record. Validation rejects bad kinds/flags, malformed unit ranges, out-of-order records, and invalid Unicode ranges.

## Token-only sources

The `css-syntax3` manifest directive is valid for the CSS3 profile. `source tokens <path>` registers a CSS source for tokenization without parsing it as stylesheet declarations. The directive must precede the source. Token-only files cannot be resolved as `@import` style sources.

This separation is required for `bad-string` and `bad-url`: the tokenizer must expose them even when the declaration parser would reject the same source. Normal CSS and token-only sources share the same versioned package and two-read loading path.

## Verified inventory

Case `001229_css_syntax3_tokens` contains **97 records** across two CSS sources and all 27 token kinds. The package is **4,160 bytes in 25 sections**, FNV-1a `0xB800E9A3`.

Verified payloads include:

- integer number `42`, percentage `25%`, dimension `12px`, exponent dimension `1e2em = 100em`;
- `U+00A0 = 160..160`, `U+1?? = 256..511`, and `U+100-1FF = 256..511`;
- quoted URL as `FUNCTION url(` rather than a URL token;
- bad-string newline left for the next token, bad-url remnants, comments, CDO/CDC, punctuation, and EOF;
- non-ASCII, hash-ID, string-quote, integer, exponent, and Unicode-suffix bit flags.

The reference is CSS Syntax Level 3 revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`. Lexical records use a specification oracle; browser rendering comparison is not applicable. Full stylesheet grammar and exhaustive tokenization conformance remain separate work.

## Validation

```sh
py -3 tools/css_syntax3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css_syntax3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css_syntax3_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence generator checks deterministic repeated baking, invalid manifests, physical preorder, source partitions, all kinds, payloads, and package identity. C99 default and compile-disabled smokes validate the cursor, runtime switch, two reads, and binary lookup.
