# 000076 — generated-content

## What is tested

Generate before and after content.

Registry key: `000076_behavior_css_2_0_generated_content`. Profiles: **CSS_2_0**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Generate before and after content. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#generate](https://www.w3.org/TR/1998/REC-CSS2-19980512/#generate).

Probe input:

```css
#target::before { content: 'A'; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001220_css2_content/golden/content-v1.json). Other CSS2.0 properties and behaviors remain independent.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000076_behavior_css_2_0_generated_content
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#generate](https://www.w3.org/TR/1998/REC-CSS2-19980512/#generate).
