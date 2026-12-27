# 001172 — HTML 5.0 basic constraint validation

## What is tested

This case exercises `athena_html50_form_control_state` and `athena_html50_form_validate` on 38 controls. It covers required text/checkbox/radio/select/textarea, radio-group requiredness, placeholder-label options, readonly/hidden/disabled/datalist states, the disabled-fieldset first-legend exception, email ABNF and multiple lists, absolute-URL schemes, numeric min/max/step, clamped range validity, date min/max, time steps in milliseconds, and step-base selection from `min` or the current value.

The C99 API uses compact 16-bit validity and control bit flags. Form validation iterates invalid controls in tree order, filters by `form owner` before evaluating a control, supports a size query and bounded caller arrays, and returns `OUT_OF_MEMORY` for insufficient capacity. It performs no allocation, invalid-event dispatch, focus change, scripting, network operation, or DOM mutation.

The normative reference is [W3C HTML 5.0 constraint validation](https://www.w3.org/TR/2014/REC-html5-20141028/#constraints). The browser oracle is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. All **38 validity/flag/kind/owner states** and **16 invalid controls** match. Canonical DOM has zero differences.

This is the basic constraint slice. Bounded pattern grammar has dedicated evidence in [`001173_html50_pattern`](../001173_html50_pattern/README.md). Datetime/month/week/datetime-local constraints, mutable controls, custom errors, and control-rendering conformance remain separate work. A nonempty supported pattern value reports `PATTERN_MISMATCH` through the bounded NFA; unsupported JavaScript constructs return `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

## Inputs

- [`constraints.html`](input/constraints.html) contains the `constraints`, `pattern`, and `valid_empty` forms with valid and invalid controls.
- [`constraints.athbake`](input/constraints.athbake) selects HTML 5.0/CSS3 and the shared stylesheet.
- [`browser-constraints.json`](golden/browser-constraints.json) is actual `Runtime.evaluate` metadata, including every `ValidityState`, `willValidate`, value, type, and form owner.
- [`state-summary.json`](golden/state-summary.json) is generated from the real C99 state dump, not inferred from the browser.
- [`dom-summary.json`](golden/dom-summary.json) records one canonical DOM comparison with zero differences.

The package is **11,200 bytes**, FNV-1a **`0xA208CAD4`**, with 23 sections, one document, and two sources. Matched loading performs exactly one header read and one aligned payload read. Repeated, reversed-manifest, and CRLF builds are byte-identical.

## Expected behavior

- Required empty text, unchecked required checkbox, unchecked required radio group, placeholder select, empty multiple select, and empty textarea report `VALUE_MISSING`. A required radio is satisfied when any group member is checked, even if another member carries the `required` attribute.
- Readonly, hidden, disabled, and datalist controls expose `BARRED`. Disabled fieldset descendants are barred except controls in its first `LEGEND`. Datalist descendants can still report `VALUE_MISSING` while `willValidate` is false, but are excluded from the form's invalid list.
- Invalid email and relative URL report `TYPE_MISMATCH`; valid examples do not. Multiple email validates each trimmed comma-separated address.
- Number reports underflow, overflow, and exact scaled-decimal step mismatch. Range has already clamped its initial value and does not report underflow. Date reports underflow. Time computes steps in milliseconds. Without `min`, the current value is the step base, so it does not create a mismatch by itself.
- Initial `badInput`, custom error, and dirty-length flags are clear. Range and empty valid controls have no validity bits.
- The `constraints` form returns **16 invalid controls** in this exact tree order:

```text
required_text, required_checkbox, required_radio_none_a, required_radio_none_b,
required_select, required_multiple, required_area, disabled_legend,
email_bad, email_multiple_bad, url_bad, number_under, number_over,
number_step, date_under, time_step
```

The size query returns the same count. Capacity four returns `OUT_OF_MEMORY` after preserving the required count and valid flag. `valid_empty` returns zero invalid controls and `valid=1`. Runtime disable returns `UNSUPPORTED_FEATURE`; physical removal returns `NOT_COMPILED`.

## Pass criteria

- C99, C++11, and C++20 consumers validate representative states, the exact 16-ID invalid list, size query, small buffer, empty form, pattern status, and runtime disable. The disabled consumer checks physical feature removal.
- `tools/html50_constraints_evidence.py --smoke <consumer>` executes the C99 consumer and writes the actual state dump. All 38 states and both form-validation summaries match the browser with zero unexpected differences.
- `tools/html50_dom.py` reports one DOM document with zero differences.
- `tools/html50_constraints_evidence.py --check` reproduces `state-summary.json`, `constraints-v1.json`, and `constraints-manifest.txt` with zero changed files.
- Repeated, reversed-manifest, and CRLF builds match the committed package. `tools/generate_feature_registry.py --check` and `tools/check_manifests.py` pass. Full form validation remains `IMPLEMENTING` until temporal and mutable constraint behavior is covered.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html50_constraints_smoke \
  athena_html50_constraints_cpp11_smoke athena_html50_constraints_cpp20_smoke \
  athena_html50_constraints_disabled_smoke athena_html50_constraints_bake_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001172_html50_constraints/input/constraints.athbake \
  --output build/html50-constraints-work/constraints.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html50_constraints_smoke.exe \
  build/html50-constraints-work/constraints.athb

build/dev-zoom/Debug/athena_html50_constraints_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001172_html50_constraints/input \
  tests/cases/001172_html50_constraints/golden/constraints-v1.athb \
  build/html50-constraints-bake-work

py -3 tools/html50_constraints_evidence.py \
  --smoke build/dev-zoom/Debug/athena_html50_constraints_smoke.exe
py -3 tools/html50_constraints_evidence.py --check
py -3 tools/html50_dom.py \
  --pair tests/cases/001172_html50_constraints/golden/browser-constraints.json:tests/cases/001172_html50_constraints/golden/constraints-v1.athb
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. Refresh browser metadata with `tools/capture_brave.py --dom --forms`, then regenerate the DOM summary and state evidence.
