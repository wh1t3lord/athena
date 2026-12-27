# 001170 — HTML 5.0 initial form data set

## What is tested

This case executes `html-profile html5.0` and the C99 `athena_html50_form_encode` API on a precomputed semantic image. It covers tree-order controls, `form=` ownership through the binary ID lookup, disabled controls and disabled `FIELDSET` with the first-`LEGEND` exception, the pinned W3C `DATALIST` exclusion, initial checkedness, checkbox/radio `"on"`, single/multiple `SELECT`, disabled options, an empty file control, `TEXTAREA`, `dirname`, `_charset_` handling in the implementation, and exact GET/POST `application/x-www-form-urlencoded` output. Loading uses one 64-byte header read and one aligned payload read. Form encoding performs no allocation, DOM construction, source parsing, network operation, or script execution.

The normative reference is [W3C HTML 5.0, 28 October 2014](https://www.w3.org/TR/2014/REC-html5-20141028/), especially form ownership, constructing the form data set, and URL-encoded form data. The browser oracle is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. `tools/capture_brave.py --forms --forms-submit --dom` captures initial controls, `FormData`, actual `Network.requestWillBeSent` GET URLs, and the restored canonical DOM. Oracle form attributes are restored after each observed local submission.

This is an initial-form-data-set slice. Constraint validation, mutable submission, plugin/keygen values, advanced date/time/number/range/color value sanitization, media, and control-rendering conformance remain separate work. Valid advanced reference values are sanitized by the shared implementation; `001171_html50_input_values` covers their boundary grammar and scaled-decimal behavior. Activated submit/image buttons and Windows-1252 encoding have dedicated evidence in `001174_html50_activated_forms`.

## Inputs

- [`forms.html`](input/forms.html) contains the `core`, `empty`, `states`, `charset`, and `non_utf8` forms, an externally associated control, disabled/legend/datalist cases, supported initial controls, and advanced states used by the next sanitization slice.
- [`forms.athbake`](input/forms.athbake) selects HTML 5.0/CSS3 and the shared stylesheet.
- [`site.css`](input/site.css) supplies zero body margin/padding and black text.
- [`browser-forms.json`](golden/browser-forms.json) is actual browser metadata, including initial controls, `FormData`, five real GET submissions, and the restored DOM.
- [`dom-summary.json`](golden/dom-summary.json) records one canonical DOM comparison with zero differences.

The package is **13,440 bytes**, FNV-1a **`0x54EDCF7C`**, with 23 sections, one document, and two sources. C99, C++11, and C++20 consumers use the same package. The deterministic bake test checks repeated builds, reversed source declarations, and CRLF-normalized sources.

## Expected behavior

- The `core` POST target is `submit`; its body has **20 fields**. `external` is included through `form="core"`; `legend` survives the disabled fieldset; `blocked`, `disabled`, `disabled_select`, unchecked choices, buttons, output, unowned controls, and the W3C-excluded `datalist_child` do not contribute entries.
- Text strips line breaks; URL and single email trim surrounding whitespace and strip line breaks; multiple email trims comma-separated addresses. A checked checkbox/radio without `value` uses `on`. An empty file contributes `file=` for URL encoding. Single selection uses the last selected option; without a selected option it uses the first enabled option.
- The initial LF in `TEXTAREA` is ignored by tree construction. Submission newlines become CRLF. `text.dir=ltr` and `area.dir=ltr` are separate entries. Spaces become `+`, `~` becomes `%7E`, `*` remains literal, and percent escapes use uppercase hex.
- Chromium 159 includes `datalist_child=no`, while the pinned W3C HTML 5.0 algorithm excludes datalist descendants. This one-field revision difference is recorded explicitly. After removing that field from the real browser GET URL, all **20 fields match exactly**.
- The `empty` form contains only `empty_name=skip`: an empty `name` and a missing `name` are both omitted. The `states` form emits nine valid advanced reference fields, including `range=50` and `color=%23000000`; boundary behavior is covered by `001171_html50_input_values`.
- The `charset` form emits `_charset_=UTF-8` with one field; `non_utf8` now emits `ascii=ascii` through the Windows-1252 path. Unicode lookup and numeric references are covered by `001174_html50_activated_forms`.
- Runtime disabling returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. Physical removal returns `ATHENA_STATUS_NOT_COMPILED`. Invalid arguments and bounded-output OOM are checked.

The exact POST body is:

```text
text=+A%26B%7E*C+&text.dir=ltr&hidden=H&search=+query+&tel=%2B7+123&url=http%3A%2F%2Fhost%2Fab&email=a%40example.com&multiple_email=first%40example.com%2Csecond%40example.com&password=secret&checkbox=on&radio=b&file=&select=b&multiple=a&multiple=b&default_select=a&area=A%26B%0D%0Anext&area.dir=ltr&legend=yes&external=outside
```

## Pass criteria

- All three consumers return success with the exact target/body/content type and 20 core fields. GET prefixes the same body with `submit?`; POST keeps the action as the target and the encoded fields as the body.
- The disabled consumer cannot enable feature 42 and receives `NOT_COMPILED`. A runtime-disabled configuration receives `UNSUPPORTED_FEATURE`.
- The package loads with exactly two reads. Repeated, reversed-manifest, and CRLF builds are byte-identical.
- `tools/html50_dom.py` reports one document with zero differences. `tools/html50_forms_evidence.py --check` regenerates `forms-v1.json` and `forms-manifest.txt` with zero changed files and validates the real browser GET evidence.
- `tools/generate_feature_registry.py --check` and `tools/check_manifests.py` preserve the linked case/evidence records. The general `form-validation` registry remains `IMPLEMENTING`; this case does not mark the complete HTML5 forms feature as conformant.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html50_forms_smoke athena_html50_forms_cpp11_smoke \
  athena_html50_forms_cpp20_smoke athena_html50_forms_disabled_smoke \
  athena_html50_forms_bake_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001170_html50_forms/input/forms.athbake \
  --output build/html50-forms-work/forms.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html50_forms_smoke.exe \
  build/html50-forms-work/forms.athb

build/dev-zoom/Debug/athena_html50_forms_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001170_html50_forms/input \
  tests/cases/001170_html50_forms/golden/forms-v1.athb \
  build/html50-forms-bake-work

py -3 tools/html50_dom.py \
  --pair tests/cases/001170_html50_forms/golden/browser-forms.json:tests/cases/001170_html50_forms/golden/forms-v1.athb
py -3 tools/html50_forms_evidence.py --check
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. To refresh the browser metadata, run `tools/capture_brave.py` with `--browser`, `--html`, `--output`, `--work`, `--dom`, `--forms`, `--forms-submit`, and `--metadata`, then compare the DOM and regenerate evidence. An isolated browser profile is required.
