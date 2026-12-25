# 000864 — voice-range

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000864_css_voice_range`. Profiles: **CSS_SPEECH_1, CSS_SPEECH_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_SPEECH_1 (1)** — [normative definition](https://www.w3.org/TR/css-speech-1/#voice-props-voice-range).
  - Value: `> && absolute | [ [ x-low | low | medium | high | x-high ] || [ > | > | > ] ]`.
  - Initial: `medium`; inherited: `yes`.
  - Computed value: `one of the predefined pitch keywords if only the keyword is specified by itself, otherwise an absolute frequency calculated by converting the keyword value (if any) to a fixed frequency based on the current voice-family and by applying the specified relative offset (if any)`.
- **CSS_SPEECH_3 (historical)** — [normative definition](https://www.w3.org/TR/2018/NOTE-css3-speech-20180605/#voice-range).
  - Value: `<frequency> && absolute | [[x-low | low | medium | high | x-high] || [<frequency> | <semitones> | <percentage>]]`.
  - Initial: `medium`; inherited: `yes`.
  - Computed value: `one of the predefined pitch keywords if only the keyword is specified by itself, otherwise an absolute frequency calculated by converting the keyword value (if any) to a fixed frequency based on the current voice-family and by applying the specified relative offset (if any)`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000864_css_voice_range
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-speech-1/#voice-props-voice-range](https://www.w3.org/TR/css-speech-1/#voice-props-voice-range).
