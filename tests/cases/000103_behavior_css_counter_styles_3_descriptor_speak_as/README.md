# 000103 — descriptor-speak-as

## What is tested

Apply the @counter-style speak-as descriptor including defaults and invalid values.

Registry key: `000103_behavior_css_counter_styles_3_descriptor_speak_as`. Profiles: **CSS_COUNTER_STYLES_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Apply the @counter-style speak-as descriptor including defaults and invalid values. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/css-counter-styles-3/#counter-style-speak-as](https://www.w3.org/TR/css-counter-styles-3/#counter-style-speak-as).

Probe input:

```css
@counter-style athena { system: numeric; symbols: '0' '1'; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000103_behavior_css_counter_styles_3_descriptor_speak_as
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-counter-styles-3/#counter-style-speak-as](https://www.w3.org/TR/css-counter-styles-3/#counter-style-speak-as).
