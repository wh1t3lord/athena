# 000558 — counter-reset

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000558_css_counter_reset`. Profiles: **CSS_2_0, CSS_2_1, CSS_LISTS_3**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-counter-reset).
  - Value: `[ <identifier> <integer>? ]+ | none | inherit`.
  - Initial: `none`; inherited: `no`.
- **CSS_2_1 (2.1)** — [normative definition](https://www.w3.org/TR/2011/REC-CSS2-20110607/#propdef-counter-reset).
  - Value: `[ <identifier> <integer>? ]+ | none | inherit`.
  - Initial: `none`; inherited: `no`.
- **CSS_LISTS_3 (3)** — [normative definition](https://www.w3.org/TR/css-lists-3/#counter-reset).
  - Value: `[ > >? | > >? ]+ | none`.
  - Initial: `none`; inherited: `no`.
  - Computed value: `the keyword ''counter-reset/none'' or a list, each item an identifier or a ''reversed()'' function paired with an integer`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001220_css2_content/golden/content-v1.json). Other CSS2.0 properties and behaviors remain independent.
CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../001220_css2_content/golden/content-v1.json). Revision deltas and documented limits remain explicit in the focused evidence.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001251_css3_lists/golden/lists-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000558_css_counter_reset
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-counter-reset](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-counter-reset).
