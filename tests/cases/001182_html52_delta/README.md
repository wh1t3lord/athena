# 001182 — HTML 5.2 delta behavior

## What is tested

This case checks an HTML 5.2 profile and two independent behavior deltas:

- `dialog`: an open element is rendered, while a closed element has `display: none` and produces no Athena layout text;
- `keygen`: the removed control has no form owner and contributes no submission field.

The fixture also contains `menu`/`menuitem`, nonce-bearing style/module elements, `inputmode`, and `allowpaymentrequest` metadata. These attributes are preserved in DOM without claiming script, CSP, or Payment Request execution.

The real **Brave Browser 159.1.101.68** capture confirms canonical DOM with zero differences, an open dialog with a nonzero rectangle, a closed dialog with zero rectangle, no keygen form owner, and one exact `visible=present` GET field. Athena layout contains `Open dialog` and `After dialog`, but never `Hidden dialog`.

## Inputs

- [`delta.html`](input/delta.html) — open/closed dialogs, form/keygen, removed menu elements, and metadata.
- [`delta.athbake`](input/delta.athbake) — HTML5.2/CSS3 recipe.
- [`site.css`](input/site.css) — basic fixture CSS, including valid unitless zero.
- [`browser-delta.json`](golden/browser-delta.json) — actual DOM, forms, dialog display/rectangles, and GET capture.
- [`delta-v1.json`](golden/delta-v1.json) — package, behavior, browser, and scope evidence.

The reference is [W3C HTML 5.2, 14 December 2017](https://www.w3.org/TR/2017/REC-html52-20171214/). `tools/html52_delta_evidence.py` generates the fixture, C expected body, and reproducible JSON/manifest.

## Expected behavior

Optional feature **46** identifies HTML5.2; features 42 and 45 are required. `ATHENA_HTML52_ENABLED=0` returns `NOT_COMPILED`, and runtime disable returns `UNSUPPORTED_FEATURE`.

`athena_html50_form_encode` omits keygen and returns one field. `athena_html50_form_validate` succeeds with zero invalid candidates. An open dialog is a block box; a closed dialog produces no layout text. `margin: 0` is accepted as unitless CSS zero.

No modal/top-layer API, scripting, CSP enforcement, Payment Request API, full HTML 5.2, or browser pixel parity is claimed.

## Pass criteria

- Canonical DOM has zero differences and GET contains exactly `visible=present`.
- Brave open/closed display and rectangles match the expected visibility.
- Athena layout contains open/following text and no closed-dialog text.
- Main C99, compile-disabled, deterministic/reordered/CRLF bake, and Python evidence tests pass.
- Repeated evidence generation returns **0 changed files**.
- Existing HTML5.0/5.1 goldens remain byte-identical.

## Run

```sh
py -3 tools/html52_delta_evidence.py --check

cmake --build build/dev-zoom --config Debug \
  --target athena_html52_delta_smoke athena_html52_delta_disabled_smoke \
  athena_html52_delta_bake_smoke --parallel 2

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html52_delta_"

py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. `docs/html-5.2-delta.md` records the precise supported scope.
