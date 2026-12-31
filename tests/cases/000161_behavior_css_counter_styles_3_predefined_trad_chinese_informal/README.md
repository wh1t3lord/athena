# 000161 — predefined-trad-chinese-informal

## What is tested

Generate the predefined trad-chinese-informal counter style across its range and fallback.

Registry key: `000161_behavior_css_counter_styles_3_predefined_trad_chinese_informal`. Profiles: **CSS_COUNTER_STYLES_3**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Generate the predefined trad-chinese-informal counter style across its range and fallback. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/css-counter-styles-3/#predefined-counter-styles](https://www.w3.org/TR/css-counter-styles-3/#predefined-counter-styles).

Probe input:

```css
#target::before { content: counter(item, trad-chinese-informal); }
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

Current status is `IMPLEMENTING`; no full-feature conformance is claimed. Existing evidence-linked cases remain separate and keep their own measured results.
CSS3 has profile-specific `PASS` [executable and spec-derived evidence](../001251_css3_lists/golden/lists-v1.json). The documented value and raster profile limits remain explicit in the focused evidence.
The overall case remains `IMPLEMENTING` because its other linked profiles still require behavioral evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000161_behavior_css_counter_styles_3_predefined_trad_chinese_informal
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/css-counter-styles-3/#predefined-counter-styles](https://www.w3.org/TR/css-counter-styles-3/#predefined-counter-styles).
