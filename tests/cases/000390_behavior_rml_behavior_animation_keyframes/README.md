# 000390 — animation-keyframes

## What is tested

Evaluate RCSS animation keyframes and timing.

Registry key: `000390_behavior_rml_behavior_animation_keyframes`. Profiles: **RML_BEHAVIOR**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Evaluate RCSS animation keyframes and timing. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://mikke89.github.io/RmlUiDoc/pages/rcss/animations.html](https://mikke89.github.io/RmlUiDoc/pages/rcss/animations.html).

Probe input:

```css
@keyframes move { from { left: 0px; } to { left: 10px; } }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000390_behavior_rml_behavior_animation_keyframes
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://mikke89.github.io/RmlUiDoc/pages/rcss/animations.html](https://mikke89.github.io/RmlUiDoc/pages/rcss/animations.html).
