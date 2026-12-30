# 000070 — at-page

## What is tested

Apply named page rules and page margins.

Registry key: `000070_behavior_css_2_0_at_page`. Profiles: **CSS_2_0**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Apply named page rules and page margins. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#at-page](https://www.w3.org/TR/1998/REC-CSS2-19980512/#at-page).

Probe input:

```css
@page { margin: 1cm; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001222_css2_pages/golden/pages-v1.json). Other CSS2.0 properties and behaviors remain independent.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000070_behavior_css_2_0_at_page
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#at-page](https://www.w3.org/TR/1998/REC-CSS2-19980512/#at-page).
