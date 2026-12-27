# HTML 5.0 caller-owned form snapshots

## Versioned C99 API

`athena_html50_form_encode_snapshot` adds caller-owned control overrides to the no-submitter and activated form APIs. Existing `athena_html50_form_encode` and `athena_html50_form_encode_submission` calls pass a null snapshot and preserve their behavior.

```c
athena_html50_control_snapshot_t records[2];
records[0].struct_size = (uint16_t)sizeof(records[0]);
records[0].struct_version = ATHENA_HTML50_CONTROL_SNAPSHOT_VERSION;
records[0].node_index = text_node;
records[0].flags = ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE;
records[0].state = 0;
records[0].reserved = 0;
records[0].value = athena_text_view_from_z("changed");

athena_html50_form_snapshot_t snapshot;
snapshot.struct_size = (uint16_t)sizeof(snapshot);
snapshot.struct_version = ATHENA_HTML50_CONTROL_SNAPSHOT_VERSION;
snapshot.control_count = 1;
snapshot.reserved = 0;
snapshot.controls = records;

athena_html50_form_request_t request;
char output[2048];
athena_status_t status = athena_html50_form_encode_snapshot(
    &semantic, &config, form_node, 0, &snapshot,
    ATHENA_HTML20_FORM_METHOD_POST, output, (uint32_t)sizeof(output), &request);
```

Records must be strictly sorted by unique `node_index`, enabling binary lookup without allocation or an auxiliary cache. All records, values, the semantic image, and output remain caller-owned. Athena retains no pointers after the call and never mutates the DOM.

The same struct version identifies the form snapshot and its records. Every record validates its size, version, reserved field, flags, state, node, ownership, and value pointer before any output is written. Invalid records return `INVALID_ARGUMENT`; file-value overrides return `UNSUPPORTED_FEATURE` because no file upload is synthesized.

## Override behavior

- `ATHENA_HTML50_CONTROL_SNAPSHOT_VALUE` replaces the submitted value of INPUT, TEXTAREA, BUTTON, or OPTION controls and is sanitized/encoded through the same bounded path as initial values.
- `ATHENA_HTML50_CONTROL_SNAPSHOT_CHECKEDNESS` replaces checkbox/radio checkedness. Unchecked controls are omitted; the last checked radio in tree order wins within its form/name group.
- `ATHENA_HTML50_CONTROL_SNAPSHOT_SELECTEDNESS` replaces option selectedness. Multiple select emits every selected enabled option. Single select uses the last selected option and falls back to the first enabled option when none is selected, matching Chromium's all-off behavior.
- VALUE and CHECKEDNESS/SELECTEDNESS flags can be combined where the control type permits. Textarea overrides use the supplied value instead of initial child text and still normalize newlines to CRLF.
- Activated submitter values, formaction/formmethod overrides, image coordinates, UTF-8, and Windows-1252 continue through the existing implementation.

Snapshots affect form encoding only. Constraint-validation APIs still evaluate the initial immutable document until the dedicated DOM-mutation stage. No file contents, plugin values, keygen values, network transport, scripting, events, or DOM mutations are performed. Named keygen and object controls return `UNSUPPORTED_FEATURE` explicitly.

## Executable evidence

Case [`001175_html50_form_snapshots`](../tests/cases/001175_html50_form_snapshots/README.md) records initial, changed, all-off, and repeated-initial requests. The changed case activates a submitter and overrides text, checkbox/radio, single/multiple options, option values, and textarea content. All-off verifies the single-select fallback. Repeated initial proves that no override state is retained.

**Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1 executes the same three independent DOM scenarios. All three real GET queries and four C99 request records match with **zero unexpected differences**. Canonical DOM has zero differences after browser properties and form attributes are restored.

The package is **6,272 bytes**, FNV-1a **`0xBCF341D7`**, with 23 sections, one document, two sources, and two sequential reads. C99, C++11, C++20, and physically disabled consumers pass. Repeated, reversed-manifest, and CRLF builds are byte-identical. `tools/html50_snapshot_evidence.py --smoke <consumer>` generates actual request evidence; `--check` reproduces it without changes.

The reference is [W3C HTML 5.0 constructing the form data set](https://www.w3.org/TR/2014/REC-html5-20141028/#constructing-the-form-data-set).
