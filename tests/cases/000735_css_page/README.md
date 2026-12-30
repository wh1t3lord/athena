# 000735 — page

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000735_css_page`. Profiles: **CSS_2_0, CSS_PAGE_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-page).
  - Value: `<identifier> | auto`.
  - Initial: `auto`; inherited: `yes`.
- **CSS_PAGE_3 (3)** — [normative definition](https://www.w3.org/TR/css-page-3/#using-named-pages).
  - Value: `auto | >`.
  - Initial: `auto`; inherited: `no (but see prose)`.
  - Computed value: `specified value`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001222_css2_pages/golden/pages-v1.json). Other CSS2.0 properties and behaviors remain independent.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000735_css_page
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-page](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-page).
