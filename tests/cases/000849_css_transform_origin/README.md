# 000849 — transform-origin

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000849_css_transform_origin`. Profiles: **CSS_TRANSFORMS_1**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_TRANSFORMS_1 (1)** — [normative definition](https://www.w3.org/TR/css-transforms-1/#propdef-transform-origin).
  - Value: `[ left | center | right | top | bottom | > ] | [ left | center | right | > ] [ top | center | bottom | > ] >? | [ [ center | left | right ] && [ center | top | bottom ] ] >?`.
  - Initial: `50% 50%`; inherited: `no`.
  - Computed value: `see 'background-position'`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000849_css_transform_origin
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-transforms-1/#propdef-transform-origin](https://www.w3.org/TR/css-transforms-1/#propdef-transform-origin).
