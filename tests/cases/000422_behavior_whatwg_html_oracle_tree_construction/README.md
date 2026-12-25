# 000422 — tree-construction

## What is tested

Apply insertion modes, adoption agency and foster parenting.

Registry key: `000422_behavior_whatwg_html_oracle_tree_construction`. Profiles: **WHATWG_HTML_ORACLE**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Apply insertion modes, adoption agency and foster parenting. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://html.spec.whatwg.org/#tree-construction](https://html.spec.whatwg.org/#tree-construction).

Probe input:

```css
<div id='target'>Athena</div>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000422_behavior_whatwg_html_oracle_tree_construction
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://html.spec.whatwg.org/#tree-construction](https://html.spec.whatwg.org/#tree-construction).
