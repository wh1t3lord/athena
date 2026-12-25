# 000066 — pseudo-line-letter

## What is tested

Apply first-line and first-letter restrictions.

Registry key: `000066_behavior_css_1_pseudo_line_letter`. Profiles: **CSS_1**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Apply first-line and first-letter restrictions. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/2008/REC-CSS1-20080411/#pseudo-elements](https://www.w3.org/TR/2008/REC-CSS1-20080411/#pseudo-elements).

Probe input:

```css
#target::first-line { color: red; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000066_behavior_css_1_pseudo_line_letter
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2008/REC-CSS1-20080411/#pseudo-elements](https://www.w3.org/TR/2008/REC-CSS1-20080411/#pseudo-elements).
