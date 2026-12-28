# HTML 5.0 activated form submission and encodings

## Versioned C99 API

`athena_html50_form_encode` remains the no-submitter API and is now a wrapper over `athena_html50_form_encode_submission`. Activated calls supply a 12-byte, versioned descriptor; the existing ABI and output layout are unchanged.

```c
athena_html50_form_submission_t submission;
submission.struct_size = (uint16_t)sizeof(submission);
submission.struct_version = ATHENA_HTML50_FORM_SUBMISSION_VERSION;
submission.submitter_node = image_node;
submission.image_x = 7;
submission.image_y = 9;
submission.flags = 0;

athena_html50_form_request_t request;
char output[2048];
athena_status_t status = athena_html50_form_encode_submission(
    &semantic, &config, form_node, &submission,
    ATHENA_HTML20_FORM_METHOD_GET, output, (uint32_t)sizeof(output), &request);
```

A null descriptor omits every submitter. A non-null descriptor requires `struct_size == sizeof(submission)`, version 1, zero flags, and an enabled submit `INPUT` or submit-type `BUTTON` owned by the same form. Wrong-owner, disabled, datalist-contained, missing, and non-submit controls return `INVALID_ARGUMENT`. Nonzero image coordinates on a non-image submitter are also rejected.

The caller owns all storage. No allocation, DOM mutation, source parsing, constraint validation, scripting, or network transport is performed. Runtime HTML5 disable returns `UNSUPPORTED_FEATURE`; physical removal returns `NOT_COMPILED`.

## Activated behavior

- The selected submitter contributes its `name`/`value` at its tree-order position. Other submit/reset/button controls are omitted.
- Named image controls produce `name.x` and `name.y`; nameless controls produce `x` and `y`. Coordinates are bounded `uint16_t` values and are emitted without a temporary string.
- `formaction` overrides the form action, including an empty override falling back to the document source. `formmethod="get"` and `"post"` override the caller's fallback method.
- External `form=` submitters use the same binary owner lookup as ordinary controls.
- `application/x-www-form-urlencoded` is the supported content type. `multipart/form-data`, `text/plain`, and a corresponding `formenctype` override return `UNSUPPORTED_FEATURE`.

## UTF-8 and Windows-1252

`accept-charset` is examined as an ordered ASCII-whitespace-separated label list. UTF-8 aliases select `UTF-8`; `windows-1252` and `iso-8859-1` select the canonical `windows-1252` encoding. If no supported label exists, encoding returns `UNSUPPORTED_FEATURE`.

Windows-1252 uses a 32-entry lookup for `0x80–0x9F`, direct Latin-1 mappings, and numeric character references for unrepresentable Unicode codepoints. For example, `€` becomes `%80`, while U+1F600 becomes `%26%23128512%3B`. A hidden `_charset_` field contains the canonical selected name.

UTF-8 continues through the original byte-wise percent encoder. Windows-1252 consumes complete bounded UTF-8 runs, so multibyte sequences are never split by sanitization. CRLF normalization, space-to-`+`, uppercase `%HH`, literal `* - . _`, and caller-buffer OOM behavior are shared by both paths.

## Executable evidence

Case [`001174_html50_activated_forms`](../tests/cases/001174_html50_activated_forms/README.md) contains six activated submissions, one activated Windows-1252 submission, and two no-submitter encoding requests. The C99 consumer emits ten request records and validates negative descriptors, wrong owners, disabled controls, unsupported charsets/content types, runtime disable, and bounded output.

**Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1 records nine real submissions through `requestSubmit`, actual mouse events, and `Network.requestWillBeSent`. Athena matches all GET queries and the POST body with **zero unexpected differences**. Image clicks produce exactly `image.x=7&image.y=9` and `x=2&y=3`. Canonical DOM has zero differences after the capture restores form attributes.

The package is **8,064 bytes**, FNV-1a **`0xFC817AD5`**, with 25 sections, one document, three sources, and two sequential reads. C99, C++11, C++20, and physically disabled consumers pass. Repeated, reversed-manifest, and CRLF builds are byte-identical. `tools/html50_activated_evidence.py --smoke <consumer>` generates the request dump; `--check` reproduces all committed evidence.

Mutable control snapshots, keygen/plugin values, multipart/text-plain encoding, and control-rendering parity belong to subsequent stages. The reference is [W3C HTML 5.0 form submission](https://www.w3.org/TR/2014/REC-html5-20141028/#form-submission).
