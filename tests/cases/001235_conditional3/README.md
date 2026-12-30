# 001235 — CSS Conditional Rules Level 3

## What is tested

This case covers nested `@media` and `@supports`, postfix `not`/`and`/`or` evaluation with parentheses and precedence, declaration-support lookup, and deterministic condition/rule re-evaluation for another media type. It also checks rejected malformed conditions and malformed binary records.

Feature 91 adds 18-byte records in section 86. A group stores its source, parent, contiguous postfix range, contiguous rule range, and local/effective match bits. Declaration and media-type leaves share the same linear records with the boolean operators. Evaluation uses bounded stack storage and no recursion.

## Inputs

- [`conditional.html`](input/conditional.html) and [`conditional.css`](input/conditional.css) — eleven color targets, thirteen condition groups, and all seven record kinds.
- [`conditional.athbake`](input/conditional.athbake) and [`invalid.athbake`](input/invalid.athbake) — valid and invalid manifests.
- [`invalid-condition.css`](input/invalid-condition.css) and [`invalid-condition.athbake`](input/invalid-condition.athbake) — an incomplete `and` condition that must be rejected without output.
- [`wpt/`](input/wpt/) — three byte-exact upstream fixtures at WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 530 `css/css-conditional/` blobs with explicit supported/pending/excluded status and Git identities.
- [`conditional-v1.athb`](golden/conditional-v1.athb) — 6,528-byte, 25-section package with FNV-1a `0xE09D783F`.
- [`conditional-v1.rgba`](golden/conditional-v1.rgba) — reference RGBA with FNV-1a `0xDD15C3FD`.
- [`browser-conditional.json`](golden/browser-conditional.json) and [`browser-conditional.png`](golden/browser-conditional.png) — real Brave capture at 640×480 and DPR 1.
- [`conditional-v1.json`](golden/conditional-v1.json) and [`conditional-manifest.txt`](golden/conditional-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The package contains 44 DOM nodes, 13 CSS rules, 18 declarations, 36 condition records, 14 boxes, eleven text runs, and eleven glyphs. Thirteen groups contain 23 postfix operations: five media groups and eight supports groups. The nested chain `@media screen → @supports → @media all` has depth three.

Active conditions produce the expected seven distinct colors. Print-only rules, the false `and` precedence case, and the unsupported declaration remain `#111111`. The unconditional rule remains independent of all groups. `not ((display: bogus))` checks nested parentheses, while `or ((display: block) and (display: bogus))` checks grouped precedence.

The three upstream inputs produce green backgrounds: a simple `(margin: 0)` declaration, `@supports` inside `@media all`, and `@media all` inside `@supports`.

## C99 support and invalidation API

`athena_css3_supports` checks declarations against the bounded support table for `background-color`, `color`, `display`, `height`, `margin`, `position`, and `width`. Values are checked by property class; unknown properties and invalid values return false without allocation or exceptions.

`athena_css3_condition_at` returns a validated record. `athena_css3_condition_evaluate` recomputes a group and its ancestors for a supplied media type. `athena_css3_condition_rule_active` selects the innermost group owning a rule, recomputes it, and returns true for unconditional rules. These queries do not mutate the precomputed layout or claim dynamic relayout.

## Environment and references

The normative source is [CSS Conditional Rules Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-conditional-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-conditional`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-conditional), tree `a0ee8310b225c171baa0c795c10128784c2bafdf`. Three inputs execute; 134 remain pending and 393 container-query, selector/font-condition, reference, support, and metadata files are excluded with reasons.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All eleven computed text colors match. The full-raster difference is 2,146 channel bytes, so browser-identical pixels are not claimed.

## Pass criteria

- All 36 records validate with seven kinds, thirteen groups, 23 operations, correct parent links, rule ranges, and baked match bits.
- Eleven text colors, eleven commands, one batch, and one draw call are reproduced by the C99 smoke.
- Screen/print re-evaluation changes conditional rule activity while leaving unconditional rules active.
- Three WPT inputs execute with exact green backgrounds and 2/4/4 condition records.
- Repeated bakes are byte-identical; both invalid manifests fail without output; physical preorder is valid.
- Two sequential C99 reads open the package. Runtime-off returns `UNSUPPORTED_FEATURE`; compile-off returns `NOT_COMPILED`.
- `py -3 tools/conditional3_evidence.py --bake <athena_bake> --smoke <athena_conditional3_smoke> --check` reports zero changed files.

This case does not claim complete Conditional Rules Level 3, dynamic relayout, full WPT execution, or browser-identical rendering.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_conditional3_smoke athena_conditional3_disabled_smoke --parallel 8
py -3 tools/conditional3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_conditional3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_conditional3_(smoke|disabled_smoke|corpus)$" --output-on-failure
```
