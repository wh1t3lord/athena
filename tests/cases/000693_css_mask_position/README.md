# 000693 — mask-position

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000693_css_mask_position`. Profiles: **CSS_MASKING_1**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_MASKING_1 (1)** — [normative definition](https://www.w3.org/TR/css-masking-1/#propdef-mask-position).
  - Value: `>#`.
  - Initial: `0% 0%`; inherited: `no`.
  - Computed value: `list, each item consists of two keywords representing the origin and two offsets from that origin, each given as an absolute length (if given a >), otherwise as a percentage.`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000693_css_mask_position
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-masking-1/#propdef-mask-position](https://www.w3.org/TR/css-masking-1/#propdef-mask-position).
