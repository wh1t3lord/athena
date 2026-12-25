# 000404 — script-plugin

## What is tested

Execute script plugin behavior.

Registry key: `000404_behavior_rml_behavior_script_plugin`. Profiles: **RML_BEHAVIOR**. Status: **N/A:scripting-stage-12.6**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Execute script plugin behavior. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://mikke89.github.io/RmlUiDoc/pages/rml/documents.html#script](https://mikke89.github.io/RmlUiDoc/pages/rml/documents.html#script).

Probe input:

```css
<script>/* script stage */</script>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current exclusion: `scripting-stage-12.6`. The reason and normative reference must remain machine-readable.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000404_behavior_rml_behavior_script_plugin
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://mikke89.github.io/RmlUiDoc/pages/rml/documents.html#script](https://mikke89.github.io/RmlUiDoc/pages/rml/documents.html#script).
