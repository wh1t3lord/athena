# 000838 — text-emphasis-style

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000838_css_text_emphasis_style`. Profiles: **CSS_TEXT_DECOR_3**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_TEXT_DECOR_3 (3)** — [normative definition](https://www.w3.org/TR/css-text-decor-3/#text-emphasis-style-property).
  - Value: `none | [ [ filled | open ] || [ dot | circle | double-circle | triangle | sesame ] ] | >`.
  - Initial: `none`; inherited: `yes`.
  - Computed value: `the keyword ''text-emphasis-style/none'', a pair of keywords representing the shape and fill, or a string`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001243_css3_text_decor/golden/decor-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000838_css_text_emphasis_style
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-text-decor-3/#text-emphasis-style-property](https://www.w3.org/TR/css-text-decor-3/#text-emphasis-style-property).
