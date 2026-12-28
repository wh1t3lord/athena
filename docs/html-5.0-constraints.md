# HTML 5.0 basic constraint validation

## C99 API

`athena_html50_form_control_state` computes an 8-byte control result with 16-bit validity flags, 16-bit control flags, a form-owner index, and a control kind. `athena_html50_form_validate` iterates candidate controls in tree order and writes invalid node indices to caller storage.

```c
athena_html50_form_validity_t state;
athena_status_t status = athena_html50_form_control_state(
    &semantic, &config, control_node, &state);

uint16_t invalid[16];
uint16_t count = 0;
uint8_t valid = 0;
status = athena_html50_form_validate(
    &semantic, &config, form_node, invalid, 16, &count, &valid);
```

Call `athena_html50_form_validate` with `invalid_nodes=NULL` and capacity zero to measure the required count. A non-null undersized array returns `OUT_OF_MEMORY` after computing the total count and valid flag. Runtime feature disable returns `UNSUPPORTED_FEATURE`; physical feature removal returns `NOT_COMPILED`. The APIs allocate nothing and do not dispatch events, mutate the DOM, change focus, submit, or run scripts.

## Implemented behavior

- Required text, checkbox, radio group, select placeholder, multiple select, and textarea.
- Readonly, hidden, disabled, datalist, output/object/fieldset, and non-submit button exclusion. A disabled `FIELDSET` exempts descendants of its first `LEGEND`.
- Datalist descendants can retain `VALUE_MISSING` while barred from form-level invalid iteration, matching Chromium's `ValidityState` and `willValidate` behavior.
- Email ABNF and trimmed multiple-address lists, plus absolute-URL scheme validation.
- Exact scaled-decimal number min/max/step, date min/max, and time steps in milliseconds. Range is clamped before validation. Step base is `min` when valid, otherwise the current value.
- Initial `badInput`, custom error, and dirty-value length flags remain clear.

Supported pattern values use the bounded Thompson NFA documented in [`html-5.0-pattern.md`](html-5.0-pattern.md). Unsupported JavaScript constructs and datetime/month/week/datetime-local constraint attributes return `UNSUPPORTED_FEATURE` until their dedicated grammars are implemented. Mutable controls, custom error messages, unbounded decimal arithmetic, and control-rendering conformance remain outside this slice.

## Executable evidence

Case [`001172_html50_constraints`](../tests/cases/001172_html50_constraints/README.md) contains 38 controls. Its package is **11,200 bytes**, FNV-1a **`0x3283F6BA`**, with 23 sections and two sources. C99, C++11, C++20, and disabled consumers validate representative states, form invalid ordering, capacity handling, and feature switches. Deterministic repeated/reordered/CRLF builds are byte-identical, and matched loading uses two reads.

The browser is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. All **38 validity/flag/kind/owner states** match, with **16 invalid controls** in tree order and zero canonical DOM differences. `tools/html50_constraints_evidence.py --smoke <consumer>` records the actual C99 state dump; `--check` reproduces all committed evidence without changes. Full form validation remains `IMPLEMENTING` until temporal and mutable constraint behavior is covered.
