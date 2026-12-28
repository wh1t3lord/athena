# HTML 5.0 initial form data set

## Scope and feature switches

This stage adds the C99 `athena_html50_form_encode` API for a precomputed [HTML 5.0](https://www.w3.org/TR/2014/REC-html5-20141028/) semantic image. It shares `ATHENA_HTML50_ENABLED`, optional feature ID 42, and HTML profile 7 with the parser/tree stage. Feature macros default to enabled; define `ATHENA_HTML50_ENABLED=0` to remove the implementation. `athena_config_create()` enables the compiled feature, and `athena_config_set_feature()` controls it at runtime. The form API validates the supplied configuration before reading controls.

```c
athena_config_t config = athena_config_create();
athena_html50_form_request_t request;
char output[2048];
athena_status_t status = athena_html50_form_encode(
    &semantic, &config, form_node, ATHENA_HTML20_FORM_METHOD_POST,
    output, (uint32_t)sizeof(output), &request);
```

The caller owns all storage. The target/body views borrow `output`; content type is a static view. The API performs no allocation, DOM mutation, source parsing, network operation, or script execution. Matched package loading still performs one header read and one aligned payload read. `form=` uses binary ID lookup rather than scanning the document for each external control.

## Implemented initial-state behavior

- Controls are visited in tree order, including `form=`-associated controls outside the form. Empty/missing names and unowned controls are omitted.
- Disabled controls are omitted. A disabled `FIELDSET` disables descendants except descendants of its first `LEGEND` child.
- Text/search/telephone/password strip line breaks. URL and single email trim surrounding ASCII whitespace and strip line breaks. Multiple email trims each comma-separated address.
- Checked checkbox/radio controls use their `value` or `on`; unchecked choices are omitted. An empty file control has the specified empty file entry and becomes `file=` in URL encoding.
- Single selection uses the last selected enabled option, or the first enabled option when none is selected. Multiple selection emits each selected enabled option. Disabled options/groups are omitted. Option text whitespace collapses without a temporary string.
- `TEXTAREA` uses initial text content, with the parser's initial-LF rule, and emits CRLF in the encoded request. `dirname` contributes `ltr`/`rtl` through inherited explicit direction.
- A hidden `_charset_` entry uses the selected canonical encoding name. UTF-8 and Windows-1252/`iso-8859-1` are supported; `001174_html50_activated_forms` covers non-UTF-8 lookup and numeric character references.
- The output follows the W3C URL-encoded form algorithm: spaces become `+`, alphanumeric bytes and `* - . _` remain literal, other bytes use uppercase `%HH`, and newlines become CRLF. GET and POST share the same encoded body.

The `core` fixture produces 20 fields. Its POST target is `submit`; its exact body is stored in [`forms-v1.json`](../tests/cases/001170_html50_forms/golden/forms-v1.json). Its GET target is `submit?` followed by the same bytes.

## Browser oracle and the datalist revision delta

**Brave Browser 159.1.101.68 (Chromium 159)** supplies three independent observations at 640×480 and DPR 1:

1. `Runtime.evaluate` records initial control values, checkedness, ownership, `willValidate`, and `FormData` entries.
2. `Network.requestWillBeSent` records actual GET URLs on a local closed port. The capture uses `HTMLFormElement.prototype.submit.call(form)` because the fixture contains `name="submit"`, which shadows the convenience method.
3. The capture restores each form's original `action`, `method`, and `novalidate` attributes before recording the canonical DOM. `tools/html50_dom.py` reports zero differences from the baked tree.

Chromium 159 includes the `datalist_child=no` control, whereas W3C HTML 5.0 section 4.10.22.4 explicitly excludes controls with a `datalist` ancestor. Athena follows the pinned profile. Excluding that one browser field makes the remaining 20-field GET query byte-identical to Athena's body. The real GET confirms empty file serialization, `%0D%0A` textarea newlines, `%7E` for tilde, and literal asterisk.

## Bounded errors and pending work

Runtime disable returns `UNSUPPORTED_FEATURE`; physical removal returns `NOT_COMPILED`. A small caller buffer returns `OUT_OF_MEMORY`. Valid advanced reference values use the shared bounded sanitizer. [`001171_html50_input_values`](html-5.0-input-values.md) covers advanced grammar, HTML5.0 type fallback, range rounding, and version-specific browser deltas. Activated submit/image coordinates and non-UTF-8 encodings are covered by [`001174_html50_activated_forms`](html-5.0-activated-forms.md). Mutable controls, plugin/keygen values, media, and control-rendering conformance remain subsequent work. The general `form-validation` registry remains `IMPLEMENTING`.

The package is **13,504 bytes**, FNV-1a **`0xF08E5ED4`**, with 23 sections and two sources. C99, C++11, C++20, and physically disabled consumers run against it. Repeated, reversed-manifest, and CRLF builds are byte-identical. `tools/html50_forms_evidence.py --check` regenerates the machine-readable evidence without changes. See [`001170_html50_forms`](../tests/cases/001170_html50_forms/README.md) for commands and pass criteria.
