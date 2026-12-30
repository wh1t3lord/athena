# 001231 — CSS Namespaces Level 3

## What is tested

This case covers `@namespace`, default and prefixed selectors, universal and empty namespaces, local wildcards, attribute namespaces, and escaped/custom identifiers. It also checks duplicate prefix URI updates and undeclared-prefix rejection.

Feature 87 adds section 81 for namespace declarations and section 82 for selector records. Prefix and URI strings use the existing interned string pool and string-ID remap; no secondary string representation or runtime allocation is introduced.

## Inputs

- [`namespaces.html`](input/namespaces.html) — normal document content with local tag and attribute targets.
- [`namespaces.css`](input/namespaces.css) — five namespace declarations and seven selectors, including `svg|rect`, `*|circle`, `|local`, `ext|*`, `[ext|href]`, `a\62|th\69 ng`, and `--custom|x`.
- [`namespaces.athbake`](input/namespaces.athbake) — CSS3 profile with `css-namespaces3`.
- [`invalid.css`](input/invalid.css) and [`invalid.athbake`](input/invalid.athbake) — undeclared-prefix rejection.
- [`invalid-directive.athbake`](input/invalid-directive.athbake) — rejected directive arguments.
- [`namespaces-v1.athb`](golden/namespaces-v1.athb) — 4,032-byte, 26-section package with FNV-1a `0x0CF65D88`.
- [`namespaces-v1.json`](golden/namespaces-v1.json) and [`namespaces-manifest.txt`](golden/namespaces-manifest.txt) — reproducible records and validation contract.

The normative source is [CSS Namespaces Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-namespaces-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Expected behavior

Named prefixes must be declared before use. The duplicate `ext` declaration updates its URI to `http://example.com/ext2` without invalidating selector links. `*|` accepts any namespace, while `|` represents the empty namespace; neither requires a declaration. An unprefixed selector uses the declared default namespace when one exists.

Escaped prefix `a\62` decodes to `ab`; escaped local `th\69 ng` includes the optional escape whitespace and decodes to `thing`. `--custom` is accepted as a custom identifier. Attribute selectors carry a separate attribute flag and are not treated as type-selector matches.

## Pass criteria

- Five namespace declarations and seven selector records match exact prefixes, URIs, local names, namespace links, and flags.
- Every URI and type-selector match is checked through the public C99 API. Default and missing-prefix behavior is explicit.
- Repeated bakes are byte-identical; both invalid inputs fail without output; physical preorder is valid.
- Two sequential C99 reads open the package. Runtime-off lookups return `UNSUPPORTED_FEATURE`; compile-off lookups return `NOT_COMPILED`.
- `tools/css_namespaces3_evidence.py --bake <athena_bake> --smoke <athena_css_namespaces3_smoke> --check` reports **0 changed files**.

The case does not claim complete namespace grammar, full XML namespace processing, or complete CSS3 conformance.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css_namespaces3_smoke athena_css_namespaces3_disabled_smoke -j 4
py -3 tools/css_namespaces3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css_namespaces3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css_namespaces3_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
