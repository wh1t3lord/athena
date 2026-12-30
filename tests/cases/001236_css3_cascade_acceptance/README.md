# 001236 — CSS3 Cascade/Selectors/Conditional Acceptance

## What is tested

This case links features 89, 90, and 91 in one compiled document. It checks conditional selector specificity, negation arguments, substring attributes, `all` defaulting inside a condition group, dynamic condition/rule queries, and independent compile-time and runtime switches for all three profiles.

The package contains versioned sections 84, 85, and 86 simultaneously. No new feature ID or parallel behavior is introduced: acceptance exercises the existing C99 records and matching pipelines together.

## Inputs

- [`acceptance.html`](input/acceptance.html) and [`acceptance.css`](input/acceptance.css) — five color targets with nested screen/supports and print/supports groups.
- [`acceptance.athbake`](input/acceptance.athbake) and [`invalid.athbake`](input/invalid.athbake) — valid and invalid manifests selecting all three profiles.
- [`wpt/`](input/wpt/) — three byte-exact upstream inputs covering cascade specificity, attribute matching, and nested conditional rules at WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — links to the complete cascade, selectors, and conditional inventories, with their paths, counts, and FNV-1a identities.
- [`acceptance-v1.athb`](golden/acceptance-v1.athb) — 4,608-byte, 28-section package with FNV-1a `0x8C7BE281`.
- [`acceptance-v1.rgba`](golden/acceptance-v1.rgba) — reference RGBA with FNV-1a `0x0B827F85`.
- [`browser-acceptance.json`](golden/browser-acceptance.json) and [`browser-acceptance.png`](golden/browser-acceptance.png) — real Brave capture at 640×480 and DPR 1.
- [`acceptance-v1.json`](golden/acceptance-v1.json) and [`acceptance-manifest.txt`](golden/acceptance-manifest.txt) — reproducible evidence and validation contract.

## Expected behavior

The package contains 26 DOM nodes, eight rules, 14 declarations, nine cascade records, five selector records, and nine condition records. Five text runs and glyphs produce five commands in one batch and one draw call.

`section:not(#gamma)[data-value^="prefix"]` wins over the later `#alpha` declaration because its negated ID argument contributes ID specificity, and its attribute and type components add class/tag specificity. The resulting `(ids=1, classes=1, tags=1)` winner is checked in section 84. `.beta:not(.gamma)` contributes two class components. `#gamma` performs `all: initial` followed by its explicit color.

The screen group owns four rules. The print group suppresses `#delta` in the baked screen layout, but `athena_css3_condition_rule_active` reports it active for print. The unconditional rule remains active for both media values.

The three upstream inputs execute with all three directives enabled:

- `cascade/specificity-003.xht` — green target, ID specificity, no inline winner, and zero condition records.
- `selectors/attribute-value-selector-001.xht` — green `div2`, black `div1`, exact attribute kind 26, and zero condition records.
- `conditional/at-supports-002.html` — one green background and four condition records.

## Linked inventories

The linked file preserves the full classifications instead of duplicating them:

- Cascade: **162 files = 3 supported / 98 pending / 61 excluded**, FNV-1a `0x6D7CE7B3`.
- Selectors: **987 files = 3 supported / 553 pending / 431 excluded**, FNV-1a `0xBE2A1434`.
- Conditional: **530 files = 3 supported / 134 pending / 393 excluded**, FNV-1a `0x7898CBC4`.

The evidence generator reads every linked inventory and verifies its byte identity and counts. Unexecuted inputs remain pending; no full-suite claim is made.

## Environment and references

The normative references are CSS Cascading Level 3, Selectors Level 3, and CSS Conditional Rules Level 3 at revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

Brave is **Brave Browser 159.1.101.68**, captured through `Page.captureScreenshot(fromSurface=true)` at 640×480 and DPR 1. All five computed text colors match. The full-raster difference is 1,049 channel bytes, so browser-identical pixels are not claimed.

## Pass criteria

- All three sections validate together with exact records, groups, parent links, rule ranges, and specificity winners.
- Three upstream inputs pass in the combined profile.
- Existing compile-disabled Cascade3, Selectors3, and Conditional3 loaders each reject the package.
- Each runtime feature switch disables only its own API while the other two remain usable.
- Repeated bakes are byte-identical; invalid input fails without output; physical preorder is valid.
- Two sequential C99 reads open the package and reproduce five commands in one draw call.
- `py -3 tools/css3_acceptance_evidence.py --bake <athena_bake> --smoke <athena_css3_acceptance_smoke> --check` reports zero changed files when the three disabled executables are supplied.

Complete CSS3, dynamic relayout, full WPT execution, and browser-identical rendering are not claimed.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_acceptance_smoke athena_css3_cascade_disabled_smoke athena_selectors3_disabled_smoke athena_conditional3_disabled_smoke --parallel 8
py -3 tools/css3_acceptance_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_acceptance_smoke.exe --cascade-disabled build/vs26/Debug/athena_css3_cascade_disabled_smoke.exe --selectors-disabled build/vs26/Debug/athena_selectors3_disabled_smoke.exe --conditional-disabled build/vs26/Debug/athena_conditional3_disabled_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_acceptance_(smoke|corpus)$" --output-on-failure
```
