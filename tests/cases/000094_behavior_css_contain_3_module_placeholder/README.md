# 000094 — module-placeholder

## What is tested

Track the superseded or placeholder module without duplicating its successor.

Registry key: `000094_behavior_css_contain_3_module_placeholder`. Profiles: **CSS_CONTAIN_3**. Status: **N/A:features-moved-to-css-contain2-and-css-conditional5**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Track the superseded or placeholder module without duplicating its successor. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/css-contain-3/#contain-3](https://www.w3.org/TR/css-contain-3/#contain-3).

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current exclusion: `features-moved-to-css-contain2-and-css-conditional5`. The reason and normative reference must remain machine-readable.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000094_behavior_css_contain_3_module_placeholder
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-contain-3/#contain-3](https://www.w3.org/TR/css-contain-3/#contain-3).
