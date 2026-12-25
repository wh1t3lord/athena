# 001058 — display

## What is tested

Parse and render the RCSS property with its documented CSS differences.

Registry key: `001058_rcss_display`. Profiles: **RCSS**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **RCSS (c5910cceeeacd008cae70ff9290dc8cc38b13f28)** — [normative definition](https://mikke89.github.io/RmlUiDoc/pages/rcss/visual_formatting_model.html#display).
  - Value: `inline | block | inline-block | flow-root | flex | inline-flex | table | inline-table | table-row-group | table-row | table-column-group | table-column | table-cell | none`.
  - Initial: `inline`; inherited: `no`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/001058_rcss_display
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://mikke89.github.io/RmlUiDoc/pages/rcss/visual_formatting_model.html#display](https://mikke89.github.io/RmlUiDoc/pages/rcss/visual_formatting_model.html#display).
