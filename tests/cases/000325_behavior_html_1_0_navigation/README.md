# 000325 — navigation

## What is tested

Resolve document navigation and resource references.

Registry key: `000325_behavior_html_1_0_navigation`. Profiles: **HTML_1_0**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Resolve document navigation and resource references. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt#navigation](https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt#navigation).

Probe input:

```css
<a href='next.html'>Next</a>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

HTML 1.0 has profile-specific `PASS` [executable and spec-derived evidence](../001157_html10_draft/golden/html10-v1.json). The pinned historical package and RGBA8 output are in `001157_html10_draft/golden`.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000325_behavior_html_1_0_navigation
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt#navigation](https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt#navigation).
