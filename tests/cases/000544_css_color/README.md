# 000544 — color

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000544_css_color`. Profiles: **CSS_1, CSS_2_0, CSS_2_1, CSS_COLOR_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_1 (1 revised 11 Apr 2008)** — [normative definition](https://www.w3.org/TR/2008/REC-CSS1-20080411/#color).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-color).
  - Value: `<color> | inherit`.
  - Initial: `depends on user agent`; inherited: `yes`.
- **CSS_2_1 (2.1)** — [normative definition](https://www.w3.org/TR/2011/REC-CSS2-20110607/#propdef-color).
  - Value: `<color> | inherit`.
  - Initial: `depends on user agent`; inherited: `yes`.
- **CSS_COLOR_3 (3)** — [normative definition](https://www.w3.org/TR/css-color-3/#color1).
  - Value: `<color> | inherit`.
  - Initial: `depends on user agent`; inherited: `yes`.
  - Computed value: `The computed value for basic color keywords, RGB hex values and extended color keywords is the equivalent triplet of numerical RGB values, e.g. six digit hex value or rgb(...) functional value, with an alpha value of 1. The computed value of the keyword ‘transparent’ is the quadruplet of all zero numerical RGBA values, e.g. rgba(0,0,0,0). For all other values, the computed value is the specified value.`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS1 has profile-specific `PASS` [executable and spec-derived evidence](../001191_css1_color/golden/color-v1.json). Documented metric/raster deltas remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked CSS profiles still require behavioral evidence.
CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../001191_css1_color/golden/color-v1.json). Revision deltas and documented limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000544_css_color
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2008/REC-CSS1-20080411/#color](https://www.w3.org/TR/2008/REC-CSS1-20080411/#color).
