# 001228 — CSS2.1 acceptance

## What is tested

This case links **98 CSS2.1 properties and 11 behavior records** to executable evidence. Shared CSS1/CSS2 cases are reused only after reviewing the CSS2.1 delta. Revision-specific display, white-space, fonts, lists, captions, paged media, and aural behavior use `001225–001227`; `margin-right` explicitly uses the reviewed CSS1 margin evidence.

Seven properties removed from CSS2.1 receive machine-readable `N/A:removed-from-css2.1` records rather than fake rendering passes: `font-size-adjust`, `font-stretch`, `marker-offset`, `marks`, `page`, `size`, and `text-shadow`. Each record names its Appendix C section and links the executable suppression checks in `001225`.

The case also executes three upstream WPT XHTML tests for `caption-side: top`, `bottom`, and `inherit`. Their inline CSS is extracted verbatim for the CSS2.1 bake. XHTML elements, attributes, and declarations are preserved; one final LF is added for repository text canonicalization.

## Inputs

- [`wpt/caption-side-001.xht`](input/wpt/caption-side-001.xht) — top caption above the cell.
- [`wpt/caption-side-002.xht`](input/wpt/caption-side-002.xht) — bottom caption below the cell.
- [`wpt/caption-side-003.xht`](input/wpt/caption-side-003.xht) — inherited bottom caption below the cell.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — all 13,005 files from the pinned WPT `css/CSS2` tree with `SUPPORTED`, `PENDING`, or `EXCLUDED` status, Git blob IDs, and reasons.
- [`acceptance-v1.json`](golden/acceptance-v1.json) and [`acceptance-manifest.txt`](golden/acceptance-manifest.txt) — aggregate links, removed-property N/A records, corpus distribution, and executed results.

The actual corpus is [`web-platform-tests/wpt`](https://github.com/web-platform-tests/wpt) revision `4ad746aa56904f76f7ae069c404c66de1e30564d`, `css/CSS2` tree `b390983ed6d7a6cf9064feee4116670169961f77`. The historical [W3C CSS2.1 2011-03-23 suite](https://www.w3.org/Style/CSS/Test/CSS2.1/20110323/) is pinned as historical provenance. Normative removals reference [CSS2.1 Appendix C](https://www.w3.org/TR/2011/REC-CSS2-20110607/changes.html).

## Expected behavior

The top upstream test places the caption at Y `80`, before the cell at Y `128`. The bottom and inherited-bottom tests place the caption at Y `104`, after the cell at Y `96`. All three packages have 27 sections and eight CSS2.1 delta records; physical preorder is valid.

The XHTML presentation and CSS2 table passes can measure the same node twice. The geometry store therefore keeps one sorted record per node and replaces the earlier record on a later pass. This prevents a stale top record from overriding the computed bottom caption.

The inventory contains **3 supported**, **9,302 pending**, and **3,700 excluded** files. Pending means not yet classified or executed; support resources, reference outputs, and suite metadata are excluded with explicit reasons. No upstream input is silently omitted.

## Pass criteria

- All 98 properties and 11 behaviors have existing executable evidence; all linked files exist.
- All seven removed properties have normative `N/A:removed-from-css2.1` records and link to suppression evidence.
- All three upstream XHTML bakes produce the documented caption side, caption/cell ordering, package identity, and physical preorder.
- The complete 13,005-file inventory reproduces with FNV-1a `0xA1C7B233`; executed package FNV-1a values are `0xBC2657E6`, `0x7305F2C8`, and `0xE8900213`.
- `tools/css21_acceptance_evidence.py --bake <athena_bake> --check` reports **0 changed files**.

This is an evidence-complete CSS2.1 profile. It does not claim full W3C suite execution, browser-identical layout, or unrestricted CSS2.1 conformance.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake -j 4
py -3 tools/css21_acceptance_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css21_acceptance_corpus$' --output-on-failure
```

To regenerate the inventory from a downloaded Git Trees API response for the pinned `css/CSS2` tree:

```sh
py -3 tools/css21_acceptance_evidence.py --tree build/css21-wpt-tree.json --bake build/vs26/Debug/athena_bake.exe
```
