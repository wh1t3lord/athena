# CSS Lists and Counter Styles Level 3

The normative references are [CSS Lists Level 3](https://www.w3.org/TR/css-lists-3/) and [CSS Counter Styles Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-counter-styles-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 105 and `ATHENA_LISTS3_ENABLED` default to enabled. Runtime feature selection is independent. Compile-off APIs return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 105 stores 32-byte counter-style records: name/declaration/extends IDs, linear symbol range, affix IDs, signed range, pad/fallback fields, system, flags and a 16-bit FNV-1a lookup hash. Section 106 stores 8-byte symbols: weight, text ID and reserved fields. The C99 API covers predefined lookup, custom indexed/name lookup, symbol lookup, effective affixes and bounded representation formatting.

The 59 predefined algorithms use shared static tables split into 44 base and 15 complex records. Lookup uses a hash candidate range followed by exact name comparison. Text, symbol and index arrays remain linear and use 16-bit indices. The source generator replaces both generated regions in `athena.h` atomically, including UTF-8 bytes and all dependent offsets.

Custom `@counter-style` blocks are baked into the same versioned sections. Offline layout uses a temporary validated semantic image and the same C99 formatter as loaded packages, so there is only one counter-formatting implementation. No runtime HTML/CSS parsing or DOM construction is needed after loading.

## Counter and marker behavior

The predefined oracle contains 206 cases across all 59 supported styles. It includes negative values, range fallback, additive weights, aliases, pad behavior, CJK zero handling and the required −9999…9999 complex ranges. Affix lookup follows `extends` while preserving the string namespace of overriding custom descriptors.

`counter(name, style)` accepts predefined and custom styles. Counter operations follow reset → increment → set; values clamp to signed 16-bit limits. `counter-set: list-item`, HTML `reversed` and signed `start`, and CSS `reversed(list-item)` produce exact marker codepoints. String markers use their literal text without an added suffix; counter-style markers use effective prefix and suffix.

The geometry fixture uses transparent text and opaque list-item backgrounds. This separates list geometry from platform font rasterization. Exact generated-content and marker codepoints are asserted independently. General font shaping/raster parity and complete implicit-counter scope behavior are outside this stage's claims.

## Executable evidence

The custom package is **3,392 bytes** with 30 sections and FNV-1a `0x7AED861C`. It contains four custom styles, nine symbols and 22 generated glyphs. The list package is **7,552 bytes** with 30 sections and FNV-1a `0x18DE8015`, containing ten marker runs and fifty glyphs.

The geometry package is **6,208 bytes** with 33 sections and FNV-1a `0x4C502EDA`. RGBA FNV-1a is `0x87AC05C5`. Brave 159.1.101.68 at 640×480 and DPR 1 reports **0 differing pixels / 307,200** for the geometry fixture. D3D11 WARP/reference RGBA is byte-identical. The threshold is `differing_pixels * 1000 <= total_pixels` (0.1%).

Repeated builds, reversed source order and CRLF sources produce identical packages. Two invalid manifests are rejected. Compile-disabled and runtime-disabled behavior is covered independently.

## Validation

```bat
py -3 tools/lists3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_lists_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_lists_pixel_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_lists_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_lists" --output-on-failure
```

The supported profile limits counter values to signed 16 bits and representations to 60 codepoints. It accepts one range interval and text symbols. Multiple range intervals, image symbols, `speak-as`, general script shaping, full implicit-counter scope behavior, complete Lists/Counter Styles 3 and full WPT coverage remain pending.
