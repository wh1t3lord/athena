# 001186 — HTML 5.0 upstream tree-construction corpus

## What is tested

This case compares actual baked Athena DOM trees with independently read WPT/html5lib `tests1.dat`, `tests2.dat`, `tests3.dat`, and `tests5.dat` through `tests26.dat` expected trees. The inventory contains **933 inputs: 765 supported comparisons, 0 pending cases, and 168 explicit exclusions**. Every supported comparison has zero DOM differences and is baked twice to check deterministic output. Fourteen exclusions are fragment records, 153 require SVG/MathML namespaces, and one is the documented `ThickSpace` upstream/Chromium delta. Public/system DOCTYPE metadata is implemented by `001189_html50_doctype`.

Coverage includes implied document structure, paragraphs and headings, formatting reconstruction, raw-text elements, tables, lists, attributes, legacy element handling, and malformed markup in the supported subset. Every package is checked for physical preorder, valid parent ranges, first/previous/next sibling links, and exact subtree ends.

The oracle is [web-platform-tests](https://github.com/web-platform-tests/wpt), which maintains the html5lib tree-construction corpus, at revision **`4ad746aa56904f76f7ae069c404c66de1e30564d`**. Expected trees come from the upstream file; they are not generated from Athena output. WPT's BSD-3-Clause license is preserved in [`wpt-LICENSE.md`](input/wpt-LICENSE.md).

## Inputs

- [`tests1.dat`](input/tests1.dat), [`tests2.dat`](input/tests2.dat), [`tests3.dat`](input/tests3.dat), [`tests5.dat`](input/tests5.dat), [`tests6.dat`](input/tests6.dat), [`tests7.dat`](input/tests7.dat), [`tests8.dat`](input/tests8.dat), [`tests9.dat`](input/tests9.dat), [`tests10.dat`](input/tests10.dat), [`tests11.dat`](input/tests11.dat), [`tests12.dat`](input/tests12.dat), [`tests14.dat`](input/tests14.dat), [`tests15.dat`](input/tests15.dat), [`tests16.dat`](input/tests16.dat), [`tests17.dat`](input/tests17.dat), [`tests18.dat`](input/tests18.dat), [`tests19.dat`](input/tests19.dat), [`tests20.dat`](input/tests20.dat), [`tests21.dat`](input/tests21.dat), [`tests22.dat`](input/tests22.dat), [`tests23.dat`](input/tests23.dat), [`tests24.dat`](input/tests24.dat), [`tests25.dat`](input/tests25.dat), and [`tests26.dat`](input/tests26.dat) — unmodified WPT/html5lib tree-construction cases.
- [`wpt-LICENSE.md`](input/wpt-LICENSE.md) — upstream license.
- [`eof.html`](input/eof.html) and [`image.html`](input/image.html) — feature-specific EOF and uppercase-image inputs with their `.athbake` manifests and empty `site.css`.
- [`frameset.html`](input/frameset.html) and [`frameset.athbake`](input/frameset.athbake) — nested framesets with sibling `frame` children, `noframes`, and explicit closing tags.
- [`scopes.html`](input/scopes.html) and [`scopes.athbake`](input/scopes.athbake) — heading, nested-list, and inline-end-tag scope fixture.
- [`tables.html`](input/tables.html), [`recovery.html`](input/recovery.html), and [`strays.html`](input/strays.html) — table cell/colgroup, after-head metadata, and stray-br recovery inputs with their `.athbake` manifests.
- [`select.html`](input/select.html) and [`select.athbake`](input/select.athbake) — nested select with active formatting and trailing text.
- [`markers.html`](input/markers.html) and [`markers.athbake`](input/markers.athbake) — cell-level formatting followed by table end and outer text.
- [`adoption.html`](input/adoption.html) and [`adoption.athbake`](input/adoption.athbake) — longest uppercase DIV/I/P adoption sequence with trailing text.
- [`scoped.html`](input/scoped.html), [`anchors.html`](input/anchors.html), and [`trailing.html`](input/trailing.html) with their `.athbake` manifests — marquee scope, nested-table anchors, and trailing-formatting recovery.
- [`document.html`](input/document.html) and [`document.athbake`](input/document.athbake) — DOCTYPE, processing instruction, before-root comment, and after-body comment with both document feature directives.
- [`browser-eof.json`](golden/browser-eof.json), [`browser-image.json`](golden/browser-image.json), [`browser-frameset.json`](golden/browser-frameset.json), and [`browser-scopes.json`](golden/browser-scopes.json) — committed DOM captures from **Brave Browser 159.1.101.68**, 640×480, DPR 1.
- [`browser-tables.json`](golden/browser-tables.json), [`browser-recovery.json`](golden/browser-recovery.json), and [`browser-strays.json`](golden/browser-strays.json) — additional table and recovery captures in the same environment.
- [`browser-select.json`](golden/browser-select.json) and [`browser-markers.json`](golden/browser-markers.json) — select and active-formatting marker captures in the same environment.
- [`browser-adoption.json`](golden/browser-adoption.json), [`browser-scoped.json`](golden/browser-scoped.json), and [`browser-anchors.json`](golden/browser-anchors.json) — adoption, scoped-block, and nested-anchor captures in the same environment.
- [`browser-trailing.json`](golden/browser-trailing.json) — full `#31` trailing `b/X/C` and final-anchor capture in the same environment.
- [`browser-document.json`](golden/browser-document.json) — full-document DOCTYPE, PI, and comment capture in the same environment.
- [`frameset-content.html`](input/frameset-content.html), [`list-recovery.html`](input/list-recovery.html), [`after-body.html`](input/after-body.html), [`raw-end.html`](input/raw-end.html), [`plaintext.html`](input/plaintext.html), [`malformed.html`](input/malformed.html), and [`root-attributes.html`](input/root-attributes.html) — exact upstream recovery inputs with their `.athbake` manifests.
- [`browser-frameset-content.json`](golden/browser-frameset-content.json), [`browser-list-recovery.json`](golden/browser-list-recovery.json), [`browser-after-body.json`](golden/browser-after-body.json), [`browser-raw-end.json`](golden/browser-raw-end.json), [`browser-plaintext.json`](golden/browser-plaintext.json), [`browser-malformed.json`](golden/browser-malformed.json), and [`browser-root-attributes.json`](golden/browser-root-attributes.json) — seven new zero-difference Brave DOM captures.
- [`head-recovery.html`](input/head-recovery.html), [`pre-reference.html`](input/pre-reference.html), and [`quirks-table.html`](input/quirks-table.html) — exact `tests3.dat` recovery inputs with their `.athbake` manifests and three Brave DOM captures.
- [`raw-recovery.html`](input/raw-recovery.html), [`xmp-recovery.html`](input/xmp-recovery.html), [`noscript-on.html`](input/noscript-on.html), and [`noscript-off.html`](input/noscript-off.html) — exact `tests5.dat` inputs with their `.athbake` manifests and four Brave DOM captures. The off manifest uses `html5-scripting-off`; its browser capture disables scripting before navigation.
- [`form-recovery.html`](input/form-recovery.html), [`button-recovery.html`](input/button-recovery.html), [`table-recovery.html`](input/table-recovery.html), [`colgroup-text.html`](input/colgroup-text.html), [`frameset-void.html`](input/frameset-void.html), and [`empty-doctype.html`](input/empty-doctype.html) — exact `tests6.dat` inputs with their `.athbake` manifests and six Brave DOM captures.
- [`foster-raw.html`](input/foster-raw.html), [`select-input.html`](input/select-input.html), [`hidden-input.html`](input/hidden-input.html), and [`hidden-space.html`](input/hidden-space.html) — exact `tests7.dat` inputs with their `.athbake` manifests and four Brave DOM captures.
- `tests8-01.html` through `tests8-10.html` — every `tests8.dat` input with an `.athbake` manifest and independent Brave DOM capture.
- [`frameset-math-open.html`](input/frameset-math-open.html) and [`frameset-math-closed.html`](input/frameset-math-closed.html) — the two supported `tests9.dat` inputs with manifests and Brave DOM captures.
- [`frameset-svg-open.html`](input/frameset-svg-open.html) and [`frameset-svg-closed.html`](input/frameset-svg-closed.html) — the two supported `tests10.dat` inputs with manifests and Brave DOM captures.
- [`after-body-meta.html`](input/after-body-meta.html), [`root-comment.html`](input/root-comment.html), [`script-double.html`](input/script-double.html), [`script-bang.html`](input/script-bang.html), [`noscript-off-iframe.html`](input/noscript-off-iframe.html), and [`form-table.html`](input/form-table.html) — exact recovery inputs from `tests15.dat`/`tests16.dat` with manifests and six Brave DOM captures.
- `tests17-01.html` through `tests17-13.html` — every `tests17.dat` input with an `.athbake` manifest and independent Brave DOM capture.
- `tests18-05.html`, `tests18-15.html`, `tests18-16.html`, `tests18-29.html`, and `tests18-30.html` — recovered `tests18.dat` cases with manifests and Brave DOM captures. The first case explicitly disables scripting in both implementations.
- `tests19-02.html`, `tests19-18.html`, `tests19-22.html`, `tests19-45.html`, `tests19-46.html`, `tests19-52.html`, `tests19-53.html`, `tests19-64.html`, `tests19-85.html`, `tests19-95.html`, `tests19-97.html`, `tests19-102.html`, and `tests19-106.html` — recovered `tests19.dat` cases with manifests and independent Brave DOM captures.
- `tests20-40.html`, `tests20-42.html`, `tests20-48.html`, and `tests20-51.html` — button/option scope, form-pointer, and quirks-mode foster recovery cases with manifests and independent Brave DOM captures.
- [`tests21-03.html`](input/tests21-03.html) and [`tests21-03.athbake`](input/tests21-03.athbake) — the supported HTML CDATA-comment input with an independent Brave DOM capture.
- `tests22-01.html` through `tests22-05.html` and `tests23-01.html` through `tests23-05.html` — every `tests22.dat`/`tests23.dat` input with an `.athbake` manifest and independent Brave DOM capture.
- `tests24-01.html` through `tests24-08.html` — every `tests24.dat` named-entity input with an `.athbake` manifest and independent Brave DOM capture. `tests24#3` is a documented upstream/Chromium whitespace delta; all eight browser comparisons still have zero differences.
- `tests25-01.html` through `tests25-26.html` — every `tests25.dat` input with an `.athbake` manifest and independent Brave DOM capture.
- `tests26-01.html` through `tests26-10.html`, `tests26-15.html`, and `tests26-16.html` — every supported `tests26.dat` input with an `.athbake` manifest and independent Brave DOM capture.
- [`tree-v1.json`](golden/tree-v1.json) — supported labels, source/browser hashes, 150 zero-difference browser comparisons, all pending/excluded labels, and scope limits.

Stage 4.11.8 creates implied `head/body` at EOF, ignores premature `</body>`/`</html>` before body creation, preserves completed documents without a second root, and maps `image` to `img`. Both feature fixtures match Brave exactly and are baked twice. The previous four HTML5 packages remain byte-identical.

Stage 4.11.9 handles terminal `<?` as a processing token, restores the existing head through bounded child links for after-head metadata, ignores `</p>` in head, and creates full-document frameset without implied body. The third fixture confirms `head/frameset/frame` after explicit frameset closure. All three browser comparisons have zero DOM differences and deterministic packages.

Stage 4.11.10 closes an open heading before a new heading, applies special-node barriers to inline end tags, preserves nested-list boundaries, and treats `frame` as a void element. The expanded frameset fixture covers nested frames and `noframes`; the fourth fixture verifies heading, list, and inline scopes against Brave. All four comparisons have zero DOM differences and deterministic packages.

Stage 4.11.11 uses enclosing real tables for cell/section transitions, creates implied `colgroup` elements, restores existing body links for stray `</br>`, and applies table/foster rules to body/html end tags. The `recovery` fixture places `meta` in body after a premature `</html>`. All seven browser comparisons have zero DOM differences and deterministic packages.

Stage 4.11.12 closes the current select for a nested select start, reconstructs active formatting before `option`/`optgroup`, and removes `optgroup`/`option` from the normative special-element lookup. The eighth fixture verifies the original and reconstructed `b/option` branches plus trailing `X`. All eight browser comparisons have zero DOM differences and deterministic packages.

Stage 4.11.13 clears active formatting on `</table>` only when a marker has subsequent active entries. Cell-level `i` remains empty inside `td`, while trailing `X` stays in the outer `b`; fostered-marquee behavior and `adoption02#4` are preserved. All nine browser comparisons have zero DOM differences and deterministic packages.

Stage 4.11.14 folds both operands for case-insensitive literal matching. Uppercase `</B>` now reaches the adoption agency, finds its furthest block, and performs the expected clone/reparent operations for WPT `#71–#76`. The tenth fixture covers the longest uppercase sequence and trailing `stu`. All ten browser comparisons have zero DOM differences and deterministic packages.

Stage 4.11.15 applies scoped close rules to block end tags and remaps table-owned cell markers during foster insertion and adoption subtree moves. WPT `#26` and `#102` match; `#31` remains the only pending input. The new `scoped` and `anchors` fixtures verify marquee text placement and nested-anchor ordering. All twelve browser comparisons have zero DOM differences and deterministic packages.

Stage 4.11.16 tracks fostered duplicate anchors. After the owning table closes, such an anchor leaves the open stack but stays available for reconstruction, producing separate trailing `b/X/C` and final `Y` anchors. Ordinary trailing text such as `tests1#79` remains in the original anchor. All 92 html-root inputs match with zero pending; the thirteenth Brave fixture covers the complete `#31` sequence.

Stage 4.11.17 adds DOM section version 3 and feature 50 for simple DOCTYPE, processing instructions, and full-document comments. After-body comments remain children of `html`; document-level PI/comment/DOCTYPE siblings precede the implied `html`. All 112 upstream inputs match, and a fourteenth Brave fixture validates all three node types. The C99 ABI and existing packages remain unchanged; DOM v3 is a versioned extension.

Stage 4.11.18 adds all 63 `tests2.dat` inputs with source hashes and independent expected-tree parsing. Forty-five new exact matches expand the inventory to **157 supported / 18 pending / 0 excluded**. The pending labels are `tests2#5–8`, `#13`, `#19`, `#26–28`, `#34`, `#45`, `#46`, `#48`, `#54`, `#56–58`, and `#62`; they are not silently skipped.

Stage 4.11.19 completes all 18 remaining cases through bounded frameset flags, existing html/body restoration, root-attribute merging, scoped paragraph closing, and duplicate-DOCTYPE suppression. HTML5 raw-end matching folds ASCII case and requires a delimiter before EOF. Fostered plaintext uses bounded relocation to preserve physical preorder, and ordinary text cannot merge into comment/PI/DOCTYPE nodes. The independent expected-tree reader preserves multiline text. Seven new Brave fixtures cover these rules; all **175 upstream comparisons and 21 Brave documents** have zero differences.

Stage 4.11.20 adds all 24 `tests3.dat` inputs. Restored head metadata preserves comment parents and physical preorder through bounded insertion before siblings and an explicit return to after-head mode. A stack-only numeric-reference lookup skips exactly one decoded leading LF. DOCTYPE tracking remains independent of document-node serialization, preserving quirks-mode `p/table` nesting. Three new Brave fixtures verify these behaviors; all **199 upstream comparisons and 24 Brave documents** have zero differences.

Stage 4.11.22 adds all 17 `tests5.dat` inputs. Raw `xmp/plaintext` starts close an open paragraph. Offline `html5-scripting-off` switches only `noscript` parsing, with scripting-on as the default and duplicate/profile rejection tests. Brave's off capture disables scripting through DevTools before navigation and records the mode explicitly. Four new fixtures cover RAWTEXT, XMP, and both noscript modes; all **216 upstream comparisons and 28 Brave documents** have zero differences.

Stage 4.11.23 adds all 52 `tests6.dat` inputs. Form end tags remove only the form from the open stack, repeated buttons close, and repeated tables close only in table insertion context. Colgroup text uses foster parenting. A bounded one-token defer handles `param/source/track` before frameset without changing ordinary body insertion. Empty DOCTYPE uses DOM v3; public/system identifiers remain an explicit exclusion. Six new Brave fixtures verify the recovery rules. The supported inventory is **254 comparisons with 14 exclusions**, and all **34 Brave documents** have zero differences.

Stage 4.11.25 adds all 34 `tests7.dat` inputs. Raw foster relocation covers RCDATA/RAWTEXT/PLAINTEXT, full-document `input` closes an open select, and exact case-insensitive `type=hidden` lookup controls table insertion while values with leading whitespace use foster parenting. Four new Brave fixtures verify these behaviors. The supported inventory is **287 comparisons with 15 exclusions**, and all **38 Brave documents** have zero differences. `tests7#28` is assigned to the fragment runner.

Stage 4.11.27 adds all ten `tests8.dat` inputs with no new parser changes. Multiline text, foster formatting, and nested adoption match the pinned trees with physical preorder and deterministic packages. Every `tests8` case has an independent Brave fixture. The supported inventory is **297 comparisons with 15 exclusions**, and all **48 Brave documents** have zero differences.

Stage 4.11.28 adds all 27 `tests9.dat` inputs. The two frameset+MathML cases match without parser changes and have independent Brave fixtures. The other 25 records require SVG/MathML namespaces and are explicit exclusions, not fragment cases. The supported inventory is **299 comparisons with 40 exclusions**, and all **50 Brave documents** have zero differences.

Stage 4.11.29 adds all 54 `tests10.dat` inputs. The two frameset+SVG cases match without parser changes and have independent Brave fixtures. The other 52 records require SVG/MathML namespaces and are explicit exclusions, not fragment cases. The supported inventory is **301 comparisons with 92 exclusions**, and all **52 Brave documents** have zero differences.

Stage 4.11.30 adds the namespace-only `tests11.dat` and `tests12.dat` files. All 15 inputs are explicit SVG/MathML exclusions, so supported comparisons and the 52 Brave fixtures remain unchanged. The complete inventory is **301 supported comparisons with 107 exclusions** and no pending inputs.

Stage 4.11.31 adds `tests14.dat`, `tests15.dat`, and `tests16.dat`. Iterative script data states handle escaped/double-escaped comments and nested script names. After-body metadata, root comments, scripting-off iframe, and form-in-table behavior have six independent Brave fixtures. The supported inventory is **519 comparisons with 107 exclusions**, and all **58 Brave documents** have zero differences.

Stage 4.11.32 adds all 13 `tests17.dat` inputs with no new parser changes. Table/select insertion and trailing text match the pinned trees with physical preorder and deterministic packages. Every `tests17` case has an independent Brave fixture. The supported inventory is **532 comparisons with 107 exclusions**, and all **71 Brave documents** have zero differences.

Stage 4.11.33 adds `tests18.dat`. Plaintext transitions close scripting-off `noscript`, preserve template content, and relocate raw/select text before the correct following sibling while maintaining physical preorder. Five recovered cases have independent Brave fixtures, including an explicit scripting-off capture. The supported inventory is **565 comparisons with 110 exclusions**, and all **76 Brave documents** have zero differences.

Stage 4.11.34 adds `tests19.dat`. Ruby implied-end-tag handling, heading scope, early `</p>`, leading-comment head creation, plaintext formatting reconstruction, and `frameset-ok` recovery match the pinned oracle. Frameset replacement uses bounded linear erasure, while fostered adoption refreshes moved node IDs and preserves physical preorder before ancestor siblings. Thirteen new Brave fixtures verify these behaviors. The supported inventory is **659 comparisons with 123 exclusions**, and all **89 Brave documents** have zero differences.

Stage 4.11.35 adds `tests20.dat`. Button end tags close through scope, option/optgroup starts close only current matching elements, form state survives table closure until a form end tag, and synthetic paragraphs in quirks-mode tables use foster insertion. Four recovered cases have independent Brave fixtures. The supported inventory is **708 comparisons with 138 exclusions**, and all **93 Brave documents** have zero differences.

Stage 4.11.36 adds `tests21.dat`. Its HTML CDATA-comment input matches without parser changes and has an independent Brave fixture; the other 22 records are explicit SVG/MathML namespace exclusions. The supported inventory is **709 comparisons with 160 exclusions**, and all **94 Brave documents** have zero differences.

Stage 4.11.37 adds all five `tests22.dat` and all five `tests23.dat` inputs without parser changes. Deep adoption chains, formatting reconstruction, and duplicate formatting attributes match the pinned trees with physical preorder and deterministic packages. Every input has an independent Brave fixture. The supported inventory is **719 comparisons with 160 exclusions**, and all **104 Brave documents** have zero differences.

Stage 4.11.38 adds `tests24.dat` with bounded lookups for `NotEqualTilde`, `ThickSpace`, `NotSubset`, and `Gopf`. Seven upstream comparisons match exactly. `tests24#3` records the verified upstream/Chromium whitespace delta with `upstream_chromium_deltas=1`; all eight fixtures match Brave with zero differences. The supported inventory is **726 comparisons with 161 exclusions**, and all **112 Brave documents** have zero differences. Full named-entity coverage is not claimed.

Stage 4.11.39 adds all 26 `tests25.dat` inputs without parser changes. Void elements, explicit body handling, and keygen start/end recovery match the pinned trees with physical preorder and deterministic packages. Every input has an independent Brave fixture. The supported inventory is **752 comparisons with 161 exclusions**, and all **138 Brave documents** have zero differences.

Stage 4.11.40 adds `tests26.dat`. All 12 supported `nobr`, malformed-markup, and nested-button cases match without parser changes and have independent Brave fixtures; the other eight records are explicit SVG/MathML namespace exclusions. The supported inventory is **764 comparisons with 169 exclusions**, and all **150 Brave documents** have zero differences.

Stage 4.11.41 implements complete WHATWG named references in `001188_html50_entities`. Stage 4.11.42 recovers `tests6#47` with versioned public/system metadata from `001189_html50_doctype`. The supported inventory is **765 comparisons with 168 exclusions**, and all **150 Brave documents** have zero differences.

This PASS covers the supported subset of the twenty-four pinned input files. Fourteen fragment records are assigned to `001180_html50_fragments`; `tests6#47` uses versioned public/system metadata from `001189_html50_doctype`. Full HTML5, parse-error positions, foreign content, and every fragment insertion mode are not claimed by this case. Simple DOCTYPE, processing instructions, and full-document comments use DOM section version 3 with feature 50 and independent feature 49. Existing cases `001178_html50_tokenizer`, `001179_html50_adoption`, `001180_html50_fragments`, and `001185_html50_comments` own their respective slices.

## Expected behavior

`athena_bake --semantic` produces the same html-root DOM as the pinned expected tree for each supported input. Attribute ordering is canonicalized for comparison, while child ordering and text placement remain exact. The runner also compares two consecutive package builds byte-for-byte.

The parser and matcher use bounded linear vectors and iterative node/index handling. Matched package loading performs no parsing or DOM construction. The public C99 ABI and existing package layouts are unchanged; DOM section version 3 is a versioned extension. Browser metadata FNV-1a hashes use canonical LF bytes, so CRLF and LF working copies produce identical evidence; new captures are written with LF line endings.

## Pass criteria

- `tools/html50_tree_evidence.py --bake <athena_bake> --check` reports **765 supported comparisons, 0 differences, 0 pending, and 168 excluded**, with **0 changed files**.
- All 150 feature-specific browser comparisons report one document and zero DOM differences; all 150 packages are deterministic across repeated bakes.
- All 933 input labels are accounted for exactly once in supported, pending, or excluded inventories, including one explicit upstream/Chromium delta.
- A newly matching pending case, a supported regression, or a nondeterministic repeated bake fails the runner so that the reviewed inventory is updated explicitly.
- `athena_html50_tree_corpus` passes without network access or a browser installation.
- Source hashes, physical preorder checks, documented limits, existing HTML5 goldens, and manifest guards pass.

## Run

From the repository root with a configured `build/vs26`:

```sh
cmake --build build/vs26 --config Debug --target athena_bake --parallel 4

py -3 tools/html50_tree_evidence.py \
  --bake build/vs26/Debug/athena_bake.exe --check

ctest --test-dir build/vs26 -C Debug --output-on-failure \
  -R "athena_html50_tree_corpus$"

py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. For development, `--bake <athena_bake> --discover` prints matching labels and actual deltas without modifying golden files.
