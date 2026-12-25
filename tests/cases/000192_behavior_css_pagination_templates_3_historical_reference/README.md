# 000192 — historical-reference

## What is tested

Track the superseded or placeholder module without duplicating its successor.

Registry key: `000192_behavior_css_pagination_templates_3_historical_reference`. Profiles: **CSS_PAGINATION_TEMPLATES_3**. Status: **N/A:superseded-historical-reference-only**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Track the superseded or placeholder module without duplicating its successor. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/2012/WD-css3-regions-20120823/#paginated-templates](https://www.w3.org/TR/2012/WD-css3-regions-20120823/#paginated-templates).

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current exclusion: `superseded-historical-reference-only`. The reason and normative reference must remain machine-readable.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000192_behavior_css_pagination_templates_3_historical_reference
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2012/WD-css3-regions-20120823/#paginated-templates](https://www.w3.org/TR/2012/WD-css3-regions-20120823/#paginated-templates).
