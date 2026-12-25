# 000176 — font-face-interface

## What is tested

Construct and inspect FontFace objects.

Registry key: `000176_behavior_css_font_loading_3_font_face_interface`. Profiles: **CSS_FONT_LOADING_3**. Status: **N/A:scripting-stage-12.6**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Construct and inspect FontFace objects. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/css-font-loading-3/#font-face-interface](https://www.w3.org/TR/css-font-loading-3/#font-face-interface).

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current exclusion: `scripting-stage-12.6`. The reason and normative reference must remain machine-readable.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000176_behavior_css_font_loading_3_font_face_interface
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-font-loading-3/#font-face-interface](https://www.w3.org/TR/css-font-loading-3/#font-face-interface).
