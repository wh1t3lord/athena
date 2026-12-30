# CSS2 bounded paged media

## Feature and binary model

Stable feature 82, `ATHENA_FEATURE_CSS_2_PAGE`, is enabled by default through `ATHENA_CSS2_PAGE_ENABLED=1`. The extended runtime switch is independent. The `css2-page` manifest directive requires `css-profile css2`; section 54 advertises optional word `4` for this feature.

Section 75 version 1 stores 12-byte computed records: node, effective page-name ID, assigned page, packed break flags, orphans, widows, and reserved bytes. Before, after, and inside inherit groups occupy five bits each; public break constants describe the low before group. Section 76 version 1 stores 28-byte records with consecutive box, text, glyph, and command ranges, page pixel dimensions, crop/cross marks, and a page-name ID. Empty ranges use `ATHENA_INVALID_ID16` and zero counts.

C99 `athena_css2_page_style`, `athena_css2_page_count`, and `athena_css2_page` expose the records without source parsing, DOM construction, layout, pointer fixups, or allocation. Compile-disabled lookups return `NOT_COMPILED`; compile-disabled semantic/layout opening rejects sections 75 and 76. Existing headers, config structures, feature words, section IDs, and record strides are unchanged.

## `@page` and computed properties

The baker accepts default, named, `:first`, `:left`, and `:right` page contexts, with at most 16 contexts. `size` supports `auto`, explicit lengths in `px`, `mm`, `cm`, `in`, `pt`, and `pc`, A4, Letter, portrait, and landscape. `marks` supports `none`, `crop`, `cross`, and `crop cross`. Four-side `margin` and its longhands use the same absolute units, including zero. Base page declarations flow into named/pseudo contexts unless explicitly overridden; auto-width blocks are recalculated for each page's content rectangle. Page names participate in canonical string remapping, so binary lookup never retains a source pointer.

`page`, `page-break-before`, `page-break-after`, `page-break-inside`, `orphans`, and `widows` participate in the ordinary CSS cascade. Auto, always, avoid, left, right, and inherit are accepted where CSS2 permits them. Orphans and widows default to two and use bounded positive `uint8_t` values from 1 through 255. Invalid declarations do not displace a valid lower-priority declaration.

A changed effective page name starts a new page. Left/right breaks select the corresponding parity and can create an empty page. The first page is right/first by convention. Page dimensions are integer CSS pixels derived from unsigned Q4 source dimensions.

## Fragmentation and paint ranges

This profile creates breaks between direct blocks of the body flow. A block that fits on a fresh page moves when it overflows the current page. `page-break-inside: avoid` and a block with fewer lines than `orphans + widows` also move to a fresh page. A taller block with enough lines retains its contiguous records and may overflow the page; the implementation does not claim line-level fragmentation.

At most 16 pages are emitted. Remaining sibling coordinates are translated into the new page-local coordinate system. Box, text, glyph, and paint-command arrays retain preorder and contiguous ranges. Paint sorting uses page index before stacking order, so each page owns a consecutive command interval. A renderer selects the desired page range instead of drawing all pages onto one target. For a nonzero command offset, selected batch records must be rebased by that offset.

## Evidence and limits

Case `001222_css2_pages` contains 17 computed style records, 11 pages including one blank parity page, 41 DOM nodes, 15 rules, 16 boxes, 13 text runs/glyphs, and 26 commands/batches. Its package has 26 sections and FNV-1a `0x749D42C3`; the independent 200×100 first-page RGBA has FNV-1a `0x17774B35`.

Brave 159.1.101.68 at 640×640 and DPR 1 matches all 84 computed `page`, three page-break, orphans, and widows comparisons. The Brave screenshot is screen-media metadata evidence. Athena's first-page RGBA is a separate paged reference; screen and print pixels are not presented as identical.

Four additional packages cover A4 landscape, Letter portrait, physical inches, and explicit pixels. A separate three-page fixture distinguishes the orphan/widow whole-block threshold from the documented tall-block overflow fallback. A three-page margin fixture verifies base/pseudo context merging, four-side margins, page-local X/Y, and auto-width recalculation. Repeated bake, malformed input rejection, legacy manifests, canonical preorder, two sequential reads, malformed records, and compile/runtime switches are checked.

Margin at-rules, running headers, line-level splitting, and complete browser print layout are not implemented by this stage. The eight implemented CSS2.0 property rows and the bounded `at-page` behavior link to this scoped evidence.

```sh
py -3 tools/css2_pages_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_pages_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_pages_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
