# 001310 — Balanced auto-height Multi-column Layout

## What is tested

This case verifies `column-fill: balance` with two auto-height containers and non-fragmented block children. `break-inside: avoid` makes the non-fragmentation requirement explicit. The first container requires an optimal 120px/80px source-order partition; the second requires a balanced 50px/50px partition.

Feature 120 and optional sections 163–164 store the same versioned container/item records as definite-height Multi-column Layout. Runtime active-record validation accepts balanced auto-height profiles without relayout.

## Inputs

- [`balance.html`](input/balance.html), [`balance.css`](input/balance.css), and [`balance.athbake`](input/balance.athbake) — two containers and seven non-fragmented children.
- [`browser-balance.json`](golden/browser-balance.json) and [`browser-balance.png`](golden/browser-balance.png) — real Brave computed values, DOMRects, and pixels at 640×480/DPR 1.
- [`balance-v1.athb`](golden/balance-v1.athb), [`balance-v1.rgba`](golden/balance-v1.rgba), [`athena-multicol-balance.json`](golden/athena-multicol-balance.json), [`balance-v1.json`](golden/balance-v1.json), and [`balance-manifest.txt`](golden/balance-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake), [`duplicate.athbake`](input/duplicate.athbake), and [`invalid-value.css`](input/invalid-value.css) — rejected profiles and invalid declarations.

## Expected behavior

The package has **6,784 bytes**, 33 sections, two containers, and seven items. Loading takes two sequential reads. It emits nine commands/batches/draw calls.

The first container chooses a contiguous source-order split after the third child, producing 120px and 80px columns. The second chooses a split after the first child, producing two 50px columns. All container and child DOMRects match Brave; reference and D3D11 pixels match with **0 differing pixels / 307,200**.

## Pass criteria

- The two-column partition minimizes the maximum column height while preserving source order.
- Container auto height equals the taller column.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed records are rejected.
- Invalid values produce no records; repeated, reversed-source-order, and CRLF bakes are byte-identical.

## Run

```bat
py -3 tools/multicol_balance_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_multicol_balance_smoke.exe --disabled-smoke build/vs26/Debug/athena_multicol_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_multicol_balance_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_multicol_balance" --output-on-failure
```

This profile is bounded to two columns and at most 16 non-fragmented direct children. General N-column balancing, child fragmentation, column rules, and complete Multi-column Layout 1 are subsequent work. See [`docs/css-multicol.md`](../../../docs/css-multicol.md).
