# CSS Values and Units Level 3

## Canonical unit lookup

Feature 86 and `ATHENA_CSS_VALUES3_ENABLED` default to enabled. `athena_feature_extension_t` controls the feature independently at runtime. The CSS Syntax cursor is shared, so disabling feature 85 also prevents source parsing while feature 86 remains compiled.

The unit lookup covers `cm`, `mm`, `q`, `in`, `pt`, `pc`, `px`, `em`, `ex`, `ch`, `rem`, `vw`, `vh`, `vmin`, `vmax`, `deg`, `grad`, `rad`, `turn`, `s`, `ms`, `hz`, `khz`, `dpi`, `dpcm`, and `dppx`.

Canonical units are px, deg, ms, Hz, and dpi. `athena_css_value_context_create()` supplies default 16px fonts, 8px `ex`/`ch`, and a 640×480 viewport. Callers can replace these values before evaluation.

## Linear calc RPN

`athena_css_value_parse` converts a typed value or `calc()` into caller-owned reverse Polish records. `athena_css_value_evaluate` uses a bounded stack. Addition requires matching kinds, multiplication requires one plain number, and division requires a nonzero plain number on the right. Percentages remain distinct from numbers.

Unary signs and nested parentheses are supported. Invalid units, incompatible addition, malformed expressions, and division by zero return `ATHENA_STATUS_INVALID_ARGUMENT`; bounded storage exhaustion returns `ATHENA_STATUS_OUT_OF_MEMORY`.

Section 80 stores 12-byte records with a float value, declaration owner, next RPN index, kind, unit, and flags. Multi-value declarations and unknown units do not produce value records. Binary lookup validates owners, links, reserved bytes, and record ranges.

## Verified inventory

Case `001230_css_values3` contains **58 records across 38 owners** and a 3,904-byte, 25-section package with FNV-1a `0x7C36CF4E`.

- All 26 units convert to their expected canonical values.
- `initial`, `inherit`, and `unset` preserve keyword kinds.
- Nine calc expressions cover length, angle, time, frequency, resolution, percentage, precedence, nested parentheses, and unary signs.
- C99 standalone checks and declaration-owner binary checks independently reproduce every result.

The normative source is CSS Values and Units Level 3 revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`. Full CSS Values grammar, additional math functions, and browser rendering conformance are outside this scope.

## Validation

```sh
py -3 tools/css_values3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css_values3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css_values3_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence generator validates deterministic repeated baking, invalid manifests, physical preorder, all 38 owners, package identity, and every canonical result. Compile-disabled and runtime-disabled behavior is tested separately.
