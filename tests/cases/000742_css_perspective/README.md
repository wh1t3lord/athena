# 000742 — perspective

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000742_css_perspective`. Profiles: **CSS_TRANSFORMS_2**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_TRANSFORMS_2 (2)** — [normative definition](https://www.w3.org/TR/css-transforms-2/#propdef-perspective).
  - Value: `none | >`.
  - Initial: `none`; inherited: `no`.
  - Computed value: `the keyword ''perspective/none'' or an absolute length`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000742_css_perspective
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-transforms-2/#propdef-perspective](https://www.w3.org/TR/css-transforms-2/#propdef-perspective).
