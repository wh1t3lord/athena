# 000369 — script-execution

## What is tested

Execute script-dependent document behavior.

Registry key: `000369_behavior_html_5_2_script_execution`. Profiles: **HTML_5_2**. Status: **N/A:scripting-stage-12.6**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Execute script-dependent document behavior. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/2017/REC-html52-20171214/#script-execution](https://www.w3.org/TR/2017/REC-html52-20171214/#script-execution).

Probe input:

```css
<div id='target'>Athena</div>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current exclusion: `scripting-stage-12.6`. The reason and normative reference must remain machine-readable.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000369_behavior_html_5_2_script_execution
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2017/REC-html52-20171214/#script-execution](https://www.w3.org/TR/2017/REC-html52-20171214/#script-execution).
