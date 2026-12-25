# 000398 — event-pointer

## What is tested

Route click, mouse, wheel and drag events.

Registry key: `000398_behavior_rml_behavior_event_pointer`. Profiles: **RML_BEHAVIOR**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Route click, mouse, wheel and drag events. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://mikke89.github.io/RmlUiDoc/pages/rml/controls.html](https://mikke89.github.io/RmlUiDoc/pages/rml/controls.html).

Probe input:

```css
<button id='target'>Athena</button>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000398_behavior_rml_behavior_event_pointer
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://mikke89.github.io/RmlUiDoc/pages/rml/controls.html](https://mikke89.github.io/RmlUiDoc/pages/rml/controls.html).
