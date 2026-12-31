# 000803 — string-set

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000803_css_string_set`. Profiles: **CSS_CONTENT_3, CSS_GCPM_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_CONTENT_3 (3)** — [normative definition](https://www.w3.org/TR/css-content-3/#string-set).
  - Value: `none | [ > >+ ]#`.
  - Initial: `none`; inherited: `no`.
  - Computed value: `the keyword ''string-set/none'' or a list, each item an identifier paired with a list of string values`.
- **CSS_GCPM_3 (3)** — [normative definition](https://www.w3.org/TR/css-gcpm-3/#setting-named-strings-the-string-set-pro).
  - Value: `[ > > ]# | none`.
  - Initial: `none`; inherited: `no`.
  - Computed value: `specified value`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001252_css3_content/golden/content-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000803_css_string_set
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-content-3/#string-set](https://www.w3.org/TR/css-content-3/#string-set).
