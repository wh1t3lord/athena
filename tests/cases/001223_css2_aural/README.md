# 001223 — CSS2 aural computed profile

## What is tested

This case validates all 20 CSS2 aural properties, keyword families, angles, time/percentage values, URI shorthand, inheritance, aural/speech media selection, and invalid declaration suppression. It also checks compact binary records, canonical string interning, two-read loading, malformed and duplicate records, and independent compile/runtime switches.

Stable feature 83, `ATHENA_FEATURE_CSS_2_AURAL`, has a default-on compile macro and an independent extended runtime switch. Section 77 stores 32 40-byte computed records. The PASS scope is bounded CSS2 computed behavior; audio playback and speech-engine behavior are separate concerns.

## Inputs

- [`aural.html`](input/aural.html) — 29 identified targets, including a parent/child inheritance pair and aural/screen/speech media targets.
- [`aural.css`](input/aural.css) — all 20 properties, keyword families, angles, time/percent, URI shorthand, inheritance, media queries, and invalid declarations.
- [`aural.athbake`](input/aural.athbake) — CSS2 aural opt-in.
- [`invalid.athbake`](input/invalid.athbake) — rejected aural directive with an unexpected argument.
- [`aural-v1.athb`](golden/aural-v1.athb) — 14,016-byte package with 25 sections and FNV-1a `0x7420D11C`.
- [`browser-aural.json`](golden/browser-aural.json) and [`browser-aural.png`](golden/browser-aural.png) — Brave 159.1.101.68 capture at 640×640, DPR 1, `fromSurface=true`, with all 20 computed property queries.
- [`aural-v1.json`](golden/aural-v1.json) and [`aural-manifest.txt`](golden/aural-manifest.txt) — aggregate evidence and content identities.

Normative references are the CSS2 [`aural`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html) chapter and its property definitions, including [`azimuth`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html#propdef-azimuth), [`cue`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html#propdef-cue), [`pause`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html#propdef-pause), [`pitch`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html#propdef-pitch), [`play-during`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html#propdef-play-during), [`speak`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html#propdef-speak), [`speech-rate`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html#propdef-speech-rate), and [`volume`](https://www.w3.org/TR/1998/REC-CSS2-19980512/aural.html#propdef-volume).

## Expected behavior

All 32 element records match hand-written CSS2 expectations, producing **580 computed property checks**. `cue` and `pause` expand into longhands with normal cascade priority. Parent and child records demonstrate inheritance of every property. Aural and speech media are active while screen media is suppressed in this profile.

Angles use signed Q1 degrees, time/frequency/volume use unsigned Q4 values, and IDs reference the canonical string table. Invalid values leave the previous valid declaration intact. Package loading performs two sequential reads and requires no aural source parsing or DOM/layout reconstruction.

Brave 159.1.101.68 returns values only for `speak`: **28/29** values match, with one intentional media-context delta for `media-aural`. The other **551 values** across 19 properties are empty in the pinned Chromium capture and are reported as unsupported browser values rather than as matching behavior.

## Pass criteria

- All 29 targets match their complete 40-byte expected records, including URI IDs, keyword flags, inherited values, and reserved bytes.
- Repeated bakes are byte-identical; the invalid directive fails without output; the legacy manifest omits sections 54 and 77.
- C99 default and compile-disabled smoke cover malformed and duplicate records, independent runtime switches, two sequential reads, and `NOT_COMPILED` behavior.
- The evidence records 28 exact Brave `speak` values, one media-context delta, and 551 explicitly empty Chromium values.
- `tools/css2_aural_evidence.py --bake <athena_bake> --smoke <athena_css2_aural_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_aural_smoke athena_css2_aural_disabled_smoke -j 4
py -3 tools/css2_aural_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_aural_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_aural_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
