# CSS Multi-column Layout implementation notes

## Scope

Athena implements definite-height multi-column containers with non-fragmented block children. Supported properties are `column-count`, `column-width`, `column-gap`, `column-fill: auto`, `column-span: all`, and `columns` shorthand. A container supports at most 16 declared columns.

Track width derives from the available inline size and gap. When both width and count are specified, the used track is the larger of the specified width and the track available to that count. Children advance to the next column when their definite-height row overflows. A spanner spans the container, redistributes the bounded pre-spanner row over available columns, and resets subsequent flow to the first column.

Balanced fill, fragmentation of an individual child, column rules, overflow columns, all intrinsic/auto-height cases, and complete [Multi-column Layout 1](https://www.w3.org/TR/css-multicol-1/) are not claimed in this stage.

## Balanced auto-height profile

Case `001310_css3_multicol_balance` adds two-column balancing for at most 16 direct, non-fragmented children. `break-inside: avoid` is explicit. Before closing the container, Athena evaluates contiguous source-order partitions and selects the split minimizing the maximum column height. It then rewrites child coordinates and assigned column records before painting.

This produces a 120px/80px partition for heights 20/40/60/80 and a 50px/50px partition for heights 50/20/30. Container auto height is the taller column. General N-column balancing, fragmentation, and arbitrary nested content remain outside this bounded profile.

## Column-rule profile

Case `001311_css3_multicol_rules` adds feature 121 and section 165 with 28-byte paint records. `column-rule`, `column-rule-width`, `column-rule-style`, and `column-rule-color` support thin/medium/thick and numeric widths, `none/hidden/solid`, and CSS3 colors. Shorthand tokens are interned before canonical remapping.

Solid rules are centered in each gap, clamped to its width, and emitted after content in the existing batch pipeline. Definite and balanced container heights are computed before creating records. Paint validation accepts a solid rectangle only when its owner, geometry, color, style, and active flags match section 165. Non-solid styles and spanner rule segmentation remain subsequent work.

## Binary and API model

Default-on feature 120 and `ATHENA_MULTICOL1_ENABLED` use the extension bitmap independently of other CSS modules. A manifest enables it with `multicol1` under `css-profile css3`.

Optional section 163 stores 16-byte `athena_multicol_t` records with count, Q4 width/gap, fill, and active/default flags. Section 164 stores 8-byte `athena_multicol_item_t` records with assigned column and span flags. `athena_multicol_at()`, binary `athena_multicol()`, `athena_multicol_item_at()`, and `athena_multicol_item()` expose validated lookups. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`.

Column assignment and spanner redistribution happen offline during layout. Matched binary loading takes two sequential reads and performs no parsing, allocation, DOM rebuild, or relayout.

## Executable evidence

Case `001309_css3_multicol` has three containers and fifteen item records. The package is **9,664 bytes**, has 31 sections, and emits 18 commands/batches/draw calls. Brave **159.1.101.68**, 640×480, DPR 1 confirms all computed values and DOMRects. Reference and D3D11 match the PNG with **0 differing pixels / 307,200**.

Invalid profile/duplicate manifests and invalid CSS values are tested. Repeated, reversed-source-order, and CRLF bakes are byte-identical.

Run:

```bat
py -3 tools/multicol_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_multicol_smoke.exe --disabled-smoke build/vs26/Debug/athena_multicol_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_multicol_d3d11_smoke.exe --check
```

Refresh the browser oracle after reviewing an input or environment change:

```bat
py -3 tools/multicol_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
