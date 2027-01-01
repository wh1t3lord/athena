# 000540 — clear

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000540_css_clear`. Profiles: **CSS_1, CSS_2_0, CSS_2_1, CSS_PAGE_FLOATS_3, CSS_LOGICAL_1**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_1 (1 revised 11 Apr 2008)** — [normative definition](https://www.w3.org/TR/2008/REC-CSS1-20080411/#clear).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-clear).
  - Value: `none | left | right | both | inherit`.
  - Initial: `none`; inherited: `no`.
- **CSS_2_1 (2.1)** — [normative definition](https://www.w3.org/TR/2011/REC-CSS2-20110607/#propdef-clear).
  - Value: `none | left | right | both | inherit`.
  - Initial: `none`; inherited: `no`.
- **CSS_PAGE_FLOATS_3 (3)** — [normative definition](https://www.w3.org/TR/css-page-floats-3/#clearing_page_floats).
  - Value: `inline-start | inline-end | block-start | block-end | left | right | top | bottom | both-inline | both-block | both | none`.
  - Initial: `none`; inherited: `no`.
  - Computed value: `specified keyword`.
- **CSS_LOGICAL_1 (1)** — [normative definition](https://www.w3.org/TR/css-logical-1/#float-clear).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
  - Computed value: `specified keyword`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS1 has profile-specific `PASS` [executable and spec-derived evidence](../001208_css1_float_clear/golden/float-v1.json). Documented metric/raster deltas remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked CSS profiles still require behavioral evidence.
CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../001208_css1_float_clear/golden/float-v1.json). Revision deltas and documented limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001265_css3_logical_keywords/golden/keywords-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000540_css_clear
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2008/REC-CSS1-20080411/#clear](https://www.w3.org/TR/2008/REC-CSS1-20080411/#clear).
