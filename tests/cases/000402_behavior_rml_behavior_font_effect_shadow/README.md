# 000402 — font-effect-shadow

## What is tested

Render shadow font effects.

Registry key: `000402_behavior_rml_behavior_font_effect_shadow`. Profiles: **RML_BEHAVIOR**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Render shadow font effects. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html](https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html).

Probe input:

```css
#target { font-effect: shadow(1px, 1px, black); }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000402_behavior_rml_behavior_font_effect_shadow
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html](https://mikke89.github.io/RmlUiDoc/pages/rcss/font_effects.html).
