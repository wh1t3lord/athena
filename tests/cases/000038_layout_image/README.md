# 000038 — Deterministic offline layout image

## What is tested

- A versioned, self-contained package with six preorder block/inline boxes, 23 text runs, and 66 positioned UTF-8 codepoint records.
- Two sequential reads followed by allocation-free C99 layout validation and lookup.
- `html`, `head`, `body`, `div`, `span`, and `p`; `display: block`, `inline`, and `none` through the bounded offline grammar.
- Auto/px/percent-width, px height, padding, margin, basic sibling margin collapsing, inherited color/font size, and RGBA8 colors.
- Type, ID, class, and descendant selectors with specificity, `!important`, source order, and duplicate-candidate suppression.
- Whitespace collapsing across an inline boundary, UTF-8 β fallback metadata, and deterministic word wrapping.
- Rejection of invalid box ranges, non-contiguous text/glyph ranges, invalid glyph ownership, invalid environment data, and missing feature bits.
- C99, C++11, and C++20 consumers. The C++20 build also checks the `ATHENA_TEXT` `char8_t` adapter.

The source references are [CSS 2.1 §8 Box model](https://www.w3.org/TR/CSS21/box.html), [CSS 2.1 §9 Visual formatting model](https://www.w3.org/TR/CSS21/visuren.html), [CSS 2.1 §10 Visual formatting model details](https://www.w3.org/TR/CSS21/visudet.html), and [Selectors Level 3](https://www.w3.org/TR/selectors-3/). This is the bounded `ATHENA_LAYOUT_PROFILE_BASIC`, not a full browser layout implementation. Width is the baked box width in this profile; glyphs use the documented fixed `font_size / 2` advance and are not font-shaped output.

## Expected behavior

For the pinned 640×480 viewport and base font size 16:

- The six boxes have `(x, y, width, height)` values `(0,0,640,120)`, `(8,8,320,104)`, `(14,14,308,96)`, `(18,38,300,16)`, `(66,38,64,16)`, and `(18,70,300,32)`.
- Body is white over `0x202020FF`; the main div inherits white and serializes `#2020` as `0x22002200`. Paragraphs are red because `.lead` uses `!important`. The span is blue because `#main .accent` has greater specificity than `.accent`.
- The hidden title contributes no box, run, or glyph. The space before the span is at `x=58`; the span begins at `x=66`. `UI` begins at `x=138` on the same line.
- β has codepoint `0x03B2` and `ATHENA_LAYOUT_GLYPH_FALLBACK`. The second paragraph wraps before `sentence`; its first `s` is at `(18,86)` with `ATHENA_LAYOUT_GLYPH_LINE_BREAK`.
- The golden is 4,928 bytes with FNV-1a `0xC45F0AC3`. Regeneration, repeated builds, and reversed source order are byte-identical. Earlier compatibility, semantic, and stream goldens remain unchanged.
- There is no Chromium screenshot comparison in this case. Pixel and browser comparisons belong to stages 3.3 and 3.4.

## Pass criteria

All three consumer targets return zero and print `athena layout ... smoke: success`. Every geometry, color, range, codepoint, profile, and malformed-input assertion passes. No runtime layout, shaping, allocation, or recursive traversal is performed by the open/lookup APIs.

## Run

```sh
athena_layout_smoke tests/cases/000038_layout_image/golden/layout-v1.athb
athena_layout_cpp11_smoke tests/cases/000038_layout_image/golden/layout-v1.athb
athena_layout_cpp20_smoke tests/cases/000038_layout_image/golden/layout-v1.athb
```

Regenerate with the real baker, then compare against the golden:

```sh
athena_bake --manifest tests/cases/000038_layout_image/input/layout.athbake --output layout.athb --layout
cmp layout.athb tests/cases/000038_layout_image/golden/layout-v1.athb
```
