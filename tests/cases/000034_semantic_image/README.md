# 000034 — Linear semantic image and lookup APIs

## What is tested

The pinned semantic package, two-read loading on C99/C++11/C++20, structural validation, preorder DOM traversal, interned strings, HTML attributes and decoded text, ID lookup, CSS rule/selector/declaration tables, and tag/ID/class binary lookup.

## References

- `athena.h`, sections 07B and 29, plus `ATHENA_SEMANTIC_ENABLED` and feature bit 25.
- `docs/semantic-image.md` and `docs/binary-format.md` for record and ownership rules.
- `golden/semantic-v1.athb` and `golden/manifest.txt` for the expected 2,624 bytes and FNV-1a `0x9AD323B7`.
- `input/semantic.athbake` for two documents sharing one CSS source.

A browser rendering reference is not applicable to this binary/semantic test. HTML tree construction, CSS cascade, layout, and painting are covered by later stages.

## Inputs and environment

- The first HTML document contains metadata, two IDs, class attributes, a data attribute, a title entity, and text containing named and numeric character references.
- The second document verifies independent roots and shared CSS/string storage.
- CSS contains type, ID, class, and descendant selectors, an important declaration, a function value, and a case-sensitive custom property.
- The package is loaded into a caller-owned 64-byte-aligned stack buffer on all supported language modes.

## Expected behavior

- Package loading performs exactly two callbacks. `athena_semantic_open` validates direct views without allocation, source parsing, pointer fixups, or DOM construction.
- The image contains 34 nodes, 12 attributes, 45 unique strings, four rules, seven selector parts, five declarations, seven CSS lookup entries, three ID entries, and three class entries.
- Document 0 has 24 preorder nodes and document 1 has 10. `card`, `main`, and `secondary` resolve through binary ID lookup.
- `DATA-ROLE` finds `data-role="preview"`; class values remain case-sensitive and preserve spaces. `Alpha & β` and `Semantic & lookup` are decoded from source entities.
- `.layout .card` has two selector parts. Its color declaration is important, and the padding value remains `calc(4px + 2px)`. `--Accent` preserves case and its custom-property flag.
- Tag lookup folds ASCII case, while class and ID lookup remain case-sensitive. Returned ranges reference the original rule and selector part.
- Corrupted subtree/string metadata and a missing required semantic feature are rejected without exposing a partially initialized image.
- The C99 test prints `athena semantic C99 smoke: success`; C++ consumers print `athena semantic smoke: success (C++11)` or `(C++20)`.

## Pass criteria

All assertions pass on VS2013/2017 for C99/C++11, VS2019/2022/2026 and WSL GCC/Clang for C99/C++11/C++20, including ASan/UBSan. Golden size, content ID, and header versions match the manifest.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_semantic_(smoke|cpp11_smoke|cpp20_smoke)$' --output-on-failure
```
