# 000860 — voice-balance

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000860_css_voice_balance`. Profiles: **CSS_SPEECH_1, CSS_SPEECH_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_SPEECH_1 (1)** — [normative definition](https://www.w3.org/TR/css-speech-1/#mixing-props-voice-balance).
  - Value: `> | left | center | right | leftwards | rightwards`.
  - Initial: `center`; inherited: `yes`.
  - Computed value: `the specified value resolved to a <number> between ''-100'' and ''100'' (inclusive)`.
- **CSS_SPEECH_3 (historical)** — [normative definition](https://www.w3.org/TR/2018/NOTE-css3-speech-20180605/#voice-balance).
  - Value: `<number> | left | center | right | leftwards | rightwards`.
  - Initial: `center`; inherited: `yes`.
  - Computed value: `the specified value resolved to a <number> between ‘-100’ and ‘100’ (inclusive)`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000860_css_voice_balance
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-speech-1/#mixing-props-voice-balance](https://www.w3.org/TR/css-speech-1/#mixing-props-voice-balance).
