# 001188 — HTML 5.0 complete named character references

## What is tested

This case checks every entry in the pinned WHATWG `entities.json`: **2231 names in text and 2231 names in attributes**, with zero differences. It includes **106 legacy semicolonless forms**, **93 two-codepoint forms**, and **133 forms containing non-BMP codepoints**. The independent expected DOM is generated directly from the WHATWG JSON, never from Athena output.

The generated lookup contains **2125 merged records** and a **14004-byte shared name blob**. Each record is exactly **10 bytes**: a 16-bit name offset, an 8-bit name length, legacy/two-codepoint flags, and two unsigned 21-bit codepoints. Decoding uses sorted binary search and the existing bounded scratch buffer. No runtime JSON parsing occurs during a matched package load.

## Inputs

- [`entities.json`](input/entities.json) — pinned WHATWG named-reference source, 145896 bytes, SHA-256 `8fb666504815040d7dbcbc848848492815e03c6e991bf2d8464193f8e861484d`.
- [`whatwg-LICENSE.md`](input/whatwg-LICENSE.md) — CC BY 4.0 for the work and BSD-3-Clause for source-code portions.
- [`all.html`](input/all.html) and [`all.athbake`](input/all.athbake) — every reference in one text node and one `id` attribute, separated by `|`.
- [`expected-dom.json`](golden/expected-dom.json) — independently generated expected document.
- [`boundary.html`](input/boundary.html) and [`boundary.athbake`](input/boundary.athbake) — semicolonless text and attribute boundaries, including `=` and following ASCII letters.
- [`browser-boundary.json`](golden/browser-boundary.json) — real Brave Browser 159.1.101.68 DOM capture at 640×480, DPR 1.

The WHATWG revision is **`dfb63a41172a0a91253f9165cf6db69cd6a396ca`**. The normative source is [WHATWG named character references](https://html.spec.whatwg.org/entities.json).

## Expected behavior

`athena_bake --semantic` produces the expected `html/head/body/div` document with the exact decoded text and attribute value. Semicolon forms, legacy semicolonless forms, two-codepoint sequences, and non-BMP codepoints all decode exactly. Attribute-specific semicolonless restrictions are preserved. `tools/html50_entities.inc` is regenerated deterministically from the pinned JSON.

## Pass criteria

- `tools/generate_html50_entities.py --check` reports **0 changed** files.
- `tools/html50_entity_evidence.py --bake <athena_bake> --check` reports **2231 text + 2231 attribute comparisons, 0 differences, and 0 changed files**.
- Both the complete document and the boundary package are byte-identical across repeated bakes and satisfy physical preorder.
- The boundary browser comparison reports one document and zero DOM differences.
- Input, generated-table, oracle, and browser-metadata hashes pass.

## Run

From the repository root with a configured `build/vs26`:

```sh
cmake --build build/vs26 --config Debug --target athena_bake -j 4
py -3 tools/generate_html50_entities.py --check
py -3 tools/html50_entity_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
```

The evidence runner uses only committed inputs and goldens; no network or browser is required during testing.
