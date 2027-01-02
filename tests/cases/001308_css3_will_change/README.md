# 001308 — CSS Will Change Level 1 computed hints

## What is tested

This case verifies `will-change: auto`, `transform`, `opacity`, `scroll-position`, `contents`, comma-separated property lists, custom identifiers, `initial`, and `inherit`. It also checks required stacking-context flags for `transform` and `opacity` without allocating compositor layers.

Feature 119 and optional sections 161–162 store 12-byte summary records and 4-byte property-name records. C99 indexed and binary node lookups validate complete records and string IDs without creating layers or render resources.

## Inputs

- [`will-change.html`](input/will-change.html), [`will-change.css`](input/will-change.css), and [`will-change.athbake`](input/will-change.athbake) — ten summary records and ten property names.
- [`browser-will-change.json`](golden/browser-will-change.json) and [`browser-will-change.png`](golden/browser-will-change.png) — real Brave computed strings and pixels at 640×480/DPR 1.
- [`will-change-v1.athb`](golden/will-change-v1.athb), [`will-change-v1.rgba`](golden/will-change-v1.rgba), [`athena-will-change.json`](golden/athena-will-change.json), [`will-change-v1.json`](golden/will-change-v1.json), and [`will-change-manifest.txt`](golden/will-change-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake), [`duplicate.athbake`](input/duplicate.athbake), and [`invalid-value.css`](input/invalid-value.css) — negative profiles and invalid lists.

## Expected behavior

Loading takes two sequential reads. Ten summary records and ten property-name records preserve canonical 16-bit string IDs. Nine visible solid commands/batches/draw calls have identical geometry regardless of hints.

All computed strings match Brave, including `transform, opacity` and `left, background-color`. Reference and D3D11 pixels match Brave with **0 differing pixels / 307,200**. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed records and two invalid manifests are rejected. Invalid lists produce no partial records; repeated, reversed-source-order, and CRLF bakes are byte-identical.

## Pass criteria

- Lists contain at most four properties and are published only after full validation.
- `transform` and `opacity` carry the required stacking-context flag; inherited records preserve property names.
- Every computed string and output pixel matches the same fixture.
- Binary validation checks node order, declaration/property ranges, flags, reserved fields, and string IDs.

## Run

```bat
py -3 tools/willchange_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_willchange_smoke.exe --disabled-smoke build/vs26/Debug/athena_willchange_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_willchange_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_willchange" --output-on-failure
```

This stage implements computed hints only. `var()` substitution, compositor layer construction, and complete Will Change 1 behavior are subsequent work. See [`docs/css-will-change.md`](../../../docs/css-will-change.md).
