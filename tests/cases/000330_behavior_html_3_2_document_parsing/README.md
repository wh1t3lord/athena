# 000330 — document-parsing

## What is tested

Construct the document according to this profile's grammar and error rules.

Registry key: `000330_behavior_html_3_2_document_parsing`. Profiles: **HTML_3_2**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Construct the document according to this profile's grammar and error rules. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/REC-html32#document-parsing](https://www.w3.org/TR/REC-html32#document-parsing).

Probe input:

```css
<html><head></head><body>Athena</body></html>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

HTML 3.2 has profile-specific `PASS` [executable and spec-derived evidence](../001161_html32_tables/golden/tables-v1.json). The pinned table package and RGBA8 output are in `001161_html32_tables/golden`.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000330_behavior_html_3_2_document_parsing
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/REC-html32#document-parsing](https://www.w3.org/TR/REC-html32#document-parsing).
