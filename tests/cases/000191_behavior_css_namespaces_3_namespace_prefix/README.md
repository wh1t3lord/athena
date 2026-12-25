# 000191 — namespace-prefix

## What is tested

Resolve qualified element names and prefixes.

Registry key: `000191_behavior_css_namespaces_3_namespace_prefix`. Profiles: **CSS_NAMESPACES_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Resolve qualified element names and prefixes. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/css-namespaces-3/#namespace-prefix](https://www.w3.org/TR/css-namespaces-3/#namespace-prefix).

Probe input:

```css
svg|rect { fill: red; }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000191_behavior_css_namespaces_3_namespace_prefix
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-namespaces-3/#namespace-prefix](https://www.w3.org/TR/css-namespaces-3/#namespace-prefix).
