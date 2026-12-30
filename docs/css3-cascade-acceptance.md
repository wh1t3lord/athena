# CSS3 Cascade/Selectors/Conditional Acceptance

## Combined profile

Case `001236_css3_cascade_acceptance` enables features 89, 90, and 91 in the same manifest and package. Sections 84, 85, and 86 retain their existing strides and IDs: 24-byte cascade winners, 16-byte selector records, and 18-byte condition records. No additional feature flag is needed for the linked scenario.

The C99 smoke checks that the optional feature bitmap contains all three modules and that each runtime switch disables only its own API. Existing compile-disabled loaders independently reject the combined package, proving that optional section requirements are preserved through the common two-read loader.

## Conditional specificity and defaulting

The fixture nests a supports group inside `@media screen`. Within it, `section:not(#gamma)[data-value^="prefix"]` competes with a later `#alpha` declaration. The negated ID, attribute, and type components produce `(ids=1, classes=1, tags=1)`, so the conditional selector wins despite appearing first. `.beta:not(.gamma)` contributes two class components. `#gamma` applies `all: initial` before its explicit color.

Four condition groups own the conditional rule ranges. The print-only rule is suppressed in the baked screen layout but becomes active when queried for print. Unconditional rules remain active. These queries use the existing condition evaluator and do not rebuild layout.

## Linked WPT and inventories

Three upstream inputs execute with all three directives enabled:

- Cascade specificity produces a green target with ID specificity and no inline winner.
- Exact attribute matching produces green `div2`, black `div1`, and selector kind 26.
- Nested conditional rules produce one green background and four condition records.

The linked inventory references the complete cascade, selectors, and conditional classifications by path and FNV-1a: **162 = 3/98/61**, **987 = 3/553/431**, and **530 = 3/134/393** supported/pending/excluded respectively. The evidence generator verifies every linked file and count; unexecuted inputs remain pending.

## Verified evidence

The 4,608-byte package has 28 sections and FNV-1a `0x8C7BE281`; reference RGBA has FNV-1a `0x0B827F85`. It contains nine cascade records, five selector records, nine condition records, and five text runs/glyphs. Reference rendering produces five commands, one batch, and one draw call.

Brave 159.1.101.68 confirms all five computed text colors at 640×480 and DPR 1. The full-raster comparison has 1,049 channel-byte differences. Complete CSS3, dynamic relayout, full WPT execution, and browser-identical rendering are not claimed.

## Validation

```bat
py -3 tools/css3_acceptance_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_acceptance_smoke.exe --cascade-disabled build/vs26/Debug/athena_css3_cascade_disabled_smoke.exe --selectors-disabled build/vs26/Debug/athena_selectors3_disabled_smoke.exe --conditional-disabled build/vs26/Debug/athena_conditional3_disabled_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_acceptance_(smoke|corpus)$" --output-on-failure
```

The generator checks deterministic repeated baking, invalid-manifest rejection, physical preorder, exact linked records and specificity, three combined-profile WPT inputs, all three compile-disabled rejections, complete linked inventories, Brave metadata, RGBA identity, and independent runtime switches.
