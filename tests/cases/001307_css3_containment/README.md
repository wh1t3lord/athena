# 001307 — CSS Containment Levels 1 and 3 bounded behavior

## What is tested

This case verifies `contain: none`, `strict`, `content`, `layout`, `style`, `paint`, `size`, `inline-size`, and `initial`. It checks computed/effective flags, block-formatting behavior after an external float, size-contained auto height, inline-size-contained intrinsic width, absolute containing blocks, and padding-box paint clips.

Feature 118 and optional section 160 store 16-byte records with node/declaration IDs, computed and effective flags, and four Q4 border widths. C99 indexed and binary node lookups validate the complete binary representation.

## Inputs

- [`containment.html`](input/containment.html), [`containment.css`](input/containment.css), and [`containment.athbake`](input/containment.athbake) — nine containment records and eighteen parent/child DOMRects.
- [`browser-containment.json`](golden/browser-containment.json) and [`browser-containment.png`](golden/browser-containment.png) — real Brave computed values, geometry, and pixels at 640×480/DPR 1.
- [`containment-v1.athb`](golden/containment-v1.athb), [`containment-v1.rgba`](golden/containment-v1.rgba), [`athena-containment.json`](golden/athena-containment.json), [`containment-v1.json`](golden/containment-v1.json), and [`containment-manifest.txt`](golden/containment-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests. [`invalid-value.css`](input/invalid-value.css) — duplicate/unknown values ignored without records.

## Expected behavior

The package has **12,352 bytes**, 31 sections, nine containment records, and FNV-1a `0x5083DE29`. Loading takes two sequential reads. It emits 20 commands, 16 batches, 14 clips, and 15 draw calls. RGBA FNV-1a is `0x447C603D`.

The size container is 128×8 including padding; the inline-size container is 0×30; the layout-contained block starts at y=360 after the external float. Paint containment clips the absolutely positioned child to the padding box. All nine computed values and eighteen parent/child DOMRects match Brave. Reference and D3D11 pixels match Brave with **0 differing pixels / 307,200**.

## Pass criteria

- Computed and effective flags match the actual block/inline-block behavior.
- Size containment removes content contribution without suppressing child layout.
- Paint containment clips without being conflated with `overflow:hidden`.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed records are rejected.
- Repeated, reversed-source-order, and CRLF bakes are byte-identical; invalid CSS values produce no containment records.

## Run

```bat
py -3 tools/containment_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_containment_smoke.exe --disabled-smoke build/vs26/Debug/athena_containment_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_containment_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_containment" --output-on-failure
```

This stage covers block/inline-block containment, external-float BFC placement, intrinsic size, and padding-box clipping. Counter/style scoping, general inline-element containment, and complete Contain 1/3 are subsequent work. See [`docs/css-containment.md`](../../../docs/css-containment.md).
