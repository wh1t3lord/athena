# 000656 — line-fit-edge

## What is tested

Parse, cascade, compute, lay out and paint the property across the linked profile revisions.

Registry key: `000656_css_line_fit_edge`. Profiles: **CSS_INLINE_3**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **CSS_INLINE_3 (3)** — [normative definition](https://www.w3.org/TR/css-inline-3/#text-edges).
  - Value: `leading | >`.
  - Initial: `leading`; inherited: `yes`.
  - Computed value: `the specified keyword`.

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001247_css3_inline/golden/inline-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000656_css_line_fit_edge
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-inline-3/#text-edges](https://www.w3.org/TR/css-inline-3/#text-edges).
