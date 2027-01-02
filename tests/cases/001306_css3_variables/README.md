# 001306 — CSS Custom Properties Level 1 bounded cascade

## What is tested

This case verifies case-sensitive custom-property names, inheritance, `initial`, `inherit`, `unset`, `!important`, inline declarations, direct and nested whole-value `var()` substitution, missing-name fallbacks, cycle detection, and invalid-at-computed-value-time behavior. Consumers are `color`, `background-color`, `width`, and `height`.

Feature 117 and optional sections 158–159 store 12-byte computed custom-property and resolved-usage records. `athena_variable_parse()` parses a whole-value expression without allocation. C99 indexed/node/name lookups validate the complete binary records and require no CSS parsing.

## Inputs

- [`variables.html`](input/variables.html), [`variables.css`](input/variables.css), and [`variables.athbake`](input/variables.athbake) — 15 elements and 17 variable consumers.
- [`browser-variables.json`](golden/browser-variables.json) and [`browser-variables.png`](golden/browser-variables.png) — real Brave computed values and pixels at 640×480/DPR 1.
- [`variables-v1.athb`](golden/variables-v1.athb), [`variables-v1.rgba`](golden/variables-v1.rgba), [`athena-variables.json`](golden/athena-variables.json), [`variables-v1.json`](golden/variables-v1.json), and [`variables-manifest.txt`](golden/variables-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake), [`duplicate.athbake`](input/duplicate.athbake), and [`overflow.athbake`](input/overflow.athbake) — rejected manifests.

## Expected behavior

The package contains 29 computed custom-property records and 17 resolved uses. Loading takes two sequential reads. Fourteen visible solid commands/batches/draw calls are emitted; the missing-variable background is transparent. The `length` box is 48×32 and the fallback-sized box is 64×24.

All computed colors and dimensions match Brave. Reference and D3D11 pixels match Brave with **0 differing pixels / 307,200**. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed records and three invalid manifests are rejected. Repeated, reversed-source-order, and CRLF bakes are byte-identical.

## Pass criteria

- Custom values are computed before consumers, including both members of a dependency cycle.
- Every usage stores its original declaration index and resolved string ID.
- Every computed browser color/dimension and every output pixel matches the same fixture.
- Binary lookup validates node/name ordering, declarations, flags, reserved fields, and string IDs.

## Run

```bat
py -3 tools/variables1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_variables_smoke.exe --disabled-smoke build/vs26/Debug/athena_variables_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_variables_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_variables" --output-on-failure
```

This is a bounded whole-value implementation: at most four distinct custom properties per element and eight followed references. Token-stream interpolation inside a larger value, animation of custom properties, arbitrary property substitution, and complete CSS Variables 1 are subsequent work. See [`docs/css-variables-1.md`](../../../docs/css-variables-1.md).
