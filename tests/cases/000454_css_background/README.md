# 000454 — background

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000454_css_background`. Profiles: **CSS_1, CSS_2_0, CSS_2_1, CSS_BACKGROUNDS_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_1 (1 revised 11 Apr 2008)** — [normative definition](https://www.w3.org/TR/2008/REC-CSS1-20080411/#background).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-background).
  - Value: `['background-color' || 'background-image' || 'background-repeat' || 'background-attachment' || 'background-position'] | inherit`.
  - Initial: `XX`; inherited: `no`.
- **CSS_2_1 (2.1)** — [normative definition](https://www.w3.org/TR/2011/REC-CSS2-20110607/#propdef-background).
  - Value: `['background-color' || 'background-image' || 'background-repeat' || 'background-attachment' || 'background-position'] | inherit`.
  - Initial: `see individual properties`; inherited: `no`.
- **CSS_BACKGROUNDS_3 (3)** — [normative definition](https://www.w3.org/TR/css-backgrounds-3/#background).
  - Value: `>#? , >`.
  - Initial: `see individual properties`; inherited: `no`.
  - Computed value: `see individual properties`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS1 has profile-specific `PASS` [executable and spec-derived evidence](../001194_css1_background_shorthand/golden/shorthand-v1.json). Documented metric/raster deltas remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked CSS profiles still require behavioral evidence.
CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../001194_css1_background_shorthand/golden/shorthand-v1.json). Revision deltas and documented limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000454_css_background
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2008/REC-CSS1-20080411/#background](https://www.w3.org/TR/2008/REC-CSS1-20080411/#background).
