# 000565 — display

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000565_css_display`. Profiles: **CSS_1, CSS_2_0, CSS_2_1, CSS_DISPLAY_3, CSS_GRID_3, CSS_RUBY_1, CSS_FLEXBOX_1, CSS_GRID_1, CSS_GRID_2**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_1 (1 revised 11 Apr 2008)** — [normative definition](https://www.w3.org/TR/2008/REC-CSS1-20080411/#display).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
- **CSS_2_0 (2.0 original)** — [normative definition](https://www.w3.org/TR/1998/REC-CSS2-19980512/#propdef-display).
  - Value: `inline | block | list-item | run-in | compact | marker | table | inline-table | table-row-group | table-header-group | table-footer-group | table-row | table-column-group | table-column | table-cell | table-caption | none | inherit`.
  - Initial: `inline`; inherited: `no`.
- **CSS_2_1 (2.1)** — [normative definition](https://www.w3.org/TR/2011/REC-CSS2-20110607/#propdef-display).
  - Value: `inline | block | list-item | inline-block | table | inline-table | table-row-group | table-header-group | table-footer-group | table-row | table-column-group | table-column | table-cell | table-caption | none | inherit`.
  - Initial: `inline`; inherited: `no`.
- **CSS_DISPLAY_3 (3)** — [normative definition](https://www.w3.org/TR/css-display-3/#the-display-properties).
  - Value: `[ > || > ] | > | > | > | >`.
  - Initial: `inline`; inherited: `no`.
  - Computed value: `a pair of keywords representing the [=inner display type|inner=] and [=outer display type|outer=] display types plus optional ''list-item'' flag, or a > or > keyword; see prose in a variety of specs for computation rules`.
- **CSS_GRID_3 (3)** — [normative definition](https://www.w3.org/TR/css-grid-3/#grid-lanes-containers).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
- **CSS_RUBY_1 (1)** — [normative definition](https://www.w3.org/TR/css-ruby-1/#ruby-display).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
- **CSS_FLEXBOX_1 (1)** — [normative definition](https://www.w3.org/TR/css-flexbox-1/#flex-containers).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
- **CSS_GRID_1 (1)** — [normative definition](https://www.w3.org/TR/css-grid-1/#grid-containers).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.
- **CSS_GRID_2 (2)** — [normative definition](https://www.w3.org/TR/css-grid-2/#grid-containers).
  - Value: `see linked definition`.
  - Initial: `see linked definition`; inherited: `see linked definition`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS1 has profile-specific `PASS` [executable and spec-derived evidence](../001207_css1_display/golden/display-v1.json). Documented metric/raster deltas remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked CSS profiles still require behavioral evidence.
CSS2.0 has a separate profile-specific `PASS` [executable and spec-derived evidence](../001219_css2_tables/golden/tables-v1.json). The primary manifest retains the CSS1 evidence link; coverage.txt stores both profile links.
CSS2.1 has profile-specific `PASS` [executable and spec-derived evidence](../001225_css21_delta/golden/delta-v1.json). Revision deltas and documented limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001246_css3_display/golden/display-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000565_css_display
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2008/REC-CSS1-20080411/#display](https://www.w3.org/TR/2008/REC-CSS1-20080411/#display).
