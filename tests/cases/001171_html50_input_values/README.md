# 001171 — HTML 5.0 advanced input values

## What is tested

This case executes `athena_html50_form_encode` for 41 advanced input controls. It covers HTML 5.0 `date`, `time`, `number`, `range`, and `color`, plus the HTML 5.0 unknown-type text fallback for legacy `datetime` and the HTML 5.1 `month`, `week`, and `datetime-local` states. The implementation validates supported grammar, maps invalid temporal/number values to the empty string, converts global date/time to forced UTC, normalizes colors, and performs range default/clamp/midpoint/step rounding with exact scaled-decimal arithmetic. No locale-sensitive parser, heap allocation, recursion, or floating-point text formatter is used.

The normative reference is [W3C HTML 5.0, 28 October 2014](https://www.w3.org/TR/2014/REC-html5-20141028/), including the date/time microsyntaxes and input-state value-sanitization algorithms. [HTML 5.1](https://www.w3.org/TR/2016/REC-html51-20161101/) is used only to identify the later month/week/datetime-local states and explain profile deltas. The browser oracle is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. Actual initial controls, `FormData`, a real `Network.requestWillBeSent` GET, and canonical DOM are committed in `golden/`.

This case validates advanced value behavior, not constraint validation or control-rendering conformance. Runtime disabling is checked directly; physical feature removal is covered by the shared HTML5 disabled consumer in `001170_html50_forms`.

## Inputs

- [`values.html`](input/values.html) contains 41 controls: valid/invalid global and local dates, UTC transitions across leap day/month/year, invalid leap days and weeks, time fractions, number exponents and invalid numbers, range defaults/clamps/midpoints/steps, and color defaults/case/errors.
- [`values.athbake`](input/values.athbake) selects HTML 5.0/CSS3 and the shared stylesheet.
- [`browser-values.json`](golden/browser-values.json) is actual browser metadata, including the real GET URL and canonical DOM.
- [`dom-summary.json`](golden/dom-summary.json) records one DOM comparison with zero differences.
- [`values-v1.json`](golden/values-v1.json) records the exact 41-field W3C result and every Chromium delta.

The package is **9,920 bytes**, FNV-1a **`0x765FE9EB`**, with 23 sections, one document, and two sources. Loading performs exactly one header read and one aligned payload read. Repeated, reversed-manifest, and CRLF builds are byte-identical.

## Expected behavior

- Legacy `datetime` uses the HTML 5.0 unknown-type text fallback: offsets, invalid dates, spaces, and source spelling are preserved instead of being converted to UTC.
- `date` and `time` enforce calendar-day, hour/minute/second, and one-to-three-digit fraction rules. The `month`/`week` controls are raw text in this profile, including invalid week strings.
- HTML 5.1 `month`, `week`, and `datetime-local` controls use the HTML 5.0 unknown-type text fallback: their source spelling, spaces, zero seconds, and invalid dates are preserved. Valid `time` input preserves its original fraction spelling. The actual HTML 5.1 implementation is covered separately by `001181_html51_temporal`.
- Number accepts the W3C floating grammar, including `.5` and `-0.25e+2`; `nan`, `1e`, and a leading-space value become empty.
- Range produces default `50`, clamp `0`/`100`, midpoint `15`, reversed-range minimum `20`, exact `0.3` for `0.26` with step `0.1`, and preserves `0.26` with `step=any`. With `step=20`, `value=50` is exactly halfway and rounds to **60 toward positive infinity**.
- Color lowercases valid `#RRGGBB`; missing or invalid values use `#000000`. Under the pinned W3C simple-color grammar, `red` is invalid and becomes `#000000`.
- The POST target is `values`; the exact 41-field body is in `values-v1.json`. Runtime feature disabling returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

There are **33 exact Chromium matches and eight documented version deltas**:

1. Chromium retains `range_step=50`, while the W3C tie rule selects `60`.
2. Chromium converts named `red` to `#ff0000`, while the W3C simple-color sanitizer produces `#000000`.
3. Chromium canonicalizes the valid zero exponent to `0`; the W3C path preserves the valid `0e999` source representation without applying the intermediate exponent limit to zero.
4. HTML 5.1 month sanitization removes `2026-13`; the HTML 5.0 text fallback preserves it.
5. HTML 5.1 week validation removes `2021-W53`; the HTML 5.0 text fallback preserves it.
6. HTML 5.1 week validation removes `2020-W00`; the HTML 5.0 text fallback preserves it.
7. HTML 5.1 normalizes local date/time to `T` and a shorter fraction; the HTML 5.0 text fallback preserves the space and `.500`.
8. HTML 5.1 omits zero seconds/fraction; the HTML 5.0 text fallback preserves `:00.000`.

Any ninth difference fails evidence generation. These deltas do not change the pinned W3C profile behavior and are not presented as browser pixel parity.

### Bounded arithmetic

Normalization uses a 64-byte stack buffer per value. Range uses exact scaled decimal arithmetic with at most nine fractional digits and coefficient magnitude `2,147,483,647`; midpoint may use one additional decimal digit. Excessive intermediate values return `ATHENA_STATUS_UNSUPPORTED_FEATURE` rather than producing an incorrect value. Unbounded decimal arithmetic and constraint validation remain separate work.

## Pass criteria

- C99, C++11, and C++20 consumers produce the exact target/body/content type and **41 fields**. The previous `001170_html50_forms` regression also emits its nine valid advanced fields successfully.
- Repeated, reversed-manifest, and CRLF builds match `values-v1.athb` byte for byte. Package loading uses two reads and no runtime HTML parsing or DOM construction.
- `tools/html50_dom.py` reports one document with zero differences.
- `tools/html50_values_evidence.py --check` reproduces `values-v1.json` and `values-manifest.txt` with zero changed files, exactly 33 matches and eight documented deltas.
- `tools/html50_forms_evidence.py --check`, `tools/generate_feature_registry.py --check`, and `tools/check_manifests.py` pass. The general `form-validation` registry remains `IMPLEMENTING`.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html50_values_smoke athena_html50_values_cpp11_smoke \
  athena_html50_values_cpp20_smoke athena_html50_values_bake_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001171_html50_input_values/input/values.athbake \
  --output build/html50-input-values-work/values.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html50_values_smoke.exe \
  build/html50-input-values-work/values.athb

build/dev-zoom/Debug/athena_html50_values_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001171_html50_input_values/input \
  tests/cases/001171_html50_input_values/golden/values-v1.athb \
  build/html50-values-bake-work

py -3 tools/html50_dom.py \
  --pair tests/cases/001171_html50_input_values/golden/browser-values.json:tests/cases/001171_html50_input_values/golden/values-v1.athb
py -3 tools/html50_values_evidence.py --check
py -3 tools/html50_forms_evidence.py --check
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. Refresh browser metadata with `tools/capture_brave.py --dom --forms --forms-submit` using an isolated profile, then compare the DOM and regenerate evidence.
