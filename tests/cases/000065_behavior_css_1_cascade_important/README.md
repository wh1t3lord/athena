# 000065 — cascade-important

## What is tested

Resolve important declarations and origin order.

Registry key: `000065_behavior_css_1_cascade_important`. Profiles: **CSS_1**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Resolve important declarations and origin order. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/2008/REC-CSS1-20080411/#cascade](https://www.w3.org/TR/2008/REC-CSS1-20080411/#cascade).

Probe input:

```css
#target { color: red !important; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS1 has profile-specific `PASS` [executable and spec-derived evidence](../001211_css1_cascade/golden/cascade-v1.json). Documented metric/raster deltas remain explicit in the focused evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000065_behavior_css_1_cascade_important
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2008/REC-CSS1-20080411/#cascade](https://www.w3.org/TR/2008/REC-CSS1-20080411/#cascade).
