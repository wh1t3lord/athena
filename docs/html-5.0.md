# HTML 5.0 tokenization and tree construction

## Scope and feature switches

Stage 4.6.1 targets [W3C HTML 5.0](https://www.w3.org/TR/2014/REC-html5-20141028/), Recommendation of 28 October 2014. `ATHENA_HTML50_ENABLED` is enabled by default and can be set to `0` for physical removal. The offline baker accepts `html-profile html5.0`. Packages retain the existing 64-byte header and section layouts, record HTML profile 7, and set optional feature ID 42 (`ATHENA_FEATURE_HTML_5_0`). `athena_config_create()` enables the compiled feature; `athena_config_set_feature()` controls its configuration bit.

The full HTML 5.0 element inventory contains 101 names. `tools/spec_inventory.py` extracts it from the pinned W3C single-page source. This stage implements tokenization and tree construction; it does not declare complete HTML 5.0, CSS, fragment-parsing, form-validation, canvas, navigation, media playback, or scripting conformance. Those behaviors remain explicitly pending in `TASKS.md` and the feature registry.

## Streaming tokenizer

The baker consumes one token at a time. It uses tag/attribute states, comment and DOCTYPE tokens, RCDATA, RAWTEXT, and PLAINTEXT. No token array is built. Attribute names are folded to lowercase and duplicate attributes keep the first value. Non-void self-closing syntax does not close an HTML element; void elements retain their flags. Attribute ownership and ranges are assigned during node insertion, including foster and formatting-reconstruction paths.

Text tokens are decoded through the shared named/numeric entity pipeline. `TITLE` and `TEXTAREA` use RCDATA entity handling, raw end-tag matching is ASCII case-insensitive, `SCRIPT`/`STYLE` preserve raw text, and PLAINTEXT preserves apparent end tags without entity decoding. Invalid numeric scalar values become U+FFFD. Malformed UTF-8 and embedded NUL are rejected. HTML parse recovery is iterative and does not use XML well-formedness errors.

## Linear tree construction

The tree builder maintains a 256-entry open-element stack, a 64-entry foster stack, and a 32-entry active-formatting stack. It creates implied `HTML`/`HEAD`/`BODY`, handles optional end tags and direct table rows, creates real `TBODY` records, and merges adjacent text nodes. `CAPTION` has its own mode and does not send caption text to the foster parent.

Foster content is inserted before the current table by moving preorder records and updating parent, sibling, subtree, attribute, open-stack, and foster indices. No serialized pointers are needed. Active formatting is reconstructed before text and inline starts, not unconditionally after end tags. This covers the reviewed `<b><i></b></i>` recovery and formatting attributes without claiming the full adoption-agency corpus.

Binary packages preserve the same preorder DOM, strings, CSS records, layout boxes, glyph runs, paint commands, and batch records as the other profiles. Matched loading performs one header read and one aligned payload read, without tokenization, tree building, pointer fixups, or initial allocations.

## Brave DOM oracle

`tools/capture_brave.py --dom` captures an actual browser tree through `Runtime.evaluate`. The pinned browser is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. `tools/html50_dom.py` compares this tree with the baked Athena preorder:

- all 101 inventory elements are checked by the C99/C++11/C++20 consumers;
- implied structure, entity replacement, duplicate attributes, non-void self-closing syntax, raw text, formatting recovery, `TBODY`, and foster order are checked structurally;
- whitespace-only text nodes and comment/DOCTYPE node kinds are excluded from canonical comparison;
- template children are read from the browser's `template.content`.

All four documents have **zero canonical DOM differences**. Actual browser metadata is committed in `golden/browser-*.json`; the comparison is reproducible without a browser or network. Browser pixel parity is not claimed.

## Executable evidence

| Fixture | Package bytes | Package FNV-1a | RGBA FNV-1a | PNG bytes / FNV-1a |
| --- | ---: | --- | --- | ---: |
| Index | 25,856 | `0xFE1A2457` | `0x5F474A15` | 3,861 / `0x8AAF054F` |
| Implied | 2,048 | `0xDB6D3B41` | `0xE97FB9D5` | 2,042 / `0x1D2F241D` |
| Recovery | 3,776 | `0x2B0D1301` | `0x4BF99BA5` | 2,069 / `0x9902FAF0` |
| Tokens | 3,136 | `0x1C9B378F` | `0x9071C7E5` | 2,205 / `0xBC62890F` |

Index has 25 sections, 180 nodes, 104 boxes, 70 text runs, 335 glyphs, 70 commands, and one batch. Implied has seven nodes, three boxes, seven runs, 11 glyphs, seven commands, and one batch. Recovery has 26 nodes, 15 boxes, six runs, 11 glyphs, six commands, and one batch. Tokens has 12 nodes, six boxes, 12 runs, 36 glyphs, 12 commands, and one batch. Every decoded output is 640×480 RGBA8 with zero regeneration tolerance.

Stage 4.11.19 preserves trailing whitespace after `</html>` in the existing body, matching the HTML5 after-after-body rule and the corresponding Brave body tail. The index and recovery packages gain one text node each; their layout, glyphs, commands, and decoded RGBA remain identical.

Repeated builds, reversed manifests, and CRLF sources are deterministic. Recovery inputs are accepted; malformed UTF-8 and embedded NUL are rejected. C99, C++11, C++20, and physically disabled targets cover all four packages and feature switches. `tools/html50_evidence.py --check` regenerates PNGs, manifests, and shared JSON from actual reference-renderer output.

Stages 4.6.2.x add [initial forms](html-5.0-forms.md), [advanced values](html-5.0-input-values.md), [constraints](html-5.0-constraints.md), [patterns](html-5.0-pattern.md), [activated submission](html-5.0-activated-forms.md), [caller snapshots](html-5.0-form-snapshots.md), [control layout/paint](html-5.0-controls.md), and [media source/resource behavior](html-5.0-media.md), and [upstream tokenizer differential](html-5.0-tokenizer.md), and [basic adoption agency](html-5.0-adoption.md). Expanded tree construction, complete adoption-agency coverage, media playback, and full UA stylesheet/browser rendering remain pending. See [`tests/cases/001169_html50_parser/README.md`](../tests/cases/001169_html50_parser/README.md) for commands and pass criteria.
