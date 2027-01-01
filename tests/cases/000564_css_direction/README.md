# 000564 — direction

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000564_css_direction`. Profiles: **CSS_2_0, CSS_2_1, CSS_WRITING_MODES_3**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-direction).
  - Value: `ltr | rtl | inherit`.
  - Initial: `ltr`; inherited: `yes`.
- **CSS_2_1 (2.1)** — [normative definition](https://www.w3.org/TR/2011/REC-CSS2-20110607/#propdef-direction).
  - Value: `ltr | rtl | inherit`.
  - Initial: `ltr`; inherited: `yes`.
- **CSS_WRITING_MODES_3 (3)** — [normative definition](https://www.w3.org/TR/css-writing-modes-3/#direction).
  - Value: `ltr | rtl`.
  - Initial: `ltr`; inherited: `yes`.
  - Computed value: `specified value`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001216_css2_text/golden/text-v1.json). Other CSS2.0 properties and behaviors remain independent.
CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../001216_css2_text/golden/text-v1.json). Revision deltas and documented limits remain explicit in the focused evidence.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001254_css3_writing/golden/writing-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000564_css_direction
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-direction](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-direction).
