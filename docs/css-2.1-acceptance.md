# CSS2.1 acceptance

## Evidence-complete profile

Case `001228_css21_acceptance` links **98 properties and 11 behavior records** to executable evidence. The registry has a dedicated `css21_record_evidence` path: CSS2.0 links are not inherited blindly.

Shared properties retain reviewed CSS1/CSS2 evidence. CSS2.1 deltas use focused cases:

- `001225` for inline-block, pre-wrap/pre-line, list shorthand, paged-media percentages, and aural revisions;
- `001226` for list marker ranges and system fonts;
- `001227` for caption-side and generated-marker revisions;
- `001201` for `margin-right`, which was the previously unlinked shared margin property.

Every generated `coverage.txt` row carries its own CSS2.1 evidence link and normative reference. Stable registry IDs are unchanged.

## Removed properties

`font-size-adjust`, `font-stretch`, `marker-offset`, `marks`, `page`, `size`, and `text-shadow` are not CSS2.1 properties. Their records use `N/A:removed-from-css2.1`, cite CSS2.1 Appendix C sections C.2.89, C.2.91, C.2.97, or C.2.103, and link the actual CSS2.1 suppression behavior in `001225`. These N/A records do not masquerade as rendering passes.

## Pinned WPT corpus

The executable upstream source is WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`, `css/CSS2` tree `b390983ed6d7a6cf9064feee4116670169961f77`. The historical suite reference is the [W3C 2011-03-23 CSS2.1 snapshot](https://www.w3.org/Style/CSS/Test/CSS2.1/20110323/).

`input/wpt-inventory.txt` classifies all **13,005 files**:

- **3 supported** upstream XHTML tests, executed by the aggregate CTest;
- **9,302 pending** files that have not yet been classified or executed;
- **3,700 excluded** support resources, reference outputs, and suite metadata/navigation records.

The complete inventory has FNV-1a `0xA1C7B233`. Pending inputs remain visible and do not contribute to a full-suite PASS claim.

## Executed upstream behavior

The three tests preserve upstream XHTML elements, attributes, and declarations and extract their single inline style block for a CSS2.1 bake. Repository copies add one final LF for text canonicalization:

- `caption-side-001.xht`: top, `caption_y=80`, `cell_y=128`, package `0xBC2657E6`;
- `caption-side-002.xht`: bottom, `caption_y=104`, `cell_y=96`, package `0x7305F2C8`;
- `caption-side-003.xht`: inherited bottom, `caption_y=104`, `cell_y=96`, package `0xE8900213`.

Each package has 27 sections and eight revision records. Physical preorder is checked for every bake.

XHTML can run both the HTML 4.01 presentation pass and the CSS2 table pass. The geometry store now performs a sorted upsert by node index, so a later computed record replaces the earlier one without an additional allocation. The binary lookup no longer returns a stale top-caption record after the bottom style has been computed.

## Validation

```sh
py -3 tools/css21_acceptance_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css21_acceptance_corpus$' --output-on-failure
```

The aggregate validator checks all links and files, the seven N/A records, complete inventory identity, three real XHTML bakes, caption/cell ordering, and package identities. Full W3C suite execution and browser-identical CSS2.1 behavior remain outside this evidence-complete claim.
