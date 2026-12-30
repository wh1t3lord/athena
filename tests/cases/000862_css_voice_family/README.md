# 000862 — voice-family

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000862_css_voice_family`. Profiles: **CSS_2_0, CSS_2_1, CSS_SPEECH_1, CSS_SPEECH_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-voice-family).
  - Value: `[[<specific-voice> | <generic-voice> ],]* [<specific-voice> | <generic-voice> ] | inherit`.
  - Initial: `depends on user agent`; inherited: `yes`.
- **CSS_2_1 (2.1)** — [normative definition](https://www.w3.org/TR/2011/REC-CSS2-20110607/#propdef-voice-family).
  - Value: `[[<specific-voice> | <generic-voice> ],]* [<specific-voice> | <generic-voice> ] | inherit`.
  - Initial: `depends on user agent`; inherited: `yes`.
- **CSS_SPEECH_1 (1)** — [normative definition](https://www.w3.org/TR/css-speech-1/#voice-props-voice-family).
  - Value: `[ > | > ]# | preserve`.
  - Initial: `implementation-dependent`; inherited: `yes`.
  - Computed value: `specified value`.
- **CSS_SPEECH_3 (historical)** — [normative definition](https://www.w3.org/TR/2018/NOTE-css3-speech-20180605/#voice-family).
  - Value: `[[<name> | <generic-voice>],]* [<name> | <generic-voice>] | preserve`.
  - Initial: `implementation-dependent`; inherited: `yes`.
  - Computed value: `specified value`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001223_css2_aural/golden/aural-v1.json). Other CSS2.0 properties and behaviors remain independent.
CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../001223_css2_aural/golden/aural-v1.json). Revision deltas and documented limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000862_css_voice_family
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-voice-family](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-voice-family).
