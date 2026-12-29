# CSS1 text-decoration

## Binary and cascade model

Optional feature 55 and section 45 version 1 add eight-byte records `{node_index, flags, reserved[2]}`. Independent bits represent underline, overline, line-through, and blink. `ATHENA_CSS1_DECORATION_ENABLED` includes the implementation by default; runtime feature `ATHENA_FEATURE_CSS_1_DECORATION` independently accepts or rejects the section. The `css1-decoration` manifest directive selects the behavior and leaves packages without it unchanged.

`none` clears all flags. The three line values may be combined in any order, while duplicate keywords and unknown tokens reject the whole declaration. `inherit` explicitly copies parent flags; implicit record inheritance remains disabled. Existing cascade priorities, including `!important`, are preserved.

Paint propagates ancestor line flags through inline descendants. `none` on a child does not cancel an ancestor decoration. The nearest owner of each line type supplies its color, allowing parent underlines and child overlines to differ. Every decoration is a rect command linked to a text run, and paint validation checks its source, geometry, flags, and owner color before rendering.

## Geometry and blink

For the pinned 16px profile, overline, line-through, and underline use offsets of −1, +9, and +16 pixels from the run origin, with a 1px height. The width is the run advance, including CSS1 spacing when section 44 is present. Adjacent lines of the same kind, clip, and atlas state share batches.

`athena_css1_text_decoration_visible` evaluates a deterministic 500 ms blink phase from a caller timestamp. Non-blink records are always visible, and phase zero is visible. This function has no global clock or mutable cache. Brave accepts the blink computed value but leaves text static; the case validates that computed value and the initial visible phase without claiming equivalent asynchronous animation.

## Evidence and verification

Case `001196_css1_text_decoration` contains 17 computed matches, 19 records, 17 runs, 68 visible glyphs, 16 lines, 33 commands, and 26 draw calls. Twenty exact Brave/Athena pixel samples cover 16 line assertions and four assertions that no line is present. The fixed Athena run width is 32px versus Brave's 35.1875px; line offsets, colors, and presence are compared in each renderer's own coordinates rather than claiming whole-font pixel identity.

```sh
py -3 tools/css1_decoration_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_decoration_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_decoration_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The C99 smoke verifies two sequential reads, line geometry and pixels, blink boundaries, malformed records, and runtime switching. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled paint rejects decoration commands. The evidence runner also checks repeated deterministic bake, physical preorder, legacy directive behavior, and all input/package/browser hashes. Full font shaping and asynchronous animation scheduling remain subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
