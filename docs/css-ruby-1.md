# CSS Ruby Layout Level 1

The normative reference is [CSS Ruby Layout Level 1](https://www.w3.org/TR/css-ruby-1/), with pinned source revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 108 and `ATHENA_RUBY1_ENABLED` default to enabled. Runtime feature selection is independent. Compile-off APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 111 stores 20-byte records: preorder node, optional declaration indices for position, merge, alignment, display, overhang, and span, followed by six compact byte fields. Records are strictly sorted and fully validated before indexed or binary node lookup. No pointers or allocations are needed during queries.

The grammar accepts `over`, `under`, `alternate`, `inter-character`, `separate`, `merge`, `auto`, `start`, `center`, `space-between`, `space-around`, `ruby-overhang: auto/spaces`, and `ruby-span: none/attr(name)`. XHTML `rbspan` remains a bounded fallback. Span zero becomes one and the serialized span is capped at 255; invalid numbers do not create out-of-range pairings.

## Pairing and geometry

The baker uses preorder linear storage and bounded stack scratch: at most 32 base/annotation parts and 16 columns per Ruby container. Explicit `rb`/`rt` and implicit raw-text bases share the same pipeline. Descendants of nested containers are excluded from their outer container's parts.

Separate columns use the widest base/annotation measure. A spanning annotation distributes extra inline space over its bases without merging their physical positions. Merged annotations form one annotation level and remain in source order. `auto` selects separate placement when annotations fit and merged placement otherwise. `over`, `under`, and `alternate` use outward stacks without negative coordinates at the beginning of the tested inline line. Horizontal inter-character annotations follow their bases and receive at least the base height.

Each base or annotation box spans its computed column. Text content is then aligned within that box: `start`, `center`, justification between glyph opportunities, or justification with half-width leading/trailing opportunities. This is computed during baking and stored as exact text/glyph positions.

In the Ruby profile, solid background layers do not manufacture parent clips that erase annotations placed outside the base rectangle. Non-Ruby packages, non-solid layer clipping, and explicit overflow clips retain their existing paths and binary goldens.

## Executable evidence

Case `001255_css3_ruby` has a **39,552-byte** specification package with 28 sections, FNV-1a `0x2BF7606A`, 43 records, 45 boxes, 31 text runs, 51 glyphs, 62 commands, and 62 batches. The **25,856-byte** implicit-base pixel package has FNV-1a `0xEA5C7113`; reference RGBA FNV-1a is `0xF0825BC5`.

Brave 159.1.101.68 confirms four computed styles, four rectangles, and **0 differing pixels / 307,200** for the supported implicit-base/over-annotation profile. D3D11 WARP/reference RGBA is byte-identical. The accepted ceiling is `differing_pixels * 1000 <= total_pixels` (0.1%). Text is transparent in the pixel fixture; codepoints and glyph positions are asserted independently.

A separate capability capture documents Chromium differences for explicit `rb`, physical `under` placement, and unsupported computed `ruby-merge`. Those paths use specification-oriented assertions and are not represented as browser-identical.

Repeated bakes, reversed source order, and CRLF HTML/primary CSS inputs produce identical packages. Binary resources remain unchanged. Invalid profiles and duplicate directives are rejected, and malformed loaded records return `UNSUPPORTED_FORMAT`.

## Validation

```bat
py -3 tools/ruby1_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_ruby_smoke.exe --disabled-smoke build/vs26/Debug/athena_css3_ruby_disabled_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_ruby_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_ruby_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_ruby" --output-on-failure
```

Nested Ruby pairing, general line breaking/reflow, vertical-rl inter-character glyph shaping, adjacent-text overhang shaping, complete Ruby 1, full WPT, and general browser-identical text rasterization remain outside this stage.
