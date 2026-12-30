# 000072 — aural-media

## What is tested

Evaluate the profile's aural or speech behavior.

Registry key: `000072_behavior_css_2_0_aural_media`. Profiles: **CSS_2_0**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Evaluate the profile's aural or speech behavior. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#aural](https://www.w3.org/TR/1998/REC-CSS2-19980512/#aural).

Probe input:

```css
@media aural { #target { volume: 50; } }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

CSS2.0 has profile-specific `PASS` [executable and spec-derived evidence](../001223_css2_aural/golden/aural-v1.json). Other CSS2.0 properties and behaviors remain independent.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000072_behavior_css_2_0_aural_media
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1998/REC-CSS2-19980512/#aural](https://www.w3.org/TR/1998/REC-CSS2-19980512/#aural).
