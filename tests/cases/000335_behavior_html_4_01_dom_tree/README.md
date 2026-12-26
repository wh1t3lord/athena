# 000335 — dom-tree

## What is tested

Expose linear document order and parent-child relationships.

Registry key: `000335_behavior_html_4_01_dom_tree`. Profiles: **HTML_4_01**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Expose linear document order and parent-child relationships. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/1999/REC-html401-19991224#dom-tree](https://www.w3.org/TR/1999/REC-html401-19991224#dom-tree).

Probe input:

```css
<div id='target'><span>Athena</span></div>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

HTML 4.01 has profile-specific `PASS` [executable and spec-derived evidence](../001162_html401_profiles/golden/html401-v1.json). The three pinned profiles and RGBA8 outputs are in `001162_html401_profiles/golden`.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000335_behavior_html_4_01_dom_tree
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/1999/REC-html401-19991224#dom-tree](https://www.w3.org/TR/1999/REC-html401-19991224#dom-tree).
