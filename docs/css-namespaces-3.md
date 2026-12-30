# CSS Namespaces Level 3

## Declarations and selector records

Feature 87 and `ATHENA_CSS_NAMESPACES3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime behavior independently. Compile-off APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookups return `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

`@namespace` parses an optional prefix and a quoted or `url()` URI. Prefix and URI are interned and participate in the existing string-ID remap. Repeating a prefix updates its URI in place and preserves selector links.

Section 81 stores 12-byte namespace declarations. Section 82 stores 12-byte selector records with rule/part indices, namespace index, local name, and bit flags for any namespace, empty namespace, local wildcard, and attribute selector.

Unknown named prefixes are rejected. `*|` and `|` do not require declarations. Unprefixed selectors use the default declaration when present; otherwise they have unrestricted namespace behavior.

## Identifier handling

`namespace_identifier` uses the shared CSS Syntax cursor and bounded scratch storage. It decodes hexadecimal escapes and optional escape whitespace to UTF-8 before interning. Invalid codepoints become U+FFFD. The no-prefix selector path restores the original cursor, so ordinary selectors retain their previous behavior.

The fixture verifies `a\62 → ab`, `th\69 ng → thing`, and `--custom`. Generic type and attribute parsers accept namespace prefixes without changing unrelated combinator or dash-match handling.

## Verified inventory

Case `001231_css_namespaces3` contains five declarations and seven selector records in a 4,032-byte, 26-section package with FNV-1a `0x0CF65D88`.

- `svg|rect` returns the SVG namespace URI.
- `ext|*` returns the updated `ext2` URI and accepts any local name.
- `*|circle` and `|local` exercise any/empty namespace flags.
- `[ext|href]` verifies the attribute flag.
- Escaped prefix/local and custom identifiers are checked through public C99 lookup and match calls.

The normative source is CSS Namespaces Level 3 revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`. Complete XML namespace processing and full namespace grammar are outside this scope.

## Validation

```sh
py -3 tools/css_namespaces3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css_namespaces3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css_namespaces3_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence generator checks deterministic repeated baking, both invalid inputs, physical preorder, all declaration/selector records, package identity, and independent compile/runtime switches.
