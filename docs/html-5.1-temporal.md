# HTML 5.1 temporal input states

## Scope and evidence

Stage 4.7 implements the HTML 5.1 `month`, `week`, and `datetime-local` value/constraint delta through the existing C99 form APIs. The reference is [W3C HTML 5.1, 1 November 2016](https://www.w3.org/TR/2016/REC-html51-20161101/). Case `001181_html51_temporal` compares **38 values and 38 validity records with zero unexpected differences** against **Brave Browser 159.1.101.68 / Chromium 159** at 640×480, DPR 1.

The browser evidence includes canonical DOM, initial values/types, all standard validity flags, and one real loopback GET submission. Twelve controls are invalid: range underflow/overflow, step mismatch, and required value missing. The legacy `datetime` attribute remains a text fallback. This is a temporal-input slice, not a complete HTML 5.1 conformance claim.

## Sanitization and scalar constraints

- Month values require a nonzero year of at least four digits and `01..12`; invalid input becomes empty. Scalar values are `year * 12 + month - 1`, with a default step of one month.
- Week values use `YYYY-Www`, including correct 52/53-week years and rejection of week zero. Scalar values are `year * 52 + week - 1`, with a default step of one week.
- Local date/time accepts `T` or space separation, validates date/time grammar, normalizes to `T`, removes zero seconds/fractions, and trims fractional trailing zeros. Scalar values are date milliseconds plus time milliseconds, with a default step of 60 seconds.
- Valid `min`/`max` values produce range underflow/overflow. Step uses the valid minimum as its base or the current value otherwise. Positive and fractional steps use exact scaled integers; `step=any` bypasses mismatch. Invalid boundaries and invalid step values follow their fallback behavior.

Normalization uses 64-byte stack storage. Years wider than nine digits and unbounded decimal arithmetic return `UNSUPPORTED_FEATURE`; local fractions support at most three digits. No heap allocation, mutable global state, event dispatch, or DOM mutation is added.

## Compile and runtime switches

`ATHENA_HTML51_ENABLED` defaults to **1**. It requires the HTML5.0 base and registers optional feature **45** in HTML5.1 packages. `ATHENA_HTML51_ENABLED=0` physically removes the delta scalar implementation and returns `ATHENA_STATUS_NOT_COMPILED` for the HTML5.1 profile.

`athena_config_set_feature(&config, ATHENA_FEATURE_HTML_5_1, 0)` independently disables the runtime delta and returns `ATHENA_STATUS_UNSUPPORTED_FEATURE` for temporal form operations. A dedicated library/consumer pair verifies the compile-disabled path; the main C99 test verifies the runtime path.

The binary header, section layouts, C99 structs, and HTML5.0 behavior are unchanged. Existing HTML5.0 packages and goldens remain regression guards.

## Reproduction

Generate the checked input/evidence files, bake, and run the tests:

```sh
py -3 tools/html51_temporal_evidence.py --check
build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001181_html51_temporal/input/temporal.athbake \
  --output tests/cases/001181_html51_temporal/golden/temporal-v1.athb \
  --paint --viewport 640x480 --font-size 16
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html51_temporal_"
```

The committed `browser-temporal.json` is captured through `tools/capture_brave.py --dom --forms --forms-submit`; `dom-summary.json` is produced by `tools/html50_dom.py`. Hosted validation uses the committed capture and does not require a browser installation.
