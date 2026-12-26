# Athena feature registry

## Scope and evidence

The registry covers the declared HTML/XHTML, CSS, and RML/RCSS profiles at feature granularity. It contains **1,094 generated feature cases** and **2,205 baseline mappings**, plus focused evidence mappings. Including infrastructure and earlier tests, the project has **1,157 numbered cases**.

The current inventory contains:

- 745 CSS property records representing 440 unique properties across the pinned profiles;
- 950 HTML element records representing 144 unique elements across HTML 1.0–5.3, XHTML, and the WHATWG oracle;
- 112 RCSS properties and 23 RML elements;
- 363 additional token, selector, unit, media, descriptor, DOM, and RML behavior cases, plus 12 RML module behavior cases.

`IMPLEMENTING` records an open behavioral requirement. `N/A` requires a machine-readable reason and normative reference. `PASS` requires real executable or measured evidence. Registry metadata validation does not turn any of these statuses into full feature conformance.

## Stable numbered cases

Generated cases use IDs `000062` through `001155`. `001156_feature_registry` is the standalone C99 runner case. Earlier IDs and all focused visual cases remain unchanged. Case IDs are append-only: a generator rerun preserves every existing key, numeric ID, and directory, and fails if a feature disappears without an explicit retirement policy.

Each generated folder contains:

```text
tests/cases/NNNNNN_slug/
├── README.md
├── case.txt
└── input/
    ├── index.html
    └── site.css
```

`case.txt` stores schema version, stable identity, family, feature, status, reason, expected behavior, normative HTTPS reference, profile IDs, relative input paths, and FNV-1a input hashes. Optional `evidence_case` identifies a sibling numbered case and `evidence` selects a validated file within it, allowing shared measured evidence without duplicated goldens or parent traversal. README files describe expected behavior, profile revisions, grammar metadata, environment, pass criteria, and run commands in English. A profile-specific `PASS`, such as HTML 1.0, does not complete other profiles linked to the same element case.

## Normative sources

[`tests/standards/references.txt`](../tests/standards/references.txt) pins `w3c/csswg-drafts`, WHATWG HTML, WPT, RmlUi, and RmlUiDoc revisions. The RmlUiDoc source is `c5910cceeeacd008cae70ff9290dc8cc38b13f28`.

The extractor corrected two historical publication URLs: CSS1 uses `REC-CSS1-20080411`, and CSS2.1 uses `REC-CSS2-20110607`. Sources include Bikeshed `propdef` blocks, historical HTML property tables and indexes, DTD element groups, HTML single-page element definitions, and RML/RCSS Markdown indexes. Placeholder and superseded modules have explicit status rather than fabricated properties.

`tests/standards/inventory.json` is the reviewed machine-readable source inventory. Cached source files live under `build/spec-sources`; each has a `.url` sidecar recording its exact origin so offline regeneration cannot assign content to the wrong candidate URL. Reviewed counts and the behavior-only module whitelist are regression guards.

## Deterministic generation

```sh
python3 tools/spec_inventory.py --output tests/standards/inventory.json
python3 tools/spec_inventory.py --output tests/standards/inventory.json --offline
python3 tools/generate_feature_registry.py --check
```

Network access is required only when refreshing source caches. `--offline` reuses cached content and recorded source URLs. Generator `--check` compares every generated file without modifying the repository. A clean tree produces zero changed files.

`tools/spec_inventory.py` extracts normative records. `tools/behavior_inventory.py` defines behavior-only features with their specification anchors. `tools/generate_feature_registry.py` creates the case files, `feature-cases.txt`, baseline coverage entries, manifest rows, and CTest invocations. `tools/check_manifests.py` independently cross-checks every source mapping and invokes the generator check.

## Bounded C99 runner

```sh
athena_feature_registry_smoke --self-test
athena_feature_registry_smoke --all tests standards/feature-cases.txt
athena_feature_registry_smoke --case tests/cases/000544_css_color
```

The standalone runner uses bounded stack buffers and C99 file I/O, with no STL strings, dynamic containers, or mutable globals. It verifies identities, required fields, statuses, references, input paths and hashes, required README sections, and evidence required for `PASS`. Inputs are capped at 65,535 bytes and manifest lines at 4,095 bytes. `FAIL` records and `PASS` records without evidence are rejected.

The current aggregate result is **1,094 cases: 1,065 `IMPLEMENTING`, 25 `N/A`, and four HTML 1.0 document-behavior cases with evidence-backed `PASS`**. Forty-four HTML 1.0 element-profile coverage rows link to the same historical spec golden; later profiles retain their independent status. Existing focused evidence cases retain their own real renderer, browser, or specification results.

## Application and build integration

`athena_conformance --root . --list` prints the complete ordered manifest. `--case ID` opens the appropriate view: real Athena/Brave/diff rendering for `000047`–`000058`, and a clearly labeled metadata/input view for other cases. Left/Right and 350/90 ms held-key repeat traverse all 1,157 cases. The smoke run creates real Win32 windows for `000047`, `000051`, and `000062`, including the metadata view, and closes them automatically.

CMake registers one CTest per feature case plus aggregate and parser self-tests. Offline solutions contain one standalone `athena_feature_registry_smoke` project; their native runners execute the parser self-test and aggregate registry traversal. VS2013/2017 solutions contain 51 projects and VS2019/2022/2026 contain 79.

The full VS2022 Debug run currently passes **1,177/1,177 tests**. Full HTML/CSS/RML behavioral implementation continues in the profile-specific stages of `TASKS.md`.
