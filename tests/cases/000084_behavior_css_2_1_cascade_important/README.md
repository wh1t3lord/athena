# 000084 — cascade-important

## What is tested

Resolve author, user and important origin ordering.

Registry key: `000084_behavior_css_2_1_cascade_important`. Profiles: **CSS_2_1**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Resolve author, user and important origin ordering. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/2011/REC-CSS2-20110607/#cascade](https://www.w3.org/TR/2011/REC-CSS2-20110607/#cascade).

Probe input:

```css
#target { color: red !important; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.
CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../001215_css2_cascade_origins/golden/origins-v1.json). Revision deltas and documented limits remain explicit in the focused evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000084_behavior_css_2_1_cascade_important
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2011/REC-CSS2-20110607/#cascade](https://www.w3.org/TR/2011/REC-CSS2-20110607/#cascade).
