# HTML 5.0 pattern constraint validation

## C99 API and status model

Pattern validation is part of `athena_html50_form_control_state` and `athena_html50_form_validate`. A supported nonempty value that does not match the complete pattern receives `ATHENA_HTML50_FORM_VALIDITY_PATTERN_MISMATCH` (`0x0004`). Empty values skip pattern evaluation, leaving required/value-missing validation independent.

```c
athena_html50_form_validity_t state;
athena_status_t status = athena_html50_form_control_state(
    &semantic, &config, input_node, &state);

uint16_t invalid[15];
uint16_t count = 0;
uint8_t valid = 0;
status = athena_html50_form_validate(
    &semantic, &config, form_node, invalid, 15, &count, &valid);
```

A malformed pattern is ignored for constraint validation. A valid construct outside the bounded executable grammar, or exhaustion of a grammar limit, returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`; it is not silently converted into a mismatch. Runtime HTML5 disable returns `UNSUPPORTED_FEATURE`, while physical removal returns `NOT_COMPILED`.

The implementation performs no allocation, recursive backtracking, DOM mutation, scripting, event dispatch, focus change, or network operation. Form-level iteration preserves tree order, supports size queries, and reports insufficient caller capacity with `OUT_OF_MEMORY`.

## Bounded Thompson NFA

The parser uses iterative shunting-yard/postfix construction and explicit fragment stacks. Evaluation keeps a 64-bit active-state set and expands split-only closures, so a character is handled without recursive paths or exponential backtracking.

Supported and tested constructs:

- UTF-8 literals, dot, negated and ordinary character classes, codepoint ranges, groups, concatenation, and alternation.
- `*`, `+`, `?`, and `{m,n}` repetition, including an unbounded upper limit. Bounded numeric repetition is limited to eight copies.
- `\d`, `\w`, `\s`, their negated forms, hexadecimal `\xNN`, Unicode `\uNNNN` and `\u{...}` escapes, escaped syntax literals, and common control escapes.
- Leading `^` and trailing `$` in an already full-match pattern.
- Per-token validation of a `type=email multiple` value after comma splitting and whitespace trimming.

The hard limits are 64 NFA states, 64 codepoint ranges, 64 postfix terms, and 64 fragments. Temporary storage is bounded stack storage. UTF-8 decoding rejects malformed sequences and surrogate/out-of-range codepoints.

Backreferences, lookaround, lazy quantifiers, internal anchor assertions, empty alternation branches, generalized identity escapes, and other JavaScript regular-expression behavior outside this grammar return `UNSUPPORTED_FEATURE`. The current stage does not claim complete JavaScript RegExp or complete HTML form-validation conformance.

## Browser and binary evidence

Case [`001173_html50_pattern`](../tests/cases/001173_html50_pattern/README.md) contains 39 supported controls, four explicit unsupported controls, and one malformed-pattern control among the supported states. It produces **15 invalid controls** in tree order. The unsupported form returns `UNSUPPORTED_FEATURE` rather than a partial validity result.

The pinned browser is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. All **39 validity/flag/kind/form-owner states** and the canonical DOM match with zero unexpected differences. The four browser results for unsupported constructs are preserved separately in evidence.

The package is **9,664 bytes**, FNV-1a **`0x33D0DBBF`**, with 23 sections, one document, and two sources. Matched loading performs one header read and one aligned payload read. C99, C++11, C++20, and physically disabled consumers pass. Repeated, reversed-manifest, and CRLF builds are byte-identical.

`tools/html50_pattern_evidence.py --smoke <consumer>` records the actual C99 state dump and compares it with the browser. `--check` reproduces the committed state summary, JSON evidence, and manifest without changes. The reference is [W3C HTML 5.0, 28 October 2014](https://www.w3.org/TR/2014/REC-html5-20141028/#the-pattern-attribute).
