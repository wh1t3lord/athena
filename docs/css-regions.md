# Historical CSS Regions implementation notes

## Scope

Athena parses and serializes `flow-into`, `flow-from`, and `region-overflow: auto|break`. Flow names use canonical string IDs; `none` uses `ATHENA_INVALID_ID16`. `initial`, `inherit`, and `unset` use the existing non-inherited model.

This stage implements computed declarations only. It does not construct region chains, move content, or claim complete [historical Regions 3](https://www.w3.org/TR/2012/WD-css3-regions-20120823/).

## Binary and API model

Default-on feature 122 and `ATHENA_REGIONS3_ENABLED` use the extension bitmap independently of other CSS modules. A manifest enables it with `regions3` under `css-profile css3`.

Optional section 166 stores 12-byte `athena_region_flow_t` records ordered by `(node, kind)`: declaration, optional flow-name string ID, kind (`flow-into`, `flow-from`, or `region-overflow`), and break flags. `athena_region_flow_at()` and binary `athena_region_flow()` validate these records. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`.

## Executable evidence

Case `001312_css3_regions` has three independent declarations. The package is **3,904 bytes**, has 30 sections and FNV-1a `0xEDF4B791`, and emits three commands/batches/draw calls. Repeated, reversed-source-order, and CRLF bakes are byte-identical; invalid declarations produce no records.

Brave **159.1.101.68** reports `false` for all three `CSS.supports` checks and `undefined` computed properties. The pixel comparison is therefore a no-reflow baseline, not proof of region-chain support. Reference and D3D11 match it with **0 differing pixels / 307,200**.

Run:

```bat
py -3 tools/regions_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_regions_smoke.exe --disabled-smoke build/vs26/Debug/athena_regions_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_regions_d3d11_smoke.exe --check
```

Refresh the browser support oracle after reviewing an input or environment change:

```bat
py -3 tools/regions_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
