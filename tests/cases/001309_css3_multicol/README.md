# 001309 — Definite-height CSS Multi-column Layout

## What is tested

This case verifies `column-count`, `column-width`, `column-gap`, `column-fill: auto`, `column-span: all`, and `columns` shorthand for definite-height containers with non-fragmented block children. It checks track sizing, column assignment, spanner redistribution, and subsequent flow.

Feature 120 and optional sections 163–164 store 16-byte container and 8-byte item records. C99 indexed and binary node lookups validate computed parameters, parent relationships, assigned columns, and span flags without runtime relayout.

## Inputs

- [`multicol.html`](input/multicol.html), [`multicol.css`](input/multicol.css), and [`multicol.athbake`](input/multicol.athbake) — three containers and fifteen children.
- [`browser-multicol.json`](golden/browser-multicol.json) and [`browser-multicol.png`](golden/browser-multicol.png) — real Brave computed values, DOMRects, and pixels at 640×480/DPR 1.
- [`multicol-v1.athb`](golden/multicol-v1.athb), [`multicol-v1.rgba`](golden/multicol-v1.rgba), [`athena-multicol.json`](golden/athena-multicol.json), [`multicol-v1.json`](golden/multicol-v1.json), and [`multicol-manifest.txt`](golden/multicol-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake), [`duplicate.athbake`](input/duplicate.athbake), and [`invalid-value.css`](input/invalid-value.css) — rejected profiles and invalid declarations.

## Expected behavior

The package has **9,664 bytes**, 31 sections, three containers, and fifteen items. Loading takes two sequential reads. It emits 18 commands, 18 batches, and 18 draw calls.

The first container produces three 100px tracks with 10px gaps. The shorthand container produces two used 155px tracks from `100px 2` and the available width. The spanner spans all columns, pre-spanner children redistribute across the two tracks, and subsequent children resume in the first column. All fifteen DOMRects match Brave; reference and D3D11 pixels match with **0 differing pixels / 307,200**.

## Pass criteria

- Container and item records preserve canonical declarations, column indices, and span flags.
- Track widths, parent/child relationships, and all DOMRects match the browser.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed records are rejected.
- Invalid values produce no records; repeated, reversed-source-order, and CRLF bakes are byte-identical.

## Run

```bat
py -3 tools/multicol_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_multicol_smoke.exe --disabled-smoke build/vs26/Debug/athena_multicol_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_multicol_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_multicol" --output-on-failure
```

Balanced fill, fragmentation of individual children, column rules, overflow columns, and complete Multi-column Layout 1 are subsequent work. See [`docs/css-multicol.md`](../../../docs/css-multicol.md).
