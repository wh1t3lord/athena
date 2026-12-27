# 001183 — HTML 5.3 delta behavior

## What is tested

This case checks HTML 5.3 form and international-email deltas through **11 controls** and **9 invalid states**:

- `object` and `applet` produce no form submission fields;
- non-ASCII local parts produce `typeMismatch`;
- valid Unicode domains are accepted and converted to IDNA/punycode;
- multiple-email tokens, invalid spaces, repeated `@`/dots, brackets, and Unicode whitespace/control are rejected appropriately.

The real **Brave Browser 159.1.101.68** capture has canonical DOM with zero differences and exact UTF-8 GET encoding. In particular, `User@пример.рф` becomes `User@xn--e1afmkfd.xn--p1ai`. The object retains `object.form`, while `FormData` excludes it.

## Inputs

- [`delta.html`](input/delta.html) — 11 email controls, `object`, and `applet`.
- [`delta.athbake`](input/delta.athbake) — HTML5.3/CSS3 recipe with the opt-in `html53-delta` feature directive.
- [`site.css`](input/site.css) — deterministic fixture styling.
- [`browser-delta.json`](golden/browser-delta.json) — actual DOM, form state, validity, and GET capture.
- [`delta-v1.json`](golden/delta-v1.json) — package, behavior, browser, and scope evidence.

`tools/html53_delta_evidence.py` generates the fixture, expected C tables, request body, and reproducible JSON/manifest. The reference is the pinned [W3C HTML 5.3 Working Draft, 4 October 2018](https://www.w3.org/TR/2018/WD-html53-20181004/).

## Expected behavior

Optional feature **47** identifies HTML5.3; features 42, 45, and 46 are required. `ATHENA_HTML53_ENABLED=0` returns `NOT_COMPILED`, and runtime disable returns `UNSUPPORTED_FEATURE`.

`athena_html50_form_encode` omits object/applet and emits 11 exact fields. `athena_html50_form_control_state` matches all email validity records, and `athena_html50_form_validate` finds nine invalid candidates. Unicode domain conversion uses bounded stack punycode without allocation or an IDNA dependency.

No plugin execution, full HTML 5.3, JavaScript modules, CSP behavior, or browser pixel parity is claimed.

## Pass criteria

- All 11 values and validity records match Brave; nine controls are invalid.
- GET has exact UTF-8 encoding and no object/applet fields.
- Canonical DOM has zero differences.
- Main C99, compile-disabled, deterministic/reordered/CRLF bake, and Python evidence tests pass.
- Repeated evidence generation returns **0 changed files**.
- Existing HTML5.0/5.1/5.2 goldens remain byte-identical.

## Run

```sh
py -3 tools/html53_delta_evidence.py --check

cmake --build build/dev-zoom --config Debug \
  --target athena_html53_delta_smoke athena_html53_delta_disabled_smoke \
  athena_html53_delta_bake_smoke --parallel 2

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html53_delta_"

py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. `docs/html-5.3-delta.md` records the precise supported scope.
