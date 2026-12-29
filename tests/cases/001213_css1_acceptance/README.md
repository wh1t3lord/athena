# 001213 — CSS1 profile acceptance inventory

## What is tested

This case closes the CSS1 acceptance inventory without duplicating the 23 focused behavioral runs. It verifies that all 53 normative CSS1 properties and six behavior-only requirements have profile-specific `PASS` mappings to executable evidence. It also validates 23 focused evidence documents, their zero unexpected differences, deterministic repeated bakes, physical preorder checks, and reproducible registry generation.

The aggregate contains 59 linked registry mappings and 55 focused CSS1 coverage mappings. Eight per-side border color/style longhands exercised by cases `001204` and `001205` are attributed to CSS Backgrounds 3, because they are not part of the pinned 53-property CSS1 inventory. Their evidence remains available as later-profile regression coverage.

## Inputs

- [`inventory.json`](../../standards/inventory.json) — pinned CSS1 property inventory and normative anchors.
- [`feature-cases.txt`](../../standards/feature-cases.txt) — stable registry identities and statuses.
- [`coverage.txt`](../../standards/coverage.txt) — per-profile evidence links and later-profile attribution.
- Cases `001190` through `001212` — 23 focused executable/browser evidence sets.
- [`acceptance-v1.json`](golden/acceptance-v1.json) — complete property/behavior names, registry links, evidence identities, and validation scope.
- [`acceptance-manifest.txt`](golden/acceptance-manifest.txt) — deterministic aggregate counts and evidence FNV-1a.

The normative reference is [CSS1, revised 11 April 2008](https://www.w3.org/TR/2008/REC-CSS1-20080411/). Browser comparisons in the focused cases use Brave Browser 159.1.101.68 with their documented viewports, DPR 1, metrics, and tolerances.

## Expected behavior

Every CSS1 registry case contains `evidence_case` and `evidence` fields that resolve to its focused golden. Each CSS1 baseline coverage row has `PASS` and a `SPEC_GOLDEN` link to the same file. Behavior-only registry cases `000062` through `000067` have overall `PASS`; multi-profile property cases keep overall `IMPLEMENTING` until their other CSS revisions receive evidence.

Each focused JSON has schema 1, `status=PASS`, zero supported and unexpected browser differences, deterministic repeated bake, and valid physical preorder. Existing documented font-metric, Q4, and raster deltas remain explicit. This acceptance does not claim browser-identical rasterization or conformance for other CSS profiles.

## Pass criteria

- Exactly 53 properties, six behaviors, 59 linked registry mappings, 55 focused CSS1 mappings, and 23 focused cases are present.
- All eight later-profile border longhands have CSS Backgrounds 3 mappings and normative references.
- Golden RGBA files use the repository-wide `binary` attribute, and the C source guard rejects unbraced `CHECK` macro bodies.
- `tools/generate_feature_registry.py --check` reports zero changed files.
- `tools/css1_acceptance_evidence.py --check` reports zero differences and zero changed files.
- The independent smoke, compile-disabled, and corpus tests for cases `001190`–`001212` pass in the normal CTest suite.

## Run

```sh
py -3 tools/css1_acceptance_evidence.py --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_acceptance_corpus$' --output-on-failure
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_' --output-on-failure
```
