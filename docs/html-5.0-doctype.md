# HTML 5.0 public and system DOCTYPE identifiers

## Versioned representation

`ATHENA_PACKAGE_SECTION_DOM_DOCTYPE` is optional section **38**, version 1. It stores one 8-byte record per DOCTYPE carrying identifiers:

- 16-bit DOCTYPE node index;
- 16-bit public string ID;
- 16-bit system string ID;
- 16-bit reserved flags, currently zero.

Existing 24-byte DOM nodes and DOM section version 3 are unchanged. The new section is absent from simple-DOCTYPE packages, preserving their bytes and behavior. Unknown optional sections remain skippable by older readers. The C99 ABI has a new query function without changing existing structures.

## Parser and direct lookup

The tokenizer and semantic baker share the same stack-only PUBLIC/SYSTEM parser. Quoted identifiers are interned and remapped once with the existing string table. `athena_semantic_doctype` validates the DOCTYPE node and optional records, then returns borrowed public/system string views. No allocation, runtime parsing, pointer fixup, or DOM construction occurs during matched loading. Invalid nodes and malformed metadata return explicit statuses.

Case `001189_html50_doctype` verifies PUBLIC-only, SYSTEM-only, and PUBLIC+SYSTEM declarations. It also recovers WPT `tests6#47`. Every package has deterministic repeated output, physical preorder, two sequential reads, and exact Brave DOM parity. Runtime feature switches and the simple-DOCTYPE compatibility path are covered by `athena_doctype_smoke`.

## Run

```sh
py -3 tools/html50_doctype_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_doctype_(smoke|corpus)$' --output-on-failure
```

Public/system DOCTYPE metadata is implemented. Full HTML5 and foreign-content namespaces are not claimed by this case.
