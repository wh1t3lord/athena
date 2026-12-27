# 001181 — HTML 5.1 temporal inputs

## What is tested

This case checks HTML 5.1 `month`, `week`, and `datetime-local` input states and the legacy `datetime` text fallback. It contains **38 fields with exact Brave value and validity comparisons**, including:

- month/week grammar, invalid values, 52/53-week years, and zero years;
- local date/time normalization, space-to-`T` conversion, zero seconds, and fractional trimming;
- scalar min/max underflow and overflow;
- default, positive, fractional, invalid, and `any` steps;
- required value missing and independent compile/runtime feature switches.

The real GET submission contains all 38 fields in document order. Twelve controls are invalid. Every control's type, sanitized value, and standard validity flags match **Brave Browser 159.1.101.68** at 640×480, DPR 1. Canonical DOM has zero differences.

## Inputs

- [`temporal.html`](input/temporal.html) — 38 input controls generated from one behavior table.
- [`temporal.athbake`](input/temporal.athbake) — HTML5.1/CSS3 package recipe.
- [`site.css`](input/site.css) — deterministic basic fixture styling.
- [`browser-temporal.json`](golden/browser-temporal.json) — actual Brave DOM, control states, validity, and GET capture.
- [`temporal-v1.json`](golden/temporal-v1.json) — package, behavior, browser, and scope evidence.

`tools/html51_temporal_evidence.py` is the single source for HTML, expected C tables, request body, and JSON/manifest. The reference is [W3C HTML 5.1, 1 November 2016](https://www.w3.org/TR/2016/REC-html51-20161101/).

## Expected behavior

`athena_html50_form_encode` produces the exact URL-encoded body. `athena_html50_form_control_state` matches every browser validity record, and `athena_html50_form_validate` finds 12 invalid candidates. Month/week/local constraints use bounded signed scalar arithmetic without heap allocations.

Optional feature **45** identifies the HTML5.1 delta; base feature 42 remains required. `ATHENA_HTML51_ENABLED=0` produces `NOT_COMPILED`, while runtime feature disable produces `UNSUPPORTED_FEATURE`. The C99 ABI and binary layouts are unchanged.

## Pass criteria

- **38/38 values, validity records, and GET fields match Brave** with zero unexpected differences.
- DOM comparison reports one document and zero differences.
- Main C99, compile-disabled, deterministic/reordered/CRLF bake, and Python evidence tests pass.
- Repeated evidence generation returns **0 changed files**.
- Existing HTML5.0 package and RGBA goldens remain byte-identical.

## Run

```sh
py -3 tools/html51_temporal_evidence.py --check

cmake --build build/dev-zoom --config Debug \
  --target athena_html51_temporal_smoke athena_html51_temporal_disabled_smoke \
  athena_html51_temporal_bake_smoke --parallel 2

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html51_temporal_"

py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. Full HTML 5.1 and browser pixel parity are outside this case; `docs/html-5.1-temporal.md` records the exact supported scope.
