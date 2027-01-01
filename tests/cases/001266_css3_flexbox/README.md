# 001266 — CSS Flexible Box Level 1 containers

## What is tested

This case covers `display:flex` and `inline-flex`, all four `flex-direction` values, `nowrap`/`wrap`/`wrap-reverse`, six `justify-content` values, five `align-items` values, seven `align-content` values, `normal`, `inherit`, `initial`, `unset`, source-order/important cascade, and invalid-value rejection.

The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/), sections [flex containers](https://www.w3.org/TR/css-flexbox-1/#flex-containers), [flow direction and wrapping](https://www.w3.org/TR/css-flexbox-1/#flex-direction-property), [main-axis alignment](https://www.w3.org/TR/css-flexbox-1/#justify-content-property), and [cross-axis alignment](https://www.w3.org/TR/css-flexbox-1/#align-items-property). The registry uses the repository-pinned CSSWG revision.

Feature 110 and `ATHENA_FLEXBOX1_ENABLED` default to enabled. Runtime selection is independent. Section 117 contains sorted 12-byte `athena_css3_flex_container_t` records. Indexed and node lookup validate display, values, flags, declaration references, and ordering without allocation. Compile-off APIs return `NOT_COMPILED`; runtime-off lookup returns `UNSUPPORTED_FEATURE`.

## Inputs

- [`core.html`](input/core.html), [`core.css`](input/core.css), and [`core.athbake`](input/core.athbake) — 34 containers covering every implemented value and cascade rule.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), and [`pixel.athbake`](input/pixel.athbake) — 15 definite containers and 45 empty block items with no visible text.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected CSS2.1 and duplicate Flexbox directives.
- [`core-v1.athb`](golden/core-v1.athb), [`pixel-v1.athb`](golden/pixel-v1.athb), and [`pixel-v1.rgba`](golden/pixel-v1.rgba) — deterministic packages and reference output.
- [`browser-core.json`](golden/browser-core.json), [`browser-pixel.json`](golden/browser-pixel.json), and their PNG files — real Brave 159.1.101.68 captures at 640×480, DPR 1, using surface capture.
- [`core-v1.json`](golden/core-v1.json) and [`core-manifest.txt`](golden/core-manifest.txt) — executable inventory, identities, scope, and comparison results.

## Expected behavior

The core package has **35,520 bytes**, 32 sections, 34 records, and FNV-1a `0xF34689DD`. The pixel package has **24,192 bytes**, 32 sections, 15 records, 45 commands/batches/draw calls, and FNV-1a `0xBAB95CAA`. Reference RGBA FNV-1a is `0x272DD595`. Both packages load with two sequential reads.

The bounded layout profile uses definite container dimensions and existing item main sizes. It forms flex lines iteratively, handles row/column reverse directions, distributes free main/cross space, applies cross alignment, and stretches only automatic cross sizes. Empty-block baseline fallback and first-run baseline inputs are supported by the bounded algorithm; the pixel fixture verifies empty-block baselines. Nested containers are processed in reverse preorder and subtree boxes/text/glyphs move through existing linear ranges.

Solid flex-item rectangle edges are snapped to the nearest device-pixel boundary during reference and D3D11 rendering, after zoom and without changing serialized CSS float geometry. This removes fractional-edge differences while preserving package validation.

Brave confirms all **34 core computed profiles** and **15 pixel computed profiles**. Chromium `normal`, `flow-start`, and `flow-end` are normalized to their effective Flexbox values for comparison. The pixel result is **0 differing pixels / 307,200**. D3D11 WARP/reference RGBA is byte-identical.

Repeated bakes, reversed source order, and CRLF inputs are byte-identical. Invalid manifests are rejected. Malformed properties, mutually exclusive CSS-wide flags, declaration references, and record ordering return `UNSUPPORTED_FORMAT`. The line-item counter uses the same 16-bit index width as preorder nodes.

## Pass criteria

- All 34 records match their values, display modes, CSS-wide flags, and declarations.
- All 45 item rectangles match executable geometry, and the reference image exactly matches the real Brave capture.
- D3D11/reference RGBA and render statistics match.
- Compile/runtime switches, deterministic evidence, negative manifests, and two-read loading pass.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flexbox_smoke athena_css3_flexbox_disabled_smoke athena_css3_flexbox_pixel_smoke athena_css3_flexbox_d3d11_smoke --parallel 8
py -3 tools/flexbox1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flexbox_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_flexbox_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_flexbox_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flexbox_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flexbox" --output-on-failure
```

Flex grow/shrink/basis, `order`, `align-self`, flex shorthands, intrinsic automatic container sizing, min/max flex resolution, full margin/border/padding interaction, general writing-mode/RTL flex layout, complete Flexbox Level 1, full WPT, and browser-identical rendering are outside this stage. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md) for the supported profile and subsequent work.
