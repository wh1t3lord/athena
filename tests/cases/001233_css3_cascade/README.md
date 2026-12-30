# 001233 — CSS Cascading Level 3

## What is tested

This case covers CSS3 origin/importance ordering, selector specificity, order of appearance, inline style rules, the `all` shorthand, and `initial`/`inherit`/`unset` defaulting. It also checks `direction` and `unicode-bidi` exclusions and preservation of custom-property declarations.

Feature 89 adds 24-byte winner records in section 84. Records contain rule/declaration/property IDs, ID/class/tag specificity, origin, appearance order, inline/all/CSS-wide flags, and compact direction/bidi state. Exact-node inline rules use existing declarations and layout code; no second property pipeline or runtime DOM reconstruction is introduced.

## Inputs

- [`cascade.html`](input/cascade.html) and [`cascade.css`](input/cascade.css) — twelve targets covering specificity, order, inline/important, all three `all` keywords, and virtual origin winners.
- [`user.css`](input/user.css), [`ua.css`](input/ua.css), [`animation.css`](input/animation.css), and [`transition.css`](input/transition.css) — manifest-selected virtual origins used for spec-golden priority tests, not an animation engine.
- [`cascade.athbake`](input/cascade.athbake) and [`invalid.athbake`](input/invalid.athbake) — valid and invalid manifests.
- [`wpt/`](input/wpt/) — three byte-exact upstream XHTML fixtures at WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 162 `css/CSS2/cascade/` blobs with explicit supported/pending/excluded status and Git identities.
- [`cascade-v1.athb`](golden/cascade-v1.athb) — 8,256-byte, 26-section package with FNV-1a `0x5F5812FC`.
- [`cascade-v1.rgba`](golden/cascade-v1.rgba) — reference RGBA with FNV-1a `0x07B1ED15`.
- [`browser-cascade.json`](golden/browser-cascade.json) and [`browser-cascade.png`](golden/browser-cascade.png) — real Brave capture at 640×480 and DPR 1.
- [`cascade-v1.json`](golden/cascade-v1.json) and [`cascade-manifest.txt`](golden/cascade-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The twelve layout text colors must match the expected cascade winners. Inline style outranks selector specificity, inline `!important` outranks ordinary selector `!important`, and later declarations win at equal priority. Animation, transition, user-important, and UA-important origins use CSS3 ranks 5, 8, 6, and 7 respectively.

`all: initial` resets supported properties and leaves `direction: rtl` and `unicode-bidi: override` intact. `all: inherit` inherits color, background, display, and margins. `all: unset` inherits color while resetting non-inherited properties. The custom `--keep` declaration remains present with its custom flag.

The three upstream cases produce green text: inline style wins, ID specificity wins over `:first-child`, and `color: inherit` inherits green.

## Environment and references

The normative source is [CSS Cascading Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-cascade-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/CSS2/cascade`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/CSS2/cascade), tree `b390983ed6d7a6cf9064feee4116670169961f77`. Three inputs execute; 98 remain pending and 61 reference/support/metadata files are excluded with reasons.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. Eight author/inline/`all` colors match exactly. Four virtual origins intentionally differ from ordinary author CSS and are compared with spec-golden ranks instead. Brave also resets `unicode-bidi` to `normal` after `all: initial`; Athena retains the specified `override`, which is recorded as one Chromium delta. The full-raster difference is 28,985 channel bytes, so browser-identical pixels are not claimed.

## Pass criteria

- Sixteen valid section 84 records preserve exact winners, flags, origin ranks, and direction/bidi state.
- Twelve text runs and thirteen glyphs match the expected colors and counts; the RTL glyphs are `f,e` in that order.
- `all:inherit` carries `0x333435FF` background and 7px margins; initial/unset variants clear them.
- Three WPT inputs execute with exact color, origin, inline flag, specificity, and declaration results.
- Repeated bakes are byte-identical; invalid input fails without output; physical preorder is valid.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/css3_cascade_evidence.py --bake <athena_bake> --smoke <athena_css3_cascade_smoke> --check` reports zero changed files.

This case does not claim complete CSS Cascading Level 3, an animation engine, complete selector support, full WPT execution, or browser-identical rendering.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_cascade_smoke athena_css3_cascade_disabled_smoke --parallel 8
py -3 tools/css3_cascade_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_cascade_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_cascade_(smoke|disabled_smoke|corpus)$" --output-on-failure
```
