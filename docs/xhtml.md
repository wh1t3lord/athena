# XHTML 1.0 and XHTML 1.1

## Revisions and feature switches

Athena targets [XHTML 1.0 Second Edition](https://www.w3.org/TR/2002/REC-xhtml1-20020801) and [XHTML 1.1 Second Edition](https://www.w3.org/TR/2010/REC-xhtml11-20101123). `ATHENA_XHTML_ENABLED` is enabled by default and can be set to `0` to remove XHTML behavior physically. Select `html-profile xhtml1.0` or `html-profile xhtml1.1` in an offline bake manifest. Packages retain their existing 64-byte header and section layouts, record HTML profile 5 or 6, and set optional feature ID 41 (`ATHENA_FEATURE_XHTML`). `athena_config_create()` enables the compiled feature; `athena_config_set_feature()` controls its runtime configuration bit.

XHTML 1.0 accepts these exact public/system identifier pairs:

- Strict: `-//W3C//DTD XHTML 1.0 Strict//EN` and `http://www.w3.org/TR/xhtml1/DTD/xhtml1-strict.dtd`.
- Transitional: `-//W3C//DTD XHTML 1.0 Transitional//EN` and `http://www.w3.org/TR/xhtml1/DTD/xhtml1-transitional.dtd`.
- Frameset: `-//W3C//DTD XHTML 1.0 Frameset//EN` and `http://www.w3.org/TR/xhtml1/DTD/xhtml1-frameset.dtd`.

XHTML 1.1 accepts `-//W3C//DTD XHTML 1.1//EN` and `http://www.w3.org/MarkUp/DTD/xhtml11.dtd`. The root must have `xmlns="http://www.w3.org/1999/xhtml"`. DTD identifiers are matched offline; package loading performs no DTD retrieval or external entity I/O.

Official DTD/module sources are extracted by `tools/spec_inventory.py` into the build cache with URL sidecars. XHTML 1.0 has 77 Strict elements, Transitional adds 14, and Frameset adds three. XHTML 1.1 has 83 elements: the Strict-compatible 77 plus `ruby`, `rbc`, `rtc`, `rb`, `rt`, and `rp`. Legacy presentation/frames elements and XHTML 1.1 `target`/applicable `name` attributes are rejected. Main DTD SHA-256 values are pinned in `tests/cases/001168_xhtml_profiles/golden/xhtml-v1.json`.

Evidence is specification-derived. Modern Brave's HTML5 recovery parser is not an XML/DTD conformance oracle.

## Bounded XML construction

The offline baker contains an iterative XML tokenizer/tree builder. It uses a 256-entry stack, 16-bit node/string/attribute indices, 32-bit source byte offsets, a shared bounded scratch vector, and the existing linear preorder DOM. Element and attribute names are case-sensitive and must use the profile's lowercase lookup entries. Namespace-prefix extension documents and custom DTD internal subsets are rejected.

The parser supports UTF-8 with optional BOM, XML 1.0 declarations, non-reserved processing instructions, comments without internal `--`, CDATA sections, and both `/>` and explicit empty-element end forms. It enforces:

- exact public/system identifiers and the required root namespace;
- one root element, proper nesting, and required end tags for every non-self-closed element;
- quoted attribute values, unique attribute names, and full boolean values such as `disabled="disabled"`;
- XML character ranges, rejection of NUL/form feed/surrogates/noncharacters, and valid UTF-8;
- `apos`, the five predefined XML entities, lowercase hexadecimal/decimal character references, and the sorted HTML/XHTML named-entity lookup;
- CDATA for `SCRIPT`/`STYLE`, including literal `<`, and rejection of raw `]]>` text;
- XML line-end handling through the deterministic source normalizer, attribute whitespace replacement, and non-CDATA language/ID trimming/collapse;
- unique nonempty `id` values, and `xml:lang` priority over `lang` through `athena_dom_language`;
- deep `a`, `pre`, `button`, `label`, and `form` exclusions from the XHTML content models/Appendix B.

XHTML 1.1 simple Ruby (`RB`+`RT`, with optional `RP` fallback) and complex `RBC`/`RTC` forms are validated. `rbspan` must be a positive number. Legacy raw-text recovery and HTML optional-end insertion are not applied.

The general C99 from-memory compiler retains its separately documented source-subset contract. XHTML documents are compiled through the offline baker into the same versioned ATHB representation. A matched binary load does not invoke XML parsing or build a DOM.

## Tables, forms, and rendering

Explicit `TBODY`, `THEAD`, and `TFOOT` retain their source DOM order and the shared offline visual table layout. Direct `TR` children are permitted by the DTD and remain direct children: no synthetic `TBODY` is inserted. Mixing direct rows with `TBODY` sections, empty tables, and rows without cells is rejected. Table spans and nested tables use the existing bounded grid implementation.

`athena_html20_form_encode` accepts XHTML 1.0 and 1.1 semantic images through the same allocation-free caller-output API. The Strict fixture returns four fields in `field=value&readonly=read&choice=Option&area=Text`; the XHTML 1.1 fixture returns `field=value`. Disabled controls/options and file input are excluded according to the existing initial-state rules. Event attributes remain metadata; no script is executed.

Reference rendering consumes the precomputed layout and paint sections. Self-contained packages require one header read and one aligned payload read. Semantic, layout, and paint opening performs validation and direct-view setup only.

## Executable evidence

| Profile | Package bytes | Package FNV-1a | RGBA FNV-1a | PNG bytes / FNV-1a |
| --- | ---: | --- | --- | ---: |
| XHTML 1.0 Strict | 25,600 | `0x687490CA` | `0x0A404765` | 5,128 / `0xB16F8F4B` |
| XHTML 1.0 Transitional | 7,808 | `0x69B76149` | `0x1B157F65` | 3,046 / `0xC81B6D4B` |
| XHTML 1.0 Frameset | 2,368 | `0x4DEB6CF1` | `0x17C860E5` | 2,044 / `0x3AD37954` |
| XHTML 1.1 | 9,344 | `0x6CDB8243` | `0x31691CB5` | 3,146 / `0xC861CE81` |

Strict has 25 sections, 205 DOM nodes, 82 boxes, 71 text runs, 306 glyphs, 87 commands, and 29 batches. Transitional has 53 nodes, 17 boxes, 24 runs, 117 glyphs, 25 commands, and two batches. Frameset has 17 nodes, five boxes, three runs, nine glyphs, three commands, and one batch. XHTML 1.1 has 71 nodes, 33 boxes, 24 runs, 84 glyphs, 30 commands, and 13 batches. All decoded outputs are 640×480 RGBA8 with zero regeneration tolerance.

C99, C++11, C++20, and physically disabled targets cover all packages and feature switches. Repeated builds, reversed manifests, and CRLF sources are byte-identical. The bake test rejects 60 malformed documents plus malformed UTF-8 and verifies explicit empty-end forms and optional `LINK/@href`, form-control names, `PARAM/@name`, and `FIELDSET` content. `tools/xhtml_evidence.py --check` regenerates all PNGs, manifests, and shared JSON from actual renderer output.

The current rendering grammar and basic table/layout model are documented separately; this profile does not claim the complete CSS2 table algorithm, JavaScript execution, mutable DOM behavior, external frame navigation, custom DTD/schema resolution, or namespace-prefix extension document types.

See [`tests/cases/001168_xhtml_profiles/README.md`](../tests/cases/001168_xhtml_profiles/README.md) for exact commands and pass criteria.
