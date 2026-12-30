# 001222 — CSS2 bounded paged media

## What is tested

This case validates default, named, first, left, and right `@page` contexts; `size` and `marks`; named-page transitions; forced before/after breaks; left/right parity with a blank page; `page-break-inside: avoid`; orphans/widows; explicit inheritance; deterministic page records; and independent compile/runtime feature switches.

Stable feature 82, `ATHENA_FEATURE_CSS_2_PAGE`, has a default-on compile macro and an independent extended runtime switch. Section 75 stores 17 12-byte computed records. Section 76 stores 11 28-byte page records with linear box, text, glyph, and command ranges. Empty ranges use `ATHENA_INVALID_ID16` and zero counts.

## Inputs

- [`pages.html`](input/pages.html) — fourteen identified targets covering automatic, forced, parity, named, and inherited page behavior.
- [`pages.css`](input/pages.css) — five page contexts and the computed page declarations.
- [`pages.athbake`](input/pages.athbake) — CSS2 paged-media opt-in.
- [`invalid.athbake`](input/invalid.athbake) — rejected duplicate `css2-page` directive.
- [`fragment.html`](input/fragment.html), [`fragment.css`](input/fragment.css), and [`fragment.athbake`](input/fragment.athbake) — separate tall-block, avoid, and orphan/widow threshold fixture.
- [`margins.html`](input/margins.html), [`margins.css`](input/margins.css), and [`margins.athbake`](input/margins.athbake) — base/pseudo page contexts with four-side margins and auto-width content.
- [`pages-v1.athb`](golden/pages-v1.athb) — 7,808-byte package with 26 sections and FNV-1a `0x749D42C3`.
- [`browser-pages.json`](golden/browser-pages.json) and [`browser-pages.png`](golden/browser-pages.png) — Brave 159.1.101.68 capture at 640×640, DPR 1, `fromSurface=true`, with computed page styles.
- [`margins-v1.athb`](golden/margins-v1.athb) — three-page package proving base/pseudo margin inheritance and page-local content rectangles.
- [`pages-v1.rgba`](golden/pages-v1.rgba) — independent 200×100 first-page reference with FNV-1a `0x17774B35`.
- [`pages-v1.json`](golden/pages-v1.json) and [`pages-manifest.txt`](golden/pages-manifest.txt) — aggregate evidence and content identities.

Normative references are CSS2 [`@page`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#at-page), [`size`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#propdef-size), [`marks`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#propdef-marks), [`page`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#propdef-page), [`page-break-before`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#propdef-page-break-before), [`page-break-after`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#propdef-page-break-after), [`page-break-inside`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#propdef-page-break-inside), [`orphans`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#propdef-orphans), and [`widows`](https://www.w3.org/TR/1998/REC-CSS2-19980512/page.html#propdef-widows).

## Expected behavior

The main package contains 11 pages, including one blank page required by a right parity break. Named `chapter` blocks share a page until `page: auto` selects the default context. Every page has consecutive layout and paint ranges. The first page contains only `alpha` and `beta`; its independent reference shows red and green 40-pixel rows followed by a white 20-pixel row.

Automatic breaks are bounded to direct body-flow blocks. A block that fits on a fresh page moves when needed. Avoid and a low `orphans + widows` threshold also move the block. A taller block with enough lines remains contiguous and can overflow; inline and line-level fragmentation are not claimed. Four-side page margins are applied to content origin and auto-width, including base/pseudo context merging and per-page left/right values. Margin at-rules and browser-identical print output are outside this profile.

Brave matches all 84 computed property comparisons. Four generated packages verify A4 landscape, Letter portrait, inches, and pixel sizes. The separate fragmentation fixture emits three pages and explicitly checks the tall-block overflow threshold.

## Pass criteria

- All 17 computed records, 11 page records, names, dimensions, marks, parity, and linear ranges match the expected values.
- Repeated bakes are byte-identical; invalid directives and invalid size/marks declarations fail without output; legacy manifests omit sections 54, 75, and 76.
- The margin fixture produces `(x=40,y=10,width=140)`, `(5,5,175)`, and `(0,0,200)` for its three blocks, proving pseudo-context merging and auto-width recalculation.
- C99 default and compile-disabled smoke cover malformed records, independent runtime switches, two sequential reads, first-page RGBA, and `NOT_COMPILED` behavior.
- All 84 computed page-property values match the pinned Brave capture. Screen rectangles and print pixels are intentionally not equated.
- `tools/css2_pages_evidence.py --bake <athena_bake> --smoke <athena_css2_pages_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css2_pages_smoke athena_css2_pages_disabled_smoke -j 4
py -3 tools/css2_pages_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_pages_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_pages_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
