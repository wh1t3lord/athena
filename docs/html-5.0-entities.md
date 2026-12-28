# HTML 5.0 named character references

## Complete pinned inventory

Case `001188_html50_entities` covers the complete [WHATWG `entities.json`](https://html.spec.whatwg.org/entities.json) inventory at revision `dfb63a41172a0a91253f9165cf6db69cd6a396ca`: **2231 named references in text and 2231 in attributes**, with zero differences. The source is pinned by SHA-256 `8fb666504815040d7dbcbc848848492815e03c6e991bf2d8464193f8e861484d`. Its license is preserved in the case input: CC BY 4.0 for the work and BSD-3-Clause for source-code portions.

The independent oracle is generated directly from the JSON. Every reference appears in a text node and an `id` attribute, separated by `|`. A separate boundary document compares semicolonless text and attribute handling with Brave Browser 159.1.101.68 at 640×480, DPR 1.

## Bounded lookup representation

`tools/generate_html50_entities.py` merges semicolon and legacy semicolonless forms into **2125 sorted records** and emits `tools/html50_entities.inc`:

- **10-byte record**: 16-bit name offset, 8-bit name length, legacy/two-codepoint flags, and two 21-bit codepoints.
- **14004-byte shared name blob**, with no per-name allocations or pointer tables.
- **21-bit little-endian codepoint storage**, sufficient for the Unicode maximum U+10FFFF.
- **Sorted binary search** over case-sensitive names; the decoder still tries the longest name first and applies attribute-specific semicolonless restrictions.

A C++ `static_assert` fixes the record size at 10 bytes. Decoding uses the existing bounded scratch and interns the decoded UTF-8 once. Matched package loading performs no JSON parsing, entity-table construction, or pointer fixups.

## Reproducible checks

```sh
py -3 tools/generate_html50_entities.py --check
py -3 tools/html50_entity_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
```

The runner verifies generated files, all text and attribute values, physical preorder, deterministic repeated packages, input/table/oracle hashes, and the real Brave boundary DOM. The complete named-reference slice is covered; full HTML5 is not claimed by this case.
