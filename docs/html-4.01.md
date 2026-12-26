# HTML 4.01 profiles and table sections

## Revision and profile selection

Athena's HTML 4.01 profile targets the [W3C HTML 4.01 Specification](https://www.w3.org/TR/1999/REC-html401-19991224), Recommendation of 24 December 1999. `ATHENA_HTML401_ENABLED` is enabled by default and can be set to `0` to opt out. Select `html-profile html4.01`. Packages record HTML profile 4 and optional feature ID 36 (`ATHENA_FEATURE_HTML_4_01`). Existing package section layouts and feature IDs are unchanged.

The exact public identifier selects the document mode:

- Strict: `-//W3C//DTD HTML 4.01//EN`, with the 77-element pinned inventory.
- Transitional: `-//W3C//DTD HTML 4.01 Transitional//EN`, adding 14 legacy elements and their applicable presentation attributes.
- Frameset: `-//W3C//DTD HTML 4.01 Frameset//EN`, adding `FRAMESET`, `FRAME`, and `NOFRAMES`, and replacing the root `BODY` with `FRAMESET`.

Unknown or mismatched public identifiers are rejected. The reviewed DTD SHA-256 values are recorded in the shared evidence JSON: Strict `b286ff1eaa438fd4a8510000e0acb2e6568ecb8d1406157f509e957e6070f9cc`, Transitional `193c294dd5df542297dd8f6109916776f7ef274691a3cb98c9fcc7a4a00cfb49`, Frameset `5be98c2e61b4ebc90244cb8891c28764258406d0edbac56fc705dacaa2f56cef`.

The evidence is a historical spec-derived golden. It does not use modern Brave's HTML5 parser as an HTML 4.01 DTD oracle. Browser error recovery and the complete HTML5 quirks-mode algorithm remain in the corresponding later profiles.

## DOM, attributes, and forms

The offline parser builds an iterative preorder DOM with 16-bit IDs and subtree ranges. It handles supported omitted structure/end tags, raw `SCRIPT`/`STYLE`, `PLAINTEXT` through EOF, Latin-1 input and historical entities, and document-order `OPTION` traversal through `OPTGROUP`. `TBODY` is inserted for direct `TR` children of `TABLE`; it is a real DOM node with a bounded subtree.

Strict rejects deprecated elements and presentation attributes. Shared checks include core/i18n and applicable event attributes, unique IDs, control types, required `SCRIPT`/`STYLE TYPE`, `OPTGROUP LABEL`, `BDO DIR`, `PARAM NAME`, `IMG`/`AREA ALT`, `FORM ACTION`, `MAP NAME`, and the first `LEGEND` in `FIELDSET`. Event attributes are preserved as metadata; no JavaScript is executed.

`athena_html20_form_encode` accepts HTML 2.0, HTML 3.2, and HTML 4.01 semantic images through the same allocation-free caller-output API. The Strict fixture produces target `submit` and POST body `field=value&readonly=read&choice=Option&area=Text`, with four fields. Disabled controls, file input, disabled options, and options in disabled groups are excluded. Readonly values and the first enabled fallback option are retained. `BUTTON` is not submitted without an activation event.

## Table sections and rendering

`TABLE` validation covers `CAPTION?`, leading `COL`/`COLGROUP`, optional `THEAD`, optional `TFOOT`, and one or more nonempty `TBODY` sections. Captions cannot appear in row groups. `FRAME`, `RULES`, and `SCOPE` use enumerated lookup validation. Positive spans are bounded to 255 rows/columns, and a rowspan may not extend beyond its own section.

Each table is measured offline once per layout environment. A fixed 256-column occupancy array tracks active spans. Direct rows are visited once, section rows are visited in document order, and nested tables are measured independently. Visual group placement is `THEAD`, then all `TBODY` sections, then `TFOOT`; the source DOM order remains unchanged. Absolute group offsets do not disturb the original table-flow coordinates when a section box closes.

The Strict table uses 80% of a 640-pixel viewport, border 2, cellspacing 2, and cellpadding 2. Its outer size is 512×132, its top caption is 508 wide, and its two-row cell is 42 high: 20 + 20 + 2. The following row's first cell shares the second column with the first row's nonspanning cell. `COL`/`COLGROUP`, row groups, and frame elements do not create independent paint boxes.

The present implementation does not claim the complete CSS2 table algorithm, external frame document navigation, applet/script execution, mutable DOM behavior, or complete HTML 4.01 attribute/error-recovery conformance. Supported attributes and exact negative cases are enumerated in the case documentation.

## Executable evidence

Three deterministic packages and 640×480 RGBA8 outputs are committed:

| Profile | Package bytes | Package FNV-1a | RGBA FNV-1a | PNG bytes / FNV-1a |
| --- | ---: | --- | --- | ---: |
| Strict | 24,640 | `0x05E9714F` | `0xF6702265` | 5,045 / `0xFF860266` |
| Transitional | 8,512 | `0x4C391442` | `0x32DB6F45` | 3,261 / `0x95458DD9` |
| Frameset | 2,368 | `0x8CA04F76` | `0x17C860E5` | 2,044 / `0x3AD37954` |

Strict has 25 sections, 208 DOM nodes, 83 boxes, 61 text runs, 292 glyphs, 77 commands, and 29 batches. Transitional has 52 nodes, 17 boxes, 28 text runs, 151 glyphs, 29 commands, and two batches. Frameset has 19 nodes, five boxes, three text runs, nine glyphs, three commands, and one batch. Every package loads with one header read and one payload read.

Repeated builds, reordered manifests, and CRLF text inputs are byte-identical. The C++20 bake suite rejects 38 invalid documents plus malformed UTF-8 without producing output. C99, C++11, C++20, and physically disabled targets validate all three packages and the feature switch.

See [`tests/cases/001162_html401_profiles/README.md`](../tests/cases/001162_html401_profiles/README.md) for commands and pass criteria. `tools/html401_evidence.py --check` regenerates and compares every PNG, manifest, and the shared JSON from actual renderer output.
