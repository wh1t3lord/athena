# 000389 — module-behavior

## What is tested

RCSS custom properties and variables.

Registry key: `000389_behavior_rcss_variables_module_behavior`. Profiles: **RCSS_VARIABLES**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

RCSS custom properties and variables. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://mikke89.github.io/RmlUiDoc/pages/rcss/custom_properties.html](https://mikke89.github.io/RmlUiDoc/pages/rcss/custom_properties.html).

Probe input:

```css
<body><div id='target'>Athena</div></body>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000389_behavior_rcss_variables_module_behavior
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://mikke89.github.io/RmlUiDoc/pages/rcss/custom_properties.html](https://mikke89.github.io/RmlUiDoc/pages/rcss/custom_properties.html).
