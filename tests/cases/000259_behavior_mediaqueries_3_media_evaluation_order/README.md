# 000259 — media-evaluation-order

## What is tested

Evaluate media query grammar and boolean ordering for media-evaluation-order.

Registry key: `000259_behavior_mediaqueries_3_media_evaluation_order`. Profiles: **MEDIAQUERIES_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Evaluate media query grammar and boolean ordering for media-evaluation-order. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/mediaqueries-3/#media-queries](https://www.w3.org/TR/mediaqueries-3/#media-queries).

Probe input:

```css
@media (width: 640px) { #target { display: block; } }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000259_behavior_mediaqueries_3_media_evaluation_order
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/mediaqueries-3/#media-queries](https://www.w3.org/TR/mediaqueries-3/#media-queries).
