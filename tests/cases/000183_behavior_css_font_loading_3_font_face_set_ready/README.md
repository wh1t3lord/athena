# 000183 — font-face-set-ready

## What is tested

Resolve the ready promise after layout and loading.

Registry key: `000183_behavior_css_font_loading_3_font_face_set_ready`. Profiles: **CSS_FONT_LOADING_3**. Status: **N/A:scripting-stage-12.6**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Resolve the ready promise after layout and loading. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/css-font-loading-3/#font-face-set-interface-ready](https://www.w3.org/TR/css-font-loading-3/#font-face-set-interface-ready).

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current exclusion: `scripting-stage-12.6`. The reason and normative reference must remain machine-readable.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000183_behavior_css_font_loading_3_font_face_set_ready
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-font-loading-3/#font-face-set-interface-ready](https://www.w3.org/TR/css-font-loading-3/#font-face-set-interface-ready).
