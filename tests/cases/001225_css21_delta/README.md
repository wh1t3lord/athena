# 001225 — CSS2.1 revision delta

## What is tested

This case validates CSS2.1 changes against the same input compiled as CSS2.0: `inline-block`, `pre-wrap` and `pre-line`, six additional list-style types, six system-font shorthand keywords, two azimuth and five volume keywords, removed `speak` values, removed declarations, and percentage page margins. It also checks compact binary records, deterministic packages, two sequential reads, malformed records, and independent compile/runtime switches.

Stable feature 84, `ATHENA_FEATURE_CSS_2_1`, has a default-on compile macro and an independent extended runtime switch. Optional section 78 stores 46 12-byte delta records. The CSS2.1 manifest enables the shared CSS2 modules it revises; CSS2.0 packages retain their previous behavior and do not contain section 78.

## Inputs

- [`delta.html`](input/delta.html) and [`delta.css`](input/delta.css) — inline, white-space, list, font, aural, removal, and page fixtures.
- [`delta.athbake`](input/delta.athbake) — CSS2.1 profile and shared CSS2 module opt-ins.
- [`invalid.athbake`](input/invalid.athbake), [`duplicate.athbake`](input/duplicate.athbake), and [`wrong-profile.athbake`](input/wrong-profile.athbake) — three rejected manifests.
- [`delta-v1.athb`](golden/delta-v1.athb) — 20,160-byte, 30-section package with FNV-1a `0x3271D142`.
- [`browser-delta.json`](golden/browser-delta.json) and [`browser-delta.png`](golden/browser-delta.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`.
- [`delta-v1.rgba`](golden/delta-v1.rgba), [`delta-v1.json`](golden/delta-v1.json), and [`delta-manifest.txt`](golden/delta-manifest.txt) — independent RGBA, aggregate evidence, and content identities.

Normative references are the CSS2.1 [`property index`](https://www.w3.org/TR/2011/REC-CSS2-20110607/propidx.html), [`visual formatting model`](https://www.w3.org/TR/2011/REC-CSS2-20110607/visuren.html), [`list styles`](https://www.w3.org/TR/2011/REC-CSS2-20110607/generate.html#lists), [`fonts`](https://www.w3.org/TR/2011/REC-CSS2-20110607/fonts.html), [`paged media`](https://www.w3.org/TR/2011/REC-CSS2-20110607/page.html), and [`aural style sheets`](https://www.w3.org/TR/2011/REC-CSS2-20110607/aural.html).

## Expected behavior

The two inline blocks are 40×24 at `(64,112)` and `(104,112)`. The following block starts at `y=139`; the empty inline-block baseline includes the bounded 3px descent measured in Brave at font-size 16. `pre-wrap` preserves both spaces and the newline; `pre-line` collapses spaces while preserving the newline. Nine normalized glyph-Y values match the browser after the documented 2px font-metric offset.

The second list items emit `02.`, `β.`, `Բ.`, `ბ.`, `b.`, and `B.`. System-font records retain the six keyword IDs and use the basic family fallback; host OS font metrics are not baked. Removed CSS2.0 declarations keep their old behavior in the CSS2.0 comparison package and are suppressed by CSS2.1. Chromium still accepts the three old `speak` values and the removed font/page properties; these are recorded as extension deltas, not used to redefine the CSS2.1 revision.

The two pages use 640×480 because CSS2.1 removed `size` and `marks`. The first content block is `(64,395,448,20)` after percentage margins; the left-page block is `(0,0,640,20)`. CSS2.0 preserves `size`, `marks`, old `speak:digits`, and font-adjust/stretch behavior.

## Pass criteria

- All 46 delta records, six marker sequences, six system fonts, seven aural revision keywords, page records, and exact geometry match the hand-written expectations.
- Eleven computed CSS values match Brave. Thirteen deltas are explicit: three old `speak` extensions, four removed font/page properties, and six host-dependent system-font families.
- Nineteen of 20 print-adjusted geometry components match; only the screen/content width differs. The RGBA comparison records 10,099 different pixels and no pixel-identity claim.
- Repeated bakes are byte-identical; all three invalid manifests fail without output; the CSS2.0 comparison omits section 78.
- Default and compile-disabled C99 smoke cover two opens, two sequential reads per open, malformed/duplicate records, runtime switches, rendering, and `NOT_COMPILED` behavior.
- `tools/css21_delta_evidence.py --bake <athena_bake> --smoke <athena_css21_delta_smoke> --check` reports **0 changed files**.

The PASS scope is this revision-delta fixture. Complete CSS2.1 table/generated-content behavior, the complete W3C suite, unrestricted inline-block baselines and counter ranges, and browser-identical typography are separate work.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css21_delta_smoke athena_css21_delta_disabled_smoke -j 4
py -3 tools/css21_delta_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css21_delta_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css21_delta_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
