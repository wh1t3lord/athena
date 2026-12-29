# 000601 — font-stretch

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000601_css_font_stretch`. Profiles: **CSS_2_0, CSS_FONTS_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-font-stretch).
  - Value: `normal | wider | narrower | ultra-condensed | extra-condensed | condensed | semi-condensed | semi-expanded | expanded | extra-expanded | ultra-expanded | inherit`.
  - Initial: `normal`; inherited: `yes`.
- **CSS_FONTS_3 (3)** — [normative definition](https://www.w3.org/TR/css-fonts-3/#propdef-font-stretch).
  - Value: `normal | ultra-condensed | extra-condensed | condensed | semi-condensed | semi-expanded | expanded | extra-expanded | ultra-expanded`.
  - Initial: `normal`; inherited: `yes`.
  - Computed value: `as specified`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001216_css2_text/golden/text-v1.json). Other CSS2.0 properties and behaviors remain independent.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000601_css_font_stretch
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-font-stretch](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-font-stretch).
