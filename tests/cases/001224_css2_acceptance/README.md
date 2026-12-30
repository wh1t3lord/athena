# 001224 — CSS2.0 acceptance

## What is tested

This case links **104 CSS2.0 properties and 11 behavior records** to executable evidence. It also tests the two remaining behavior gaps: four-side page margins and combined float clearance with positioned stacking.

Shared CSS1 box/background/font/text cases are reused only after a CSS2.0 behavior audit. CSS2-specific modules retain their own focused evidence. The aggregate validator rejects missing links and verifies the new behavior without duplicating those cases.

## Inputs

- [`float-position.html`](input/float-position.html) — relative floats, a static clear, an absolute sibling, and an absolute child.
- [`float-position.css`](input/float-position.css) — float directions, clear:both, z-index values 1–4, and containing blocks.
- [`float-position.athbake`](input/float-position.athbake) — selectors, cascade origins, positioning, and sizing features used by the fixture.
- [`float-position-v1.athb`](golden/float-position-v1.athb) — 4,928-byte package with 28 sections and FNV-1a `0x4747FDA0`.
- [`browser-float-position.json`](golden/browser-float-position.json) and [`browser-float-position.png`](golden/browser-float-position.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, `fromSurface=true`.
- [`float-position-v1.rgba`](golden/float-position-v1.rgba) — independent RGBA with FNV-1a `0xA7001791`.
- [`float-position-v1.json`](golden/float-position-v1.json) and [`float-position-manifest.txt`](golden/float-position-manifest.txt) — aggregate 104/11 links and rendering evidence.
- [`../001222_css2_pages/input/margins.css`](../001222_css2_pages/input/margins.css) — separate page-margin fixture checked by the aggregate validator.

Normative references are CSS2 [`float`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visuren.html#floats), [`clear`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visuren.html#flow-control), [`z-index`](https://www.w3.org/TR/1998/REC-CSS2-19980512/visuren.html#z-index), and [`@page` margins](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#page-margins).

## Expected behavior

`clear: both` is static and has no stacking record. Paint order is `clear → float-left → float-right → absolute → left-child`, while the absolute child keeps the left float as stacking parent. Geometry matches the specified containing blocks exactly. Two sequential reads expose the precomputed records without reparsing or DOM construction.

All 104 properties and 11 behaviors have linked evidence. The float fixture matches **24 geometry components** and **24 computed position/float/clear/z-index values** in Brave. The margin fixture verifies nine X/Y/width checks and base/pseudo context merging. Raster comparison reports **395 different pixels** and does not claim identical typography or nested stacking behavior.

## Pass criteria

- All 104/11 links exist and point to executable evidence.
- All six rectangles, four positioned stacking records, and the child parent match expected values; static clear has no stacking record.
- All ten paint commands follow the expected z-order and produce ten draw calls.
- Repeated bakes are byte-identical; the runtime position switch rejects and then accepts the package.
- Margin geometry, C99 two-read loading, preorder, Brave geometry/computed values, and reference RGBA reproduce exactly as documented.
- `tools/css2_acceptance_evidence.py --bake <athena_bake> --smoke <athena_css2_acceptance_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_acceptance_smoke -j 4
py -3 tools/css2_acceptance_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_acceptance_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_acceptance_(smoke|corpus)$' --output-on-failure
```
