# 001232 — CSS Syntax Level 3 grammar and recovery

## What is tested

This case covers bounded iterative parsing in stylesheet, rule, declaration, and component-value modes. It checks preorder parent/child/sibling links, exclusive subtree ends, qualified and empty rules, malformed declaration suppression, invalid at-rule recovery, implicit EOF closure, `!important`, nested component blocks, and capacity errors.

Feature 88 adds 24-byte grammar records in section 83. The baker rebases local tree indices into package-global indices while retaining source partitions. Runtime and compile-time switches are tested independently.

## Inputs

- [`grammar.html`](input/grammar.html), [`grammar.css`](input/grammar.css), and [`grammar.athbake`](input/grammar.athbake) — ordinary qualified and empty rules.
- [`malformed.css`](input/malformed.css) — a declaration without a colon or value.
- [`eof.css`](input/eof.css) — an unterminated declaration block.
- [`at-rule.css`](input/at-rule.css) — an invalid `@ import` followed by valid rules.
- [`invalid.athbake`](input/invalid.athbake) — rejected directive arguments.
- [`wpt/`](input/wpt/) — four unmodified upstream XHTML fixtures at pinned WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 483 `css/CSS2/syntax/` blobs with Git identities and explicit supported/pending/excluded status.
- [`grammar-v1.athb`](golden/grammar-v1.athb) — 4,352-byte, 26-section package with FNV-1a `0x0515A180`.
- [`grammar-v1.json`](golden/grammar-v1.json) and [`grammar-manifest.txt`](golden/grammar-manifest.txt) — reproducible evidence and the validation contract.

## Expected behavior

A consumed semicolon, closing brace, or EOF terminates a declaration exactly once. A closing brace preserves the parent rule's previous-sibling link; EOF closes unterminated blocks with the recovery flag. Empty qualified rules remain in the tree, while malformed declarations and invalid at-rules produce suppressed error nodes and later valid rules continue parsing.

Each serialized source begins with a stylesheet root whose subtree ends at the source partition boundary. Parent, first-child, next-sibling, and subtree indices remain within that source and use package-global zero-based numbering.

The four upstream inline style blocks produce respectively 5, 5, 4, and 11 grammar nodes. Their qualified rules, declarations, suppressed errors, empty blocks, and recovery flags must match [`grammar-v1.json`](golden/grammar-v1.json).

## Environment and references

The grammar tests are structural and do not claim a browser-pixel comparison. The normative source is [CSS Syntax Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-syntax-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/CSS2/syntax`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/CSS2/syntax), tree `b390983ed6d7a6cf9064feee4116670169961f77`. The generator extracts each fixture's single inline `<style>` body and passes it through the real grammar baker. The original XHTML files are retained byte-for-byte.

## Pass criteria

- The main package has 22 nodes across four CSS sources: six qualified rules, five declarations, five component values, two suppressed errors, one empty qualified rule, and one EOF-recovered rule.
- Standalone tests exercise all four parse modes, sibling-chain integrity, nested blocks, `!important`, runtime disable, invalid arguments, and bounded capacity.
- Four WPT fixtures execute with exact node and flag inventories. The other 276 tests remain explicitly pending; 203 reference/support/metadata files are excluded with reasons.
- Repeated bakes are byte-identical; invalid input fails without output; physical DOM preorder is valid.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/css_grammar3_evidence.py --bake <athena_bake> --smoke <athena_css_grammar3_smoke> --check` reports zero changed files.

This case does not claim complete CSS grammar, execution of the full WPT suite, complete CSS3 conformance, or browser-identical rendering.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css_grammar3_smoke athena_css_grammar3_disabled_smoke --parallel 8
py -3 tools/css_grammar3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css_grammar3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css_grammar3_(smoke|disabled_smoke|corpus)$" --output-on-failure
```
