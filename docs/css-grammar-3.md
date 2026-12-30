# CSS Syntax Level 3 grammar and error recovery

## C99 and binary representation

Feature 88 and `ATHENA_CSS_GRAMMAR3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off parse and lookup APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off APIs return `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

`athena_css_parse` accepts stylesheet, rule, declaration, and component-value modes. It writes caller-owned 24-byte nodes without allocation or recursion. Explicit stack arrays bound nesting; output capacity exhaustion returns `ATHENA_STATUS_OUT_OF_MEMORY`.

Section 83 stores preorder records with begin/end source offsets, parent, first child, next sibling, exclusive subtree end, source index, kind, and bit flags. Standalone indices start at zero. The baker rebases every link to package-global zero-based numbering when combining sources; links never cross source partitions.

`athena_css_parse_nodes` returns a direct contiguous source subview. `athena_css_parse_node_at` uses a package-global node index. Both validate section version, stride, flags, ordering, links, and source boundaries before exposing records.

## Recovery and flags

The declaration parser returns its consumed terminator to the rule loop, preventing a second read after EOF. Closing a nested node clears only the child-level previous-sibling slot and preserves the parent-level chain.

- `QUALIFIED` marks ordinary qualified rules.
- `EMPTY` marks rules without children and stylesheets without rules.
- `SUPPRESSED` marks malformed declarations, invalid at-rules, and empty-value declarations.
- `RECOVERY` marks implicit EOF closure and unmatched-block recovery.
- `IMPORTANT` marks a declaration containing the nine-byte `important` identifier after `!`.

Nested functions and simple blocks use their actual preorder parent rather than the outer declaration. Component-value parsing remains iterative.

## Verified scope

Case `001232_css_grammar3` has 22 nodes across four CSS sources in a 4,352-byte, 26-section package with FNV-1a `0x0515A180`. Its main fixture covers six qualified rules, five declarations, five component values, two suppressed errors, one empty qualified rule, and one EOF-recovered rule. Standalone tests additionally cover `!important`, nested blocks, all parse modes, capacity errors, and independent switches.

Four upstream WPT XHTML inputs execute through inline-style extraction and the real baker:

- `declaration-001.xht`: five nodes and one suppressed malformed-declaration error;
- `blocks-002.xht`: five nodes and one empty qualified rule;
- `eof-001.xht`: four nodes and one recovered rule;
- `at-rule-001.xht`: eleven nodes, one suppressed at-rule error, and three subsequent valid rules.

The pinned inventory classifies all 483 `css/CSS2/syntax/` files: **4 supported / 276 pending / 203 excluded**, including 319 markup tests overall. Inventory FNV-1a is `0x326BEC84`. WPT revision is `4ad746aa56904f76f7ae069c404c66de1e30564d`, tree `b390983ed6d7a6cf9064feee4116670169961f77`.

Complete CSS grammar, nested at-rule grammars, full WPT execution, complete CSS3, and browser-identical rendering are outside this verified scope.

## Validation

```bat
py -3 tools/css_grammar3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css_grammar3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css_grammar3_(smoke|disabled_smoke|corpus)$" --output-on-failure
```

The evidence generator checks repeated-bake identity, invalid-manifest rejection, physical preorder, cross-source links, exact WPT node/flag inventories, the complete classified inventory, package identity, and two sequential C99 reads.
