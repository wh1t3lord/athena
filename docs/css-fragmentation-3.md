# CSS Fragmentation Level 3

The normative reference is [CSS Fragmentation Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-break-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 104 and `ATHENA_FRAGMENTATION3_ENABLED` default to enabled. `athena_feature_extension_t` independently controls runtime availability. Compile-off lookup and resolvers return `ATHENA_STATUS_NOT_COMPILED`; runtime-off lookup returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. A compile-disabled layout loader rejects sections 103 and 104.

Section 103 contains 12-byte `athena_css3_fragmentation_t` records: node/declaration indices, before/after/inside values, decoration mode, inherited orphans/widows and a zeroed reserved field. Section 104 contains 16-byte `athena_css3_inline_fragment_t` records: node, first glyph/count, line/fragment/page indices, first/last/full-em flags and Q4 line height. Both arrays are sorted and validated before binary lookup.

C99 APIs expose indexed/node lookup, forced fragmentainer advance, LTR decoration edges and a shared fragment border-box resolver. Page parity uses page 0 as right/recto and page 1 as left/verso. The rect resolver is shared by baker and package validation, so fragment commands are checked against their original binary inputs.

## Cascade, inline layout and pages

The parser handles `break-before`, `break-after`, `break-inside`, `box-decoration-break`, `orphans`, `widows`, and the three `page-break-*` legacy aliases. Legacy aliases use the same priority slots as their longhands. Global keywords and invalid-component suppression are supported; orphans/widows use bounded values 1–255.

Inline fragments are built from existing glyph line-break markers, including automatic wrapping and forced `<br>`. Trailing collapsed whitespace is excluded. Cloned trailing decoration participates in line-fit; continuation starts receive cloned leading decoration. Records retain 16-bit glyph/line/page indices and need no recursive tree or secondary DOM.

`slice` omits the broken inline-end edge, while `clone` repeats it. Solid background and border rectangles use the existing paint pipeline and batching. `source_index` identifies the fragment record and `reserved` distinguishes background from the four border sides.

Explicit `css1-spacing` and `css2-page` opt-ins can be combined with the CSS3 manifest profile. Their existing behavior is unchanged in CSS1/CSS2/CSS2.1 documents. The paged fixture uses existing versioned page ranges and produces six ranges, including two blank parity pages, with a hard limit of 16 pages. Full line-level block splitting is outside this stage.

The standard Ahem font has full-em advances in this bounded profile; the flag stored in each fragment allows paint and validation to use that metric without a family-name cache. Other built-in fallback metrics and general font shaping claims are unchanged.

## Executable evidence

Case `001250_css3_fragmentation` contains 18 computed records and four inline fragments. Its 12,096-byte package has 36 sections, 34 commands and five draw calls, with FNV-1a `0x0EA34A29`. The main clone/slice ranges are 5/3 and 7/1 glyphs respectively.

The 27,200-byte Ahem pixel package has 36 sections, nine commands and four draw calls. Its package FNV-1a is `0x0CDE3CBA`; RGBA FNV-1a is `0x1208AB45`. Forced line breaks isolate decoration geometry from glyph rasterization. Brave 159.1.101.68 at 640×480 and DPR 1 produces **0 differing pixels / 307,200**, with zero channel delta. The threshold is `differing_pixels * 1000 <= total_pixels` (0.1%). Fifteen computed comparisons match exactly; the 256-to-255 widows bound is recorded separately. D3D11 WARP/reference RGBA also matches byte-for-byte.

The 5,952-byte paged package has 36 sections and FNV-1a `0x0FB95281`. C99 tests validate six exact page ranges, two blank pages, computed break records, malformed fragments and two sequential reads.

The unchanged upstream inline actual/reference inputs are preserved under `input/wpt`. The generator extracts their style and expands the equivalent Ahem shorthand into existing longhands. Actual/reference RGBA differs in zero bytes; packages are `0xE6991B07` and `0xF18A99A9`, with fragment ranges 5/3. The recursive inventory classifies **1,661 files = 1 supported / 1,413 pending / 247 excluded**, tree `f664359f55adc12ae8eabf82146735ada78e68b0`.

The same upstream actual/reference pair differs by 800 pixels in the pinned Brave itself. This is recorded in the evidence instead of being used as a browser oracle or hidden by a waiver. The separate forced-break fixture supplies the zero-difference Brave comparison.

## Validation

```bat
py -3 tools/fragmentation3_evidence.py --bake build/vs26/Debug/athena_bake.exe --package-smoke build/vs26/Debug/athena_css3_fragmentation_package_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_fragmentation_pixel_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_fragmentation_upstream_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_fragmentation_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_fragmentation" --output-on-failure
```

Multicol/Flex/Grid/region layout, full line/page splitting, rounded fragment decorations, full BiDi shaping, complete Fragmentation 3, full WPT and browser-identical guarantees are outside this stage's claims.
