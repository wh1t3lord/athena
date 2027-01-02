# 001312 — Historical Regions declarations

## What is tested

This case verifies computed `flow-into: content`, `flow-from: content`, and `region-overflow: break` records. It also records that Brave does not support these historical Regions properties: all three `CSS.supports` checks are false.

Feature 122 and optional section 166 store 12-byte flow records with canonical name IDs, declaration kind, and overflow flags. C99 indexed and binary `(node, kind)` lookups validate property/declaration consistency. These records do not imply region reflow or region-chain layout.

## Inputs

- [`regions.html`](input/regions.html), [`regions.css`](input/regions.css), and [`regions.athbake`](input/regions.athbake) — independent flow-into, flow-from, and region-overflow elements.
- [`browser-regions.json`](golden/browser-regions.json) and [`browser-regions.png`](golden/browser-regions.png) — real Brave support metadata and pixels at 640×480/DPR 1.
- [`regions-v1.athb`](golden/regions-v1.athb), [`regions-v1.rgba`](golden/regions-v1.rgba), [`athena-regions.json`](golden/athena-regions.json), [`regions-v1.json`](golden/regions-v1.json), and [`regions-manifest.txt`](golden/regions-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake), [`duplicate.athbake`](input/duplicate.athbake), and [`invalid-value.css`](input/invalid-value.css) — rejected profiles and invalid declarations.

## Expected behavior

The package has **3,904 bytes**, 30 sections, three records, and FNV-1a `0xBFC2ED50`. Loading takes two sequential reads. It emits three commands/batches/draw calls.

The first two records contain canonical `content` name IDs; the overflow record has no name and carries `ATHENA_REGION_FLOW_BREAK`. Browser metadata reports `undefined` computed properties and `false` support flags. Reference and D3D11 pixels match the browser with **0 differing pixels / 307,200**, while no region-chain behavior is claimed.

## Pass criteria

- Flow names, declaration kinds, and overflow flags match the source grammar.
- Historical browser support status is reported explicitly rather than inferred from pixel equality.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed records are rejected.
- Invalid values produce no records; repeated, reversed-source-order, and CRLF bakes are byte-identical.

## Run

```bat
py -3 tools/regions_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_regions_smoke.exe --disabled-smoke build/vs26/Debug/athena_regions_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_regions_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_regions" --output-on-failure
```

Region-chain construction, content reflow, and complete historical Regions 3 remain pending. See [`docs/css-regions.md`](../../../docs/css-regions.md).
