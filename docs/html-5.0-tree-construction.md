# HTML 5.0 tree-construction corpus

## Scope and provenance

Case `001186_html50_tree` executes the unmodified `tests1.dat`, `tests2.dat`, `tests3.dat`, and `tests5.dat` through `tests26.dat` corpora from [WPT parsing resources](https://github.com/web-platform-tests/wpt/tree/4ad746aa56904f76f7ae069c404c66de1e30564d/html/syntax/parsing/resources), where the html5lib tree-construction tests are maintained. The pinned revision and BSD-3-Clause license accompany the input. No download or browser is needed during testing.

The reviewed inventory contains **933 inputs: 765 supported comparisons with zero differences, 0 pending, and 168 explicit exclusions**. Fourteen exclusions are fragment records, 153 require SVG/MathML namespaces, and one is the `ThickSpace` upstream/Chromium delta. Every supported package validates physical preorder and deterministic repeated output. Full HTML5 and foreign-content namespaces are not claimed. Complete named references and public/system DOCTYPE metadata are covered by [`html-5.0-entities.md`](html-5.0-entities.md) and [`html-5.0-doctype.md`](html-5.0-doctype.md).

Stage 4.11.8 adds EOF implied `head/body`, ignores premature `</body>`/`</html>` before body creation, and maps the HTML `image` start tag to `img`. Two committed captures from **Brave Browser 159.1.101.68**, at 640×480 and DPR 1, provide independent DOM references for `<html><head>` and uppercase `<IMAGE>`. Both Athena comparisons have zero DOM differences and deterministic repeated packages.

Stage 4.11.9 handles a terminal `<?` as a processing token instead of body text, restores the existing head for after-head metadata, ignores `</p>` while in head, and creates a frameset root without an implied body. A third Brave capture verifies `<frameset><frame></frameset>`, including explicit frameset closure. All three browser comparisons have zero DOM differences.

Stage 4.11.10 closes an already open heading before a new heading, applies special-node barriers to inline end tags, closes list items without crossing nested-list boundaries, and treats `frame` as a void element. The frameset fixture now covers sibling/nested frames and `noframes`. A fourth Brave fixture verifies heading, nested-list, and inline-scope behavior. All four comparisons have zero DOM differences.

Stage 4.11.11 uses the enclosing real table for cell and section transitions, creates implied `colgroup` elements, restores existing body links for stray `</br>`, and applies table/foster rules to `</body>`/`</html>` and `</br>`. It also places metadata after a premature `</html>` in body rather than head. Three additional Brave fixtures verify tables, after-head recovery, and stray end tags. All seven comparisons have zero DOM differences.

Stage 4.11.12 closes the current select for a nested select start, reconstructs active formatting before `option`/`optgroup`, and removes `optgroup`/`option` from the normative special-element lookup. The next option is nested in the reconstructed `b`, while `</b>` uses no-furthest-block closing. An eighth Brave fixture verifies both select children and the trailing text. All eight comparisons have zero DOM differences.

Stage 4.11.13 clears active formatting on `</table>` only when a marker has subsequent active entries. Cell-level `i` is no longer reconstructed outside the table, while the fostered-marquee marker and `adoption02#4` remain unchanged. A ninth Brave fixture verifies the empty cell-level `i` and `X` in the outer `b`. All nine comparisons have zero DOM differences.

Stage 4.11.14 makes `equal_literal(..., fold_case=true)` fold both operands and applies HTML5 case-insensitive matching in `html5_named`. Uppercase `</B>` now reaches the adoption agency and completes furthest-block rebalancing. WPT cases `#71–#76` match, and a tenth Brave fixture covers the longest uppercase sequence. All ten comparisons have zero DOM differences.

Stage 4.11.15 applies scoped close rules to block end tags and associates cell markers with their owning table. Marker indices are remapped by foster insertion and adoption subtree moves, so nested tables do not clear outer-cell markers while the final outer table closes them correctly. WPT `#26` and `#102` match; `#31` remains the only pending input. Two additional Brave fixtures verify marquee scope and nested-anchor placement. All twelve comparisons have zero DOM differences.

Stage 4.11.16 tracks fostered duplicate anchors explicitly. Once the owning table closes, that anchor leaves the open stack but remains available for reconstruction, so trailing `b/X/C` and the final `Y` are placed in separate anchors. Ordinary trailing text such as `tests1#79` is preserved. All 92 html-root cases now match with zero pending; a thirteenth Brave fixture covers the full `#31` sequence. All thirteen comparisons have zero DOM differences.

Stage 4.11.17 adds DOM section version 3 and feature 50 for simple DOCTYPE, processing instructions, and full-document comments. After-body comments remain children of `html`; document-level PI/comment/DOCTYPE siblings precede the implied `html`. All 112 upstream inputs match with zero pending or excluded inputs, and a fourteenth Brave fixture validates all three node types. The C99 ABI and existing packages remain unchanged; DOM v3 is a versioned extension.

Stage 4.11.18 adds all 63 `tests2.dat` inputs with source hashes and independent expected-tree parsing. Forty-five new exact matches expand the inventory to **157 supported / 18 pending / 0 excluded**. Pending cases cover frameset content, plaintext/raw text, after-body text, duplicate doctypes, and malformed structures; they remain explicit `IMPLEMENTING` cases.

Stage 4.11.19 completes all 18 remaining cases. Frameset text is filtered to whitespace, existing `html/body` nodes and their attributes are restored instead of creating second roots, and `li/dt/dd` close a scoped `p`. Duplicate DOCTYPEs are ignored. HTML5 raw-end matching folds ASCII case and requires a valid delimiter before EOF. Fostered `plaintext` uses the bounded relocation path so logical children and physical preorder agree. Comment/PI/DOCTYPE nodes no longer absorb adjacent ordinary text. The expected-tree reader now preserves multiline text records exactly. Seven new Brave fixtures verify frameset content, list and after-body recovery, raw-end, plaintext, malformed comments, and root attributes. All **175 comparisons and 21 Brave documents** have zero differences.

Stage 4.11.20 adds the 24 `tests3.dat` inputs and completes all 199 comparisons. Restored head metadata uses bounded insertion before existing siblings, returns to after-head mode after raw/void elements, and preserves comment parents plus physical preorder. A stack-only numeric-reference lookup skips exactly one leading decoded LF in `pre/listing/textarea`. DOCTYPE tracking is independent of document-node serialization so quirks-mode `p/table` nesting matches Chromium. Three additional Brave fixtures verify these behaviors; all **199 comparisons and 24 Brave documents** have zero differences.

Stage 4.11.22 adds 17 `tests5.dat` inputs and completes all 216 comparisons. `xmp/plaintext` close an open paragraph before raw content. Offline `html5-scripting-off` changes only `noscript` parsing, with scripting-on as the default and duplicate/profile rejection tests. Brave scripting-off capture uses both the command-line flag and `Emulation.setScriptExecutionDisabled` before navigation; metadata records the mode explicitly. Four new fixtures cover RAWTEXT, XMP, and both noscript modes. All **216 comparisons and 28 Brave documents** have zero differences.

Stage 4.11.23 adds 52 `tests6.dat` inputs. Form end tags remove only the form from the open stack, repeated buttons close, and repeated tables close only in table insertion context so nested cell tables remain valid. Colgroup text uses foster parenting. A bounded one-token defer handles `param/source/track` before frameset without breaking ordinary body insertion or after-head metadata. Empty DOCTYPE uses DOM v3; public/system identifiers remain an explicit exclusion. The supported inventory is **254 comparisons with 14 exclusions**, and all **34 Brave documents** have zero differences.

Stage 4.11.25 adds 34 `tests7.dat` inputs. Raw foster relocation now covers RCDATA/RAWTEXT/PLAINTEXT, preserving entity decoding and physical preorder. Full-document `input` closes an open select before body processing. Exact case-insensitive `type=hidden` lookup keeps hidden inputs in tables while values with leading whitespace use foster parenting. Four new Brave fixtures verify these behaviors. The supported inventory is **287 comparisons with 15 exclusions**, and all **38 Brave documents** have zero differences. `tests7#28` is assigned to the fragment runner.

Stage 4.11.27 adds all ten `tests8.dat` inputs with no new parser changes. Multiline text, foster formatting, and nested adoption match the pinned trees with physical preorder and deterministic packages. Every `tests8` case has an independent Brave fixture. The supported inventory is **297 comparisons with 15 exclusions**, and all **48 Brave documents** have zero differences.

Stage 4.11.28 adds 27 `tests9.dat` inputs. The two frameset+MathML cases match without parser changes and have independent Brave fixtures. The other 25 records require SVG/MathML namespaces and are explicit exclusions rather than fragment cases. The supported inventory is **299 comparisons with 40 exclusions**, and all **50 Brave documents** have zero differences.

Stage 4.11.29 adds 54 `tests10.dat` inputs. The two frameset+SVG cases match without parser changes and have independent Brave fixtures. The other 52 records require SVG/MathML namespaces and are explicit exclusions. The supported inventory is **301 comparisons with 92 exclusions**, and all **52 Brave documents** have zero differences.

Stage 4.11.30 adds the namespace-only `tests11.dat` and `tests12.dat` files. All 15 inputs are explicit SVG/MathML exclusions, so supported comparisons and the 52 Brave fixtures remain unchanged. The complete inventory is **301 supported comparisons with 107 exclusions** and no pending inputs.

Stage 4.11.31 adds `tests14.dat`, `tests15.dat`, and `tests16.dat`. Iterative script data states handle escaped/double-escaped comments and nested script names without breaking physical preorder. After-body metadata, root comments, scripting-off iframe, and form-in-table behavior are covered by six new Brave fixtures. The supported inventory is **519 comparisons with 107 exclusions**, and all **58 Brave documents** have zero differences.

Stage 4.11.32 adds all 13 `tests17.dat` inputs with no new parser changes. Table/select insertion and trailing text match the pinned trees with physical preorder and deterministic packages. Every `tests17` case has an independent Brave fixture. The supported inventory is **532 comparisons with 107 exclusions**, and all **71 Brave documents** have zero differences.

Stage 4.11.33 adds `tests18.dat`. Plaintext transitions close scripting-off `noscript`, preserve template content, and relocate raw/select text before the correct following sibling while maintaining physical preorder. Five recovered cases have independent Brave fixtures, including an explicit scripting-off capture. The supported inventory is **565 comparisons with 110 exclusions**, and all **76 Brave documents** have zero differences.

Stage 4.11.34 adds `tests19.dat`. Ruby implied-end-tag handling, heading scope, early `</p>`, leading-comment head creation, plaintext formatting reconstruction, and `frameset-ok` recovery match the pinned oracle. Frameset replacement removes body descendants through bounded linear erasure. Fostered adoption refreshes moved node IDs and appends children before ancestor siblings, preserving physical preorder. Thirteen new Brave fixtures verify these behaviors. The supported inventory is **659 comparisons with 123 exclusions**, and all **89 Brave documents** have zero differences.

Stage 4.11.35 adds `tests20.dat`. Button end tags close through scope, option/optgroup starts close only current matching elements, form state survives table closure until a form end tag, and synthetic paragraphs in quirks-mode tables use foster insertion. Four recovered cases have independent Brave fixtures. The supported inventory is **708 comparisons with 138 exclusions**, and all **93 Brave documents** have zero differences.

Stage 4.11.36 adds `tests21.dat`. Its HTML CDATA-comment input matches without parser changes and has an independent Brave fixture; the other 22 records are explicit SVG/MathML namespace exclusions. The supported inventory is **709 comparisons with 160 exclusions**, and all **94 Brave documents** have zero differences.

Stage 4.11.37 adds all five `tests22.dat` and all five `tests23.dat` inputs without parser changes. Deep adoption chains, formatting reconstruction, and duplicate formatting attributes match the pinned trees with physical preorder and deterministic packages. Every input has an independent Brave fixture. The supported inventory is **719 comparisons with 160 exclusions**, and all **104 Brave documents** have zero differences.

Stage 4.11.38 adds `tests24.dat` with bounded lookups for `NotEqualTilde`, `ThickSpace`, `NotSubset`, and `Gopf`, including two-codepoint sequences and a non-BMP codepoint. Seven upstream comparisons match exactly. For `tests24#3`, the pinned tree expects an empty body while Brave preserves U+205F/U+200A as body text without a trailing newline; it is an explicit upstream/Chromium delta with `upstream_chromium_deltas=1`. All eight fixtures match Brave with zero differences. The supported inventory is **726 comparisons with 161 exclusions**, and all **112 Brave documents** have zero differences. Full named-entity coverage is not claimed.

Stage 4.11.39 adds all 26 `tests25.dat` inputs without parser changes. Void elements, explicit body handling, and keygen start/end recovery match the pinned trees with physical preorder and deterministic packages. Every input has an independent Brave fixture. The supported inventory is **752 comparisons with 161 exclusions**, and all **138 Brave documents** have zero differences.

Stage 4.11.40 adds `tests26.dat`. All 12 supported `nobr`, malformed-markup, and nested-button cases match without parser changes and have independent Brave fixtures; the other eight records are explicit SVG/MathML namespace exclusions. The supported inventory is **764 comparisons with 169 exclusions**, and all **150 Brave documents** have zero differences.

Stage 4.11.41 implements the complete WHATWG named-reference inventory in case `001188_html50_entities`: 2231 text and 2231 attribute comparisons with a sorted 10-byte-record lookup and exact Brave boundary parity.

Stage 4.11.42 recovers `tests6#47` through optional section 38 for public/system DOCTYPE identifiers. Case `001189_html50_doctype` verifies three packages and three Brave documents with zero differences. The tree inventory is **765 comparisons with 168 exclusions**, and all **150 existing Brave documents** retain zero differences.

## Execution and linear checks

The runner writes each source to an isolated platform/PID work directory and invokes the ordinary `athena_bake --semantic` pipeline. It independently reads expected trees from the `.dat` records and compares them with the actual baked DOM. It does not generate expected output from Athena.

Each supported package receives these checks:

- exact element names, canonical attributes, child order, and text placement;
- physical preorder and valid parent ranges;
- first/previous/next sibling links and exact subtree ends;
- a second bake with byte-identical output;
- a ten-second timeout per baker invocation.

The complete input inventory must equal supported plus pending plus excluded. A newly passing pending input fails the checked runner until the reviewed support list is updated. A supported mismatch or changed repeated output also fails. `--discover` provides the current labels and first differences for development without changing evidence.

## Reproduction

```sh
cmake --build build/vs26 --config Debug --target athena_bake --parallel 4
py -3 tools/html50_tree_evidence.py \
  --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug --output-on-failure \
  -R "athena_html50_tree_corpus$"
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. The public C99 ABI and binary package format are unchanged; matched package loading performs no parsing or DOM construction.
