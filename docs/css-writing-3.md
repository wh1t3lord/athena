# CSS Writing Modes Level 3

The normative reference is [CSS Writing Modes Level 3](https://www.w3.org/TR/css-writing-modes-3/), with pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 107 and `ATHENA_WRITING3_ENABLED` default to enabled. Runtime feature selection is independent. Compile-off APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 110 stores 16-byte writing-mode records: preorder node, four optional declaration indices, writing mode, text orientation, combination, glyph orientation, direction, and bidi state. Records are strictly sorted and validated before indexed or binary node lookup. No pointers or allocations are needed during queries.

The grammar accepts `horizontal-tb`, `vertical-rl`, `vertical-lr`, `mixed`, `upright`, `sideways`, `none`, `all`, and SVG legacy `auto`, `0deg`, `90deg`, `0`, and `90`. Inherited, initial, unset, priority, and invalid declarations use the shared cascade. Bidi values are extended with `bidi-override`, `isolate`, `isolate-override`, and `plaintext`; the old CSS2 binary validator retains its original limits.

## Vertical geometry

Writing-mode properties inherit through computed styles. The builder performs a bounded physical-size swap followed by one linear preorder transform of boxes, text runs, and glyphs. `vertical-lr` advances blocks left-to-right; `vertical-rl` advances right-to-left. Inline-block origins receive a line-flow correction so adjacent vertical roots retain their physical inline progression.

`direction` changes inline glyph order, not the block background position. Upright text uses full-em advances, sideways text uses the existing horizontal advance, and mixed mode applies a bounded ASCII-versus-other codepoint rule. Combined text shares one character-unit position and carries combined/upright flags. Text runs carry the vertical flag; glyphs carry vertical, upright, sideways, and combined flags without changing their record ABI.

The implementation does not run a second DOM/layout pass and does not allocate a vertical-layout cache. Font kerning adjusts the vertical axis when present. Exact binary records and glyph geometry are validated independently of rasterized font contours.

## Executable evidence

Case `001254_css3_writing` has **6,336 bytes**, 27 sections, and FNV-1a `0xA3A95824`. It contains 13 records, ten boxes, six text runs, twelve glyphs, and twelve commands. Reference RGBA FNV-1a is `0xB494C5C5`.

Brave 159.1.101.68 confirms eight display/rectangle/direction results and reports **0 differing pixels / 307,200** for six 16×32 colored columns. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%). Text is transparent in the pixel fixture; exact glyph positions and flags are asserted in C99 tests.

Repeated bakes, reversed source order, and CRLF sources produce identical packages. Invalid profiles and duplicate directives are rejected. Malformed writing-mode and bidi values return `UNSUPPORTED_FORMAT`, while compile/runtime switches remain independent.

## Validation

```bat
py -3 tools/writing3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_writing_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_writing_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_writing_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_writing_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_writing" --output-on-failure
```

Full UAX#50 script orientation, complex font shaping, rotated font contours, Level 4 `digits` and sideways writing-mode values, vertical table/Flex/Ruby layout, complete Writing Modes 3, full WPT, and general browser-identical text rasterization remain outside this stage.
