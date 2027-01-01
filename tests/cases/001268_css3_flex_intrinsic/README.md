# 001268 — CSS Flexible Box Level 1 intrinsic sizing

## What is tested

This case covers text-free intrinsic sizing for flex items and containers: empty and nested `auto` dimensions, inline and absolutely positioned shrink-to-fit, row/column auto containers, wrapping, content-box and border-box basis, border, padding, margins, and min/max clamps. The normative reference is [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/), including [flex base size](https://www.w3.org/TR/css-flexbox-1/#flex-base-size) and [intrinsic sizing](https://www.w3.org/TR/css-flexbox-1/#intrinsic-sizes).

Feature 110 and sections 117/118 retain their established layouts and independent compile/runtime switches. No new feature ID, property ID, or binary record type is introduced. The case verifies computed behavior through C99 item lookup and exact layout rectangles.

## Inputs

- [`intrinsic.html`](input/intrinsic.html), [`intrinsic.css`](input/intrinsic.css), and [`intrinsic.athbake`](input/intrinsic.athbake) — 11 flex containers and 24 item rectangles with no visible text.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate directives.
- [`intrinsic-v1.athb`](golden/intrinsic-v1.athb) and [`intrinsic-v1.rgba`](golden/intrinsic-v1.rgba) — deterministic package and reference output.
- [`browser-intrinsic.json`](golden/browser-intrinsic.json) and [`browser-intrinsic.png`](golden/browser-intrinsic.png) — real Brave 159.1.101.68 capture at 640×480, DPR 1, using surface capture.
- [`intrinsic-v1.json`](golden/intrinsic-v1.json) and [`intrinsic-manifest.txt`](golden/intrinsic-manifest.txt) — executable inventory, identities, scope, and comparison results.

## Expected behavior

The package has **22,400 bytes**, 34 sections, 11 container records, 24 item records, and FNV-1a `0x1DE087FE`. Reference RGBA FNV-1a is `0x9139CE75`; loading performs two sequential reads.

Empty auto items have zero main size and stretch in the cross axis. Nested auto items derive content dimensions from linear child boxes. Inline/absolute shrink-to-fit uses the main-axis sum, while auto cross size uses actual flex-line cross sizes. Column auto height uses line main sizes. Text-containing subtrees retain the existing text layout fallback; whitespace-only records with no glyphs do not force that fallback.

Content-box basis adds padding and border once. Border-box basis keeps its specified outer size. Container content origin uses one border side, while inner and outer dimensions include both sides. Nested auto block height is 45px, max freezing from the previous case remains 80/220, and total-violation freezing remains 60/120/120.

Brave confirms all **23 named DOMRects** and **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA and statistics are byte-identical. Repeated bakes, reversed source order, and CRLF inputs are deterministic; two invalid manifests are rejected.

## Pass criteria

- All 11 container and 24 item geometries match the executable expectations.
- Content-box and border-box basis, border origin, auto shrink-to-fit, and nested auto height match Brave exactly.
- Repeated/reversed/CRLF evidence reproduces with zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_intrinsic_smoke athena_css3_flex_intrinsic_d3d11_smoke --parallel 8
py -3 tools/flexbox1_intrinsic_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_intrinsic_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_intrinsic_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_intrinsic" --output-on-failure
```

Intrinsic text shaping, general writing-mode/RTL flex layout, complete Flexbox Level 1, full WPT, and browser-identical rendering remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
