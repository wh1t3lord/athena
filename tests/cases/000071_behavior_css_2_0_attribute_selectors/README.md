# 000071 — attribute-selectors

## What is tested

Match presence, exact, includes and dash attribute selectors.

Registry key: `000071_behavior_css_2_0_attribute_selectors`. Profiles: **CSS_2_0**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Match presence, exact, includes and dash attribute selectors. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#attribute-selectors](https://www.w3.org/TR/1998/REC-CSS2-19980512/#attribute-selectors).

Probe input:

```css
#target[id] { color: red; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001214_css2_selectors/golden/selectors-v1.json). Other CSS2.0 properties and behaviors remain independent.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000071_behavior_css_2_0_attribute_selectors
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#attribute-selectors](https://www.w3.org/TR/1998/REC-CSS2-19980512/#attribute-selectors).
