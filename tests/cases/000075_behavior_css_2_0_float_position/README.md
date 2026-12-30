# 000075 — float-position

## What is tested

Resolve float clearance and positioned stacking.

Registry key: `000075_behavior_css_2_0_float_position`. Profiles: **CSS_2_0**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Resolve float clearance and positioned stacking. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#float-position](https://www.w3.org/TR/1998/REC-CSS2-19980512/#float-position).

Probe input:

```css
#target { float: left; position: relative; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001224_css2_acceptance/golden/float-position-v1.json). Other CSS2.0 properties and behaviors remain independent.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000075_behavior_css_2_0_float_position
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#float-position](https://www.w3.org/TR/1998/REC-CSS2-19980512/#float-position).
