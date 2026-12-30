# 001230 — CSS Values and Units Level 3

## What is tested

This case covers all **26 CSS Values Level 3 units**, `initial`, `inherit`, `unset`, and `calc()` evaluation. Canonical result units are px for lengths, deg for angles, ms for time, Hz for frequency, and dpi for resolution.

Feature 86 and section 80 add declaration-owned 12-byte value records. `calc()` is converted to linear reverse Polish notation and evaluated with a bounded stack; no recursion or allocation is used.

## Inputs

- [`values.html`](input/values.html) — one normal document block.
- [`values.css`](input/values.css) — 26 unit declarations, three keywords, and nine calc expressions. `1foo` and a multi-value declaration are deliberately excluded from value records.
- [`values.athbake`](input/values.athbake) — CSS3 profile with `css-values3`.
- [`invalid.athbake`](input/invalid.athbake) — rejected directive arguments.
- [`values-v1.athb`](golden/values-v1.athb) — 3,904-byte, 25-section package with FNV-1a `0x7C36CF4E`.
- [`values-v1.json`](golden/values-v1.json) and [`values-manifest.txt`](golden/values-manifest.txt) — independent canonical results and validation contract.

The normative source is [CSS Values and Units Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-values-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Expected behavior

Absolute, font-relative, and viewport lengths use the defined physical factors and caller context. Angles, time, frequency, and resolution convert to their canonical units. Percentages remain a distinct kind and cannot be added to plain numbers.

Calc supports `+`, `-`, `*`, `/`, unary signs, and nested parentheses with normal precedence. Addition requires matching kinds, multiplication requires a plain number on one side, and division requires a nonzero plain number on the right. Invalid types and division by zero are rejected.

The package contains **58 records across 38 owners**. Every owner is found by property name and independently evaluated against its expected canonical result.

## Pass criteria

- All 26 units, three keywords, and nine calc expressions pass standalone and binary evaluation.
- Repeated bakes are byte-identical; the invalid manifest fails without output; physical preorder is valid.
- Two sequential C99 reads open the package. Runtime-off parsing/lookups return `UNSUPPORTED_FEATURE`; compile-off APIs return `NOT_COMPILED`.
- `tools/css_values3_evidence.py --bake <athena_bake> --smoke <athena_css_values3_smoke> --check` reports **0 changed files**.

The case does not claim complete CSS Values grammar, `min()`, `max()`, `clamp()`, `round()`, `mod()`, or complete CSS3 conformance.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css_values3_smoke athena_css_values3_disabled_smoke -j 4
py -3 tools/css_values3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css_values3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css_values3_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
