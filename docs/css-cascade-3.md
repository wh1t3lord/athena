# CSS Cascading Level 3

## Feature and binary model

Feature 89 and `ATHENA_CSS_CASCADE3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 84 stores 24-byte winner records with node, rule, declaration, and property IDs; ID/class/tag specificity; origin; appearance order; inline/all/CSS-wide flags; and direction/bidi state. `athena_css3_cascade_color` validates records and performs binary lookup by node index.

CSS3 origin ranks are UA normal, user normal, author normal, author important, animation, user important, UA important, and transition. CSS2 origin records and numeric values remain unchanged. Manifest-selected animation/transition origins test the ordering model without claiming an animation engine.

## Inline style and selector grouping

Inline attributes pass through the existing CSS declaration parser and become exact-node inline rules linked to their HTML/RML source. Inline rules use a dedicated priority bit after origin and importance, followed by ID/class/tag specificity and appearance order. No fake CSS source or runtime pointer fixup is required.

Selector-list splitting now tracks comments, quoted strings, parentheses, and brackets. Commas inside comments such as `specificity = 0,1,0,0` no longer split a selector into invalid groups. Existing selector text remains unchanged in the binary package.

The C99 semantic validator accepts these rules only with section 84. Inline selector parts store the exact node index and cannot be used by ordinary selectors.

## `all` and defaulting

The strongest applicable `all` declaration establishes a default style before ordinary declarations are applied with its priorities. Declarations with higher origin/importance/specificity/order still win per property. This avoids a second property pipeline and preserves existing declaration handling.

- `initial` constructs initial values and restores the actual parent context for later explicit inheritance.
- `inherit` copies the parent computed style and restores parent metadata.
- `unset` uses inherited values for inherited properties and initial values otherwise.

`direction` and `unicode-bidi` are excluded from reset. Custom-property declarations remain in the declaration table. Color `inherit` works independently of the CSS1 color profile; CSS3 color `initial` and `unset` are also supported.

## Verified evidence

Case `001233_css3_cascade` has 16 records and 12 target text runs with 13 glyphs. The 8,256-byte package has 26 sections and FNV-1a `0x5F5812FC`; reference RGBA has FNV-1a `0x07B1ED15` with 14 commands and four draw calls.

Three upstream WPT cases execute with exact green winners: inline specificity, ID specificity, and inherited color. The full `css/CSS2/cascade` inventory classifies **162 files = 3 supported / 98 pending / 61 excluded**, FNV-1a `0x6D7CE7B3`.

Brave 159.1.101.68 confirms eight author/inline/`all` colors. Four virtual-origin comparisons remain spec-golden deltas. One Chromium delta records `unicode-bidi: normal` after `all: initial` while Athena retains `override`. Full-raster comparison has 28,985 channel-byte differences; browser-identical rendering and complete Cascade 3 are not claimed.

## Validation

```bat
py -3 tools/css3_cascade_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_cascade_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_cascade_(smoke|disabled_smoke|corpus)$" --output-on-failure
```

The generator checks deterministic repeated baking, invalid-manifest rejection, physical preorder, exact records/layout/glyphs, custom properties, three upstream inputs, complete classified inventory, Brave metadata, raster identity, and independent compile/runtime switches.
