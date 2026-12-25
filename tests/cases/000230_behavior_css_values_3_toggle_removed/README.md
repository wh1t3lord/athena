# 000230 — toggle-removed

## What is tested

Track the function removed from the pinned Level 3 revision.

Registry key: `000230_behavior_css_values_3_toggle_removed`. Profiles: **CSS_VALUES_3**. Status: **N/A:removed-from-css-values3**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Track the function removed from the pinned Level 3 revision. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/css-values-3/#changes](https://www.w3.org/TR/css-values-3/#changes).

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current exclusion: `removed-from-css-values3`. The reason and normative reference must remain machine-readable.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000230_behavior_css_values_3_toggle_removed
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-values-3/#changes](https://www.w3.org/TR/css-values-3/#changes).
