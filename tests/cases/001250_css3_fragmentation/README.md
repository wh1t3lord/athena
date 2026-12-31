# 001250 — CSS Fragmentation Level 3

## What is tested

This case covers `break-before`, `break-after`, `break-inside`, `page-break-*` aliases, `box-decoration-break: slice | clone`, bounded orphans/widows, automatic and forced inline fragments, cloned line-fit decoration, parity page advances and malformed records.

Feature 104 adds section 103 with 12-byte computed records and section 104 with 16-byte inline fragments. Compile and runtime switches are independent. C99 APIs provide binary lookup, break resolution, edge resolution and a shared fragment border-box resolver.

## Inputs

- [`fragmentation.html`](input/fragmentation.html), [`fragmentation.css`](input/fragmentation.css) and [`fragmentation.athbake`](input/fragmentation.athbake) — 18 computed records, legacy aliases, inheritance, invalid declarations and automatic clone/slice wrapping.
- [`pixel.html`](input/pixel.html), [`pixel.css`](input/pixel.css), [`ahem.css`](input/ahem.css), [`Ahem.ttf`](input/Ahem.ttf) and [`pixel.athbake`](input/pixel.athbake) — forced-break Ahem fixture for exact solid decoration pixels.
- [`paged.html`](input/paged.html), [`paged.css`](input/paged.css) and [`paged.athbake`](input/paged.athbake) — six bounded page ranges with two blank parity pages.
- [`duplicate.athbake`](input/duplicate.athbake) and [`invalid-profile.athbake`](input/invalid-profile.athbake) — rejected configurations.
- [`wpt/box-decoration-break-clone-inline-001.html`](input/wpt/box-decoration-break-clone-inline-001.html) and its [`reference`](input/wpt/box-decoration-break-clone-inline-001-ref.html) — unchanged upstream actual/reference inputs.
- [`wpt/ahem.css`](input/wpt/ahem.css), [`wpt/Ahem.ttf`](input/wpt/Ahem.ttf) and [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — upstream font and WPT BSD-3-Clause license.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 1,661 recursive `css/css-break` blobs with reviewed status and Git identities.
- [`fragmentation-v1.athb`](golden/fragmentation-v1.athb), [`pixel-v1.athb`](golden/pixel-v1.athb), [`pixel-v1.rgba`](golden/pixel-v1.rgba) and [`paged-v1.athb`](golden/paged-v1.athb) — deterministic packages and the 640×480 reference raster.
- [`upstream-inline-v1.athb`](golden/upstream-inline-v1.athb) and [`upstream-inline-ref-v1.athb`](golden/upstream-inline-ref-v1.athb) — upstream actual/reference packages.
- [`browser-fragmentation.json`](golden/browser-fragmentation.json), [`browser-fragmentation.png`](golden/browser-fragmentation.png), [`browser-fragmentation-pixel.json`](golden/browser-fragmentation-pixel.json) and [`browser-fragmentation-pixel.png`](golden/browser-fragmentation-pixel.png) — real Brave captures.
- [`fragmentation-v1.json`](golden/fragmentation-v1.json) and [`fragmentation-manifest.txt`](golden/fragmentation-manifest.txt) — reproducible evidence and validation contract.

The upstream HTML is byte-identical to WPT. The generator extracts its style and expands the equivalent `font: 10px/1 Ahem` shorthand into existing longhands. The CSS1-spacing and CSS2-page features are explicit additive opt-ins for the shared CSS3 profile.

## Expected behavior

The main package contains 18 computed records, four inline fragments, 34 commands and five draw calls. Its 12,096 bytes and 36 sections have FNV-1a `0x0EA34A29`. Clone/slice ranges are 5/3 and 7/1 glyphs after collapsed trailing whitespace is removed.

The pixel package has 27,200 bytes, 36 sections, nine commands and four draw calls. Package FNV-1a is `0x0CDE3CBA`; RGBA FNV-1a is `0x1208AB45`. Clone repeats the right border on both forced lines; slice emits it only on the last line.

The 5,952-byte paged package has FNV-1a `0x0FB95281`. It contains six ranges, including two blank parity pages. Page 0 is right/recto and page 1 is left/verso.

The upstream actual/reference packages are `0xE6991B07` and `0xF18A99A9`, with 5/3 fragment ranges and zero RGBA differences. The pinned Brave's own upstream actual/reference comparison differs by 800 pixels, so that pair is not used as the browser pixel oracle. The separate forced-break fixture has exactly zero differences.

## Environment and references

The normative source is [CSS Fragmentation Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-break-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

The WPT source is [`css/css-break`](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-break), tree `f664359f55adc12ae8eabf82146735ada78e68b0`. One static actual/reference pair executes with zero Athena RGBA differences; 1,413 files remain pending and 247 are excluded with reasons.

Brave **159.1.101.68**, captured at 640×480 and DPR 1 through `Page.captureScreenshot(fromSurface=true)`, produces **0 differing pixels / 307,200**. Fifteen computed comparisons match exactly. The bounded 255-value widows behavior is documented separately from Chromium's accepted 256 value.

Multicol/Flex/Grid/region layout, full line/page splitting, rounded fragment decorations, full BiDi shaping, complete Fragmentation 3, full WPT and browser-identical rendering are outside this case's claims.

## Pass criteria

- All 18 computed records and four inline fragments validate ordering, owners, flags, C99 lookup and two sequential reads.
- Legacy alias priorities, inheritance, invalid suppression, cloned line-fit, forced breaks and the shared rect resolver pass.
- Six exact page ranges and two blank parity pages pass. Malformed fragment groups and incompatible manifests are rejected.
- Upstream actual/reference RGBA and D3D11/reference RGBA match exactly. Repeated bakes are byte-identical.
- Brave satisfies `differing_pixels * 1000 <= total_pixels`; this fixture is exactly zero. Any result above 0.1% fails.
- `py -3 tools/fragmentation3_evidence.py --bake <athena_bake> --package-smoke <athena_css3_fragmentation_package_smoke> --pixel-smoke <athena_css3_fragmentation_pixel_smoke> --upstream-smoke <athena_css3_fragmentation_upstream_smoke> --d3d-smoke <athena_css3_fragmentation_d3d11_smoke> --check` reports zero changed files.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_fragmentation_smoke athena_css3_fragmentation_disabled_smoke athena_css3_fragmentation_package_smoke athena_css3_fragmentation_pixel_smoke athena_css3_fragmentation_upstream_smoke athena_css3_fragmentation_d3d11_smoke --parallel 8
py -3 tools/fragmentation3_evidence.py --bake build/vs26/Debug/athena_bake.exe --package-smoke build/vs26/Debug/athena_css3_fragmentation_package_smoke.exe --pixel-smoke build/vs26/Debug/athena_css3_fragmentation_pixel_smoke.exe --upstream-smoke build/vs26/Debug/athena_css3_fragmentation_upstream_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_fragmentation_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_fragmentation" --output-on-failure
```
