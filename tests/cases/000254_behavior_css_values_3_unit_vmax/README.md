# 000254 — unit-vmax

## What is tested

Resolve the vmax unit with normative conversion and range behavior.

Registry key: `000254_behavior_css_values_3_unit_vmax`. Profiles: **CSS_VALUES_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Resolve the vmax unit with normative conversion and range behavior. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/css-values-3/#viewport-relative-lengths](https://www.w3.org/TR/css-values-3/#viewport-relative-lengths).

Probe input:

```css
#target { width: 1vmax; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000254_behavior_css_values_3_unit_vmax
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-values-3/#viewport-relative-lengths](https://www.w3.org/TR/css-values-3/#viewport-relative-lengths).
