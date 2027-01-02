# 001311 — Multi-column rule painting

## What is tested

This case verifies `column-rule`, `column-rule-width`, `column-rule-style`, and `column-rule-color` for solid rules in definite-height and balanced auto-height containers. It checks shorthand parsing, track preservation, gap clamping, and versioned paint commands.

Feature 121 and optional section 165 store 28-byte rule records with geometry, RGBA, owner/declaration IDs, style, and active flags. `ATHENA_MULTICOL_RULES_ENABLED` and the runtime extension bitmap are independent of the base Multi-column feature.

## Inputs

- [`rules.html`](input/rules.html), [`rules.css`](input/rules.css), and [`rules.athbake`](input/rules.athbake) — definite and balanced containers with seven children and two rules.
- [`browser-rules.json`](golden/browser-rules.json) and [`browser-rules.png`](golden/browser-rules.png) — real Brave computed properties, DOMRects, and pixels at 640×480/DPR 1.
- [`rules-v1.athb`](golden/rules-v1.athb), [`rules-v1.rgba`](golden/rules-v1.rgba), [`athena-multicol-rules.json`](golden/athena-multicol-rules.json), [`rules-v1.json`](golden/rules-v1.json), and [`rules-manifest.txt`](golden/rules-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake), [`duplicate.athbake`](input/duplicate.athbake), and [`invalid-value.css`](input/invalid-value.css) — rejected profiles and unsupported values.

## Expected behavior

The package has **7,040 bytes**, 34 sections, two containers, seven items, and two paint records. Loading takes two sequential reads. It emits 11 commands/batches/draw calls.

The definite rule is red at x=173 with width 4 and height 100. The balanced rule is blue at x=174 with width 2 and height 120. Both are centered in their 20px gaps without changing the 145px tracks. All child DOMRects and output pixels match Brave: **0 differing pixels / 307,200**, with reference/D3D11 parity.

## Pass criteria

- Rule records match their paint commands exactly; arbitrary rectangles/colors are rejected.
- Rule width is clamped to the gap and never changes track widths.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed records are rejected.
- Invalid values produce no records; repeated, reversed-source-order, and CRLF bakes are byte-identical.

## Run

```bat
py -3 tools/multicol_rules_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_multicol_rules_smoke.exe --disabled-smoke build/vs26/Debug/athena_multicol_rules_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_multicol_rules_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_multicol_rules" --output-on-failure
```

Non-solid styles, spanner rule segmentation, other color grammars with embedded spaces, and complete Multi-column Layout 1 are subsequent work. See [`docs/css-multicol.md`](../../../docs/css-multicol.md).
