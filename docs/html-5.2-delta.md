# HTML 5.2 dialog and removed keygen

## Scope and evidence

Stage 4.8 implements an HTML 5.2 delta slice from [W3C HTML 5.2, 14 December 2017](https://www.w3.org/TR/2017/REC-html52-20171214/). Its change inventory adds `dialog` and removes `keygen`, `menu`, and `menuitem`. Case `001182_html52_delta` compares actual Athena behavior with **Brave Browser 159.1.101.68 / Chromium 159** at 640×480, DPR 1.

The evidence covers:

- an `open` dialog with a nonzero browser rectangle and visible Athena text;
- a closed dialog with `display: none`, a zero browser rectangle, and no Athena layout text;
- `keygen` with no form owner and no field in either browser or Athena GET encoding;
- canonical DOM with zero differences and one exact `visible=present` GET field;
- preserved nonce/`allowpaymentrequest`/module metadata without claiming script execution, CSP enforcement, or Payment Request behavior.

This is a focused delta slice. `show()`, `showModal()`, `close()`, modal top-layer alignment, JavaScript modules, and full HTML 5.2 are outside the supported scope. Browser pixel parity is not claimed.

## Feature and rendering behavior

`ATHENA_HTML52_ENABLED` defaults to **1** and registers optional feature **46** in profile 9 packages. Features 42 and 45 remain required. `ATHENA_HTML52_ENABLED=0` returns `NOT_COMPILED`; disabling feature 46 at runtime returns `UNSUPPORTED_FEATURE`.

The baker maps a dialog without `open` to display none and an open dialog to a block box. This follows the specification's `dialog:not([open]) { display: none; }` rule while retaining the basic layout model. Layout visibility is checked through actual text runs, not by searching semantic string storage.

`keygen` is excluded from associated-control iteration and form encoding in HTML 5.2. It no longer triggers `UNSUPPORTED_FEATURE`; its named value is omitted exactly as in Chromium. The C99 ABI, binary header, and existing HTML5.0/5.1 behavior are unchanged.

The fixture also guards unitless CSS zero (`margin: 0`), which is valid CSS and is accepted by the dimension parser.

## Reproduction

```sh
py -3 tools/html52_delta_evidence.py --check
build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001182_html52_delta/input/delta.athbake \
  --output tests/cases/001182_html52_delta/golden/delta-v1.athb \
  --paint --viewport 640x480 --font-size 16
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html52_delta_"
```

`browser-delta.json` is captured through `tools/capture_brave.py --dom --forms --forms-submit --dialogs`. The dialog capture records `open`, computed display, and `getBoundingClientRect`. `dom-summary.json` comes from `tools/html50_dom.py`. Hosted tests use the committed capture and require no browser installation.
