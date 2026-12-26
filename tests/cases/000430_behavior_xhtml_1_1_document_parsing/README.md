# 000430 — document-parsing

## What is tested

Construct the document according to this profile's grammar and error rules.

Registry key: `000430_behavior_xhtml_1_1_document_parsing`. Profiles: **XHTML_1_1**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Construct the document according to this profile's grammar and error rules. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/2010/REC-xhtml11-20101123#document-parsing](https://www.w3.org/TR/2010/REC-xhtml11-20101123#document-parsing).

Probe input:

```css
<html><head></head><body>Athena</body></html>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

XHTML has profile-specific `PASS` [executable and spec-derived evidence](../001168_xhtml_profiles/golden/xhtml-v1.json). The four pinned profiles and RGBA8 outputs are in `001168_xhtml_profiles/golden`.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000430_behavior_xhtml_1_1_document_parsing
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2010/REC-xhtml11-20101123#document-parsing](https://www.w3.org/TR/2010/REC-xhtml11-20101123#document-parsing).
