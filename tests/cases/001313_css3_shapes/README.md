# 001313 — CSS Shapes inline exclusions

## What is tested

This case verifies `shape-outside: inset(0 10px 0 0)`, `shape-margin: 10px`, `shape-image-threshold: 0.25`, and the historical `shape` declaration. Three independent wrappers distinguish an ordinary float, an inset-plus-margin float, and an inset-only float. Their following atomic inline-block rectangles start at x=60, x=240, and x=390.

Feature 123 and optional section 167 store five 22-byte records with Q4 insets/margin, Q8 threshold, declaration kind, and bit flags. Historical shape insets are stored independently of the active `shape-outside` state. This stage executes horizontal atomic-inline exclusions; text line shaping, image-alpha threshold rasterization, other shape functions, and complete Shapes/Exclusions are outside its declared profile.

## Inputs

- [`shapes.html`](input/shapes.html), [`shapes.css`](input/shapes.css), and [`shapes.athbake`](input/shapes.athbake) — three float/inline-block fixtures.
- [`browser-shapes.json`](golden/browser-shapes.json) and [`browser-shapes.png`](golden/browser-shapes.png) — real Brave computed values, DOMRects, support metadata, and pixels at 640×480/DPR 1.
- [`shapes-v1.athb`](golden/shapes-v1.athb), [`shapes-v1.rgba`](golden/shapes-v1.rgba), [`athena-shapes.json`](golden/athena-shapes.json), [`shapes-v1.json`](golden/shapes-v1.json), and [`shapes-manifest.txt`](golden/shapes-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake), [`duplicate.athbake`](input/duplicate.athbake), and [`invalid-value.css`](input/invalid-value.css) — rejected profiles and invalid declarations.

## Expected behavior

The package has **5,952 bytes**, 30 sections, five records, and FNV-1a `0x6C5FA134`. Loading takes two sequential reads. It emits six commands/batches/draw calls.

For atomic inline-block layout, the right inset moves the exclusion edge ten pixels left. Shape margin restores that inset reduction up to the ordinary float boundary. Brave confirms the three DOMRects and the modern computed properties; `CSS.supports('shape', 'inset(0)')` is false. Reference and D3D11 pixels match the browser with **0 differing pixels / 307,200**.

## Pass criteria

- Indexed and binary `(node, kind)` C99 lookups return the expected insets, margin, threshold, kinds, and flags.
- The inset-only x=390 case differs from the ordinary x=60 case by the same local float geometry; inset plus margin gives x=240 in its own wrapper.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed reserved data is rejected.
- Invalid values produce no records; repeated, reversed-source-order, and CRLF bakes are byte-identical.

## Run

```bat
py -3 tools/shapes_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_shapes_smoke.exe --disabled-smoke build/vs26/Debug/athena_shapes_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_shapes_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_shapes" --output-on-failure
```

See [`docs/css-shapes.md`](../../../docs/css-shapes.md) for the binary contract and exact support boundary.
