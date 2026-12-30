# CSS2 outline and cursor

## Feature and binary model

Stable features 80 and 81, `ATHENA_FEATURE_CSS_2_OUTLINE` and `ATHENA_FEATURE_CSS_2_CURSOR`, have independent default-on compile macros and extended runtime switches. The `css2-outline` and `css2-cursor` manifest directives require `css-profile css2`; section 54 advertises optional words `0,3`.

Section 73 version 1 stores 12-byte records with node, Q4 width, RGBA color, style, invert flags, and reserved data. Section 74 version 1 stores 4-byte records with node, numeric cursor, and URI fallback flags. C99 `athena_css2_outline` and `athena_css2_cursor` validate node ranges, style/cursor enums, flags, reserved data, and duplicates. Compile-disabled lookups return `NOT_COMPILED`; compile-disabled semantic/layout opening rejects the corresponding section.

## Outline fragments and cursor lookup

The baker supports every CSS2 outline style, width keyword and length, invert/currentColor/direct color, shorthand, inherit, and hidden/zero suppression. `athena_css2_outline_rect` is shared by baker and runtime validation and does not depend on the CSS1 border feature. Outlines expand only the paint box; layout boxes and document flow remain unchanged.

`invert` is resolved to final RGBA during baking using the available backdrop. The initial CSS2 invert value and explicit invert shorthand are preserved. Chromium currently rejects explicit invert shorthand and uses `currentColor` for the initial value, so the evidence records eight explicit deltas rather than hiding them.

Cursor supports all 17 CSS2 keywords. A leading `url()` records `ATHENA_CSS2_CURSOR_URI_FALLBACK` and uses the following keyword; the core does not load cursor images or require an OS window.

## Evidence and limits

Case `001221_css2_outline_cursor` contains 49 DOM nodes, 19 rules, 20 boxes, 16 text runs/glyphs, 1,306 commands, and 21 batches/draw calls. The 49,728-byte, 26-section package has FNV-1a `0x0B8DFF0A`; reference RGBA is `0xED881079`.

Brave matches 43 of 51 computed outline values, all 17 cursor values, 72 owner-rectangle components, all 16 codepoints, and all 16 glyph-X positions. Eight CSS2 invert deltas and 16 fallback glyph-Y deltas remain explicit. Raster comparison reports 22,883 pixel deltas. Full CSS2 acceptance, native cursor resources, and browser-identical typography are outside this scoped claim.

```sh
py -3 tools/css2_outline_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_outline_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_outline_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Five CSS2.0 property registry rows link to this evidence: `outline`, `outline-width`, `outline-style`, `outline-color`, and `cursor`.
