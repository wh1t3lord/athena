# 001148 — script

## What is tested

Instantiate the RML element with its documented attributes, events and content model.

Registry key: `001148_rml_script`. Profiles: **RML**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **RML (c5910cceeeacd008cae70ff9290dc8cc38b13f28)** — [normative definition](https://mikke89.github.io/RmlUiDoc/pages/rml/documents.html#script).
  - Enabled by the corresponding RmlUi plugin.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/001148_rml_script
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://mikke89.github.io/RmlUiDoc/pages/rml/documents.html#script](https://mikke89.github.io/RmlUiDoc/pages/rml/documents.html#script).
