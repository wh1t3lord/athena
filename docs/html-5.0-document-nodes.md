# HTML 5.0 full-document nodes

## Versioned representation

Optional feature 50 and DOM section version 3 add three node forms without changing the 24-byte node stride or existing packages:

- `TEXT | DOCTYPE` stores a lowercase name in `name_id` and no text. This slice supports the simple `DOCTYPE html` form; public/system identifiers are not claimed.
- `TEXT | PI` stores a processing-instruction target in `name_id` and optional data in `text_id`.
- `TEXT | COMMENT` stores raw comment text in `text_id`, including empty comments.

The manifest directives `html5-document-nodes` and `html5-comments` independently enable features 50 and 49. Package flags `0x0020` and `0x0010` preserve those choices. Existing DOM v1/v2 packages and public C99 ABI are unchanged. A v3 package requires feature 50; feature 49 is required only when a comment node is present.

The complete `tests1.dat` corpus has **112 supported comparisons with zero differences, zero pending, and zero excluded inputs**. Stage 4.11.40 expands the reviewed inventory through `tests26.dat` to **933 inputs: 764 supported comparisons, 0 pending, and 169 explicit exclusions**, with **150 zero-difference Brave fixtures**. Fourteen exclusions are fragment records, one requires public/system DOCTYPE metadata, 153 require SVG/MathML namespaces, and one records the `ThickSpace` upstream/Chromium delta. Full HTML5, foreign-content, and public/system DOCTYPE conformance are not claimed. Complete named references are covered by case `001188_html50_entities`.

## Linear loading and evidence

Document nodes share the existing 24-byte linear record, interned strings, parent/sibling links, and subtree ranges. No parallel pointer tree or additional section is needed. Matched loading performs header/payload reads without parsing, allocations, or pointer fixups.

Case `001187_html50_document_nodes` checks 17 nodes, all three node types, after-body placement, runtime switches, and compile-disabled behavior. C++20 bake checks repeated, reordered, and CRLF-identical output. Case `001186_html50_tree` checks all 112 upstream trees and 14 feature-specific Brave comparisons.

The pinned browser is **Brave Browser 159.1.101.68** at 640×480, DPR 1. Metadata includes DOCTYPE type 10, PI type 7 with target/data, and comment type 8. New metadata uses LF line endings and canonical-LF FNV-1a hashes.

## Reproduction

```sh
cmake --build build/vs26 --config Debug --target athena_document_smoke athena_document_disabled_smoke athena_document_bake_smoke
ctest --test-dir build/vs26 -C Debug --output-on-failure -R "athena_(document|html50_tree)"
py -3 tools/document_evidence.py --check
py -3 tools/check_manifests.py
```

Use equivalent executable paths without `.exe` on non-Windows hosts. The normal test suite is offline; browser access is needed only when refreshing a reference.
