# 001014 — tt

## What is tested

Parse and construct the element with profile-specific content models, attributes, defaults and DOM behavior.

Registry key: `001014_html_tt`. Profiles: **HTML_1_0, HTML_2_0, HTML_3_2, HTML_4_01, XHTML_1_0, XHTML_1_1, WHATWG_HTML_ORACLE**. Status: **IMPLEMENTING**.

The numbered case covers the complete feature behavior across its linked revisions. Existing focused cases cover individual evidence slices and are not duplicated here.

## Expected behavior

- **HTML_1_0 (1.0 draft)** — [normative definition](https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt).
- **HTML_2_0 (2.0)** — [normative definition](https://www.rfc-editor.org/rfc/rfc1866).
- **HTML_3_2 (3.2)** — [normative definition](https://www.w3.org/TR/REC-html32).
- **HTML_4_01 (4.01)** — [normative definition](https://www.w3.org/TR/1999/REC-html401-19991224).
- **XHTML_1_0 (1.0 Second Edition)** — [normative definition](https://www.w3.org/TR/2002/REC-xhtml1-20020801).
- **XHTML_1_1 (1.1 Second Edition)** — [normative definition](https://www.w3.org/TR/2010/REC-xhtml11-20101123).
- **WHATWG_HTML_ORACLE (Living Standard commit da2035843288f2058aadf19d7b9bba80e7bc2502)** — [normative definition](https://html.spec.whatwg.org/#the-tt-element).

The implementation must satisfy every linked content model, grammar rule, inheritance rule, error case and rendering requirement. Generic `inherit` in the probe is a registration input, not evidence of full support.

## Pass criteria

A conformance `PASS` requires executable coverage of the linked behavior and applicable reference output. Visual cases use pinned Brave, RmlUi, WPT, or specification goldens with explicit environment and tolerances. Registry metadata validation alone is not a conformance pass.

HTML 1.0 has profile-specific `PASS` [executable and spec-derived evidence](../001157_html10_draft/golden/html10-v1.json). The pinned historical package and RGBA8 output are in `001157_html10_draft/golden`.
The overall case remains `IMPLEMENTING` because its other linked HTML profiles still require behavioral evidence.

`case.txt` binds the stable case ID, status, profile list and input hashes. Changing the inputs requires regenerating the registry and adding real behavioral evidence before changing the status to `PASS`.

## Run

```sh
athena_feature_registry_smoke --case tests/cases/001014_html_tt
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Primary reference: [https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt](https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt).
