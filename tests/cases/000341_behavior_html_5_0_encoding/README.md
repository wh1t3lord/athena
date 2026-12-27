# 000341 — encoding

## What is tested

Decode and validate the profile's text encoding.

Registry key: `000341_behavior_html_5_0_encoding`. Profiles: **HTML_5_0**. Status: **PASS**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

Decode and validate the profile's text encoding. Follow the normative grammar, state transitions, error handling and boundary conditions in the linked specification.

Reference: [https://www.w3.org/TR/2014/REC-html5-20141028/#encoding](https://www.w3.org/TR/2014/REC-html5-20141028/#encoding).

Probe input:

```css
<meta charset='utf-8'><p>Athena</p>
```

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

HTML 5.0 tokenization/tree construction has `PASS` [executable and browser DOM evidence](../001169_html50_parser/golden/html50-v1.json). The four pinned profiles and RGBA8 outputs are in `001169_html50_parser/golden`.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/000341_behavior_html_5_0_encoding
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/TR/2014/REC-html5-20141028/#encoding](https://www.w3.org/TR/2014/REC-html5-20141028/#encoding).
