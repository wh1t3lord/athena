# 000843 — text-shadow

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000843_css_text_shadow`. Profiles: **CSS_2_0, CSS_TEXT_DECOR_3**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-text-shadow).
  - Value: `none | [<color> || <length> <length> <length>? ,]* [<color> || <length> <length> <length>?] | inherit`.
  - Initial: `none`; inherited: `no (see prose)`.
- **CSS_TEXT_DECOR_3 (3)** — [normative definition](https://www.w3.org/TR/css-text-decor-3/#text-shadow-property).
  - Value: `none | [ >? && [ >{2} >? ] ]#`.
  - Initial: `none`; inherited: `yes`.
  - Computed value: `either the keyword ''box-shadow/none'' or a list, each item consisting of three absolute lengths plus a computed color`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001216_css2_text/golden/text-v1.json). Other CSS2.0 properties and behaviors remain independent.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001243_css3_text_decor/golden/decor-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000843_css_text_shadow
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-text-shadow](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-text-shadow).
