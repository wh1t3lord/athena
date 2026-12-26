# HTML 2.0 forms and document structure

## Revision and profile

Athena's HTML 2.0 implementation targets [RFC 1866, *Hypertext Markup Language — 2.0*](https://www.rfc-editor.org/rfc/rfc1866.txt), November 1995, especially §§5.1–5.3 and 8.1–8.2. The reviewed RFC text has SHA-256 `fb868a2d946c25b621ee8afaa1cbf0e4d609ffc26f88bcd188f9684e9be7152c`.

The historical parser is enabled by default; define `ATHENA_HTML20_ENABLED=0` to opt out. Select `html-profile html2.0` in `.athbake`. The package records HTML profile 2 and optional feature ID 34 (`ATHENA_FEATURE_HTML_2_0`). A consumer can read precomputed sections without the historical text parser. Compiling textual HTML 2.0 requires the feature in the baker implementation.

This stage provides the RFC 1866 FORM data model, bounded document normalization, DTD-directed element/attribute checks, Latin-1 text, basic layout, paint, and reference rendering. The executable evidence is historical spec-derived evidence; a modern Brave render is not used as an HTML 2.0 parser oracle. Later HTML profiles and the broader test corpora remain separate roadmap items.

## Linear document pipeline

The offline normalizer supplies omitted `HEAD` and `BODY` structure for the supported old-style documents and then uses the common iterative tokenizer. The DOM is stored in preorder with 16-bit parent/sibling/subtree indices. The parser supports the HTML 2.0 element lookup, EMPTY elements, and optional end tags for `HTML`, `HEAD`, `BODY`, `P`, `LI`, `DT`, `DD`, and `OPTION`. It does not recurse or build a pointer-based tree.

Accepted declarations are `<!DOCTYPE HTML>` and these exact public identifiers:

```text
-//IETF//DTD HTML 2.0//EN
-//IETF//DTD HTML 2.0 Level 1//EN
-//IETF//DTD HTML 2.0 Strict//EN
-//IETF//DTD HTML 2.0 Strict Level 1//EN
```

Level 1 rejects FORM controls. Strict modes reject `XMP`, `LISTING`, and `PLAINTEXT`. Unknown declarations, missing required structure, duplicate anchors, nested anchors/forms, malformed raw end tags, and unsupported input types fail before an output package is written. `TITLE` and `TEXTAREA` raw-end scanning accepts the same case-insensitive names and whitespace before `>` as the main tokenizer; comments accept whitespace between `--` and `>`.

Input bytes are interpreted as ISO Latin-1 and stored as UTF-8. HTML 2.0 named and numeric character references are checked through the historical table. Unsupported entities, zero, references above 255, embedded NUL, and malformed input are rejected. Duplicate attributes, unknown attributes, invalid numeric values, missing required `SRC`, `NAME`, `ROWS`, `COLS`, `N`, `CONTENT`, and invalid FORM methods/encodings are rejected by bounded lookup checks.

The supported scope is not a general SGML parser or an HTML5 error-recovery engine. Interactive search, URI fetching, arbitrary image decoding, scripting, mutable forms, and modern browser navigation are separate facilities.

## FORM initial state and C99 encoding

```c
athena_html20_form_request_t request;
char output[2048];
athena_status_t status = athena_html20_form_encode(
    &semantic, form_node, ATHENA_HTML20_FORM_METHOD_POST,
    output, (uint32_t)sizeof(output), &request);
```

`athena_html20_form_encode` reads a validated HTML 2.0 semantic image and writes into caller storage. It performs no allocation, network request, source parsing, or DOM mutation. The target/body views borrow `output`; other text views borrow the loaded package. The output must remain alive while those views are used.

- `ACTION` is used when present. Otherwise the first document `BASE` is used, then the document's logical source path. The API returns a byte-counted target; general URI resolution and transport belong to the host.
- GET appends `?` and the urlencoded data. POST returns the target separately from the body and sets `application/x-www-form-urlencoded` as the content type.
- Text, password, hidden, checked checkbox, selected radio, `TEXTAREA`, and selected `OPTION` values appear in document order. Empty values are retained.
- With no `CHECKED` radio in a same-named FORM group, the first radio is selected. Group lookup covers nested controls through the linear subtree, not only direct children.
- With no `SELECTED` option, the first option is selected. `MULTIPLE` emits each selected option; single selection emits the first selected option. `VALUE` overrides option content for submission.
- Unchecked choices, submit, reset, and image-submit controls are omitted from this initial-state data set. A host that implements activation must provide the activated submit/image state separately in a later mutable-form API.
- Spaces become `+`, non-alphanumeric bytes outside the retained URL-safe set use uppercase `%HH`, and line breaks become `%0D%0A`. `field_count` is 16-bit; insufficient output storage returns `ATHENA_STATUS_OUT_OF_MEMORY` without an unbounded temporary allocation.

The RFC questionnaire POST body is:

```text
name=&gender=male&family=&other=&flavor=Peach+and+Orange%0D%0A&password=secret&nickname=
```

The expanded BASE-fallback fixture produces:

```text
q=a+b%26c&token=H&enabled=yes&multi=a&multi=B%0D%0A&lines=one%0D%0Atwo
```

Its GET target is `http://host/base?` followed by the same bytes. Its POST target is `http://host/base`. These exact values are asserted by C99, C++11, and C++20 consumers. Calling the API for a different HTML profile returns `ATHENA_STATUS_PROFILE_MISMATCH`; compiling it out returns `ATHENA_STATUS_NOT_COMPILED`.

## Basic visual profile

Metadata and hidden inputs create no layout box. Text/password values use the bounded reference font; password emits one `*` glyph per Unicode scalar in its initial value. An empty text input has no value run. Checkbox/radio controls expose checked state through grayscale backgrounds and do not draw their `VALUE` as an internal label. Submit/reset use their `VALUE` or type as a compact label.

`SELECT` displays its first selected option, or the first option when none is selected. Presentation whitespace collapses, while the original option text used for form encoding remains unchanged. `TEXTAREA` uses `COLS` and `ROWS` for its basic dimensions and turns line breaks into line transitions. `INPUT SIZE` controls the basic field width. Exact widgets, scrolling, focus, and editing require the later interaction work.

Control-generated text runs use `ATHENA_LAYOUT_TEXT_CONTROL`: their `node_index` identifies an `INPUT` or `SELECT` element and their `text_id` identifies the visible label/value. Ordinary runs continue to identify TEXT nodes. Package validation accepts this flag only for the matching HTML 2.0 optional feature and rejects it elsewhere.

RGBA8 colors use `0xRRGGBBAA`. Default text is opaque black; checked/unchecked choices are dark/light gray and text controls use a light-gray background. The deterministic 5×7 font and geometry are Athena's documented basic visual profile, not a claim about the typography of a historical browser.

## Binary and rendering evidence

The main package is **10,240 bytes**, FNV-1a **`0xBE6355F4`**, with 23 sections, 65 DOM nodes, 26 boxes, 33 text runs, 132 glyphs, 45 commands, and 21 batches. Its 640×480 RGBA8 output has FNV-1a **`0x34870B45`**.

The expanded package is **3,776 bytes**, FNV-1a **`0x11F8EDEC`**, with 23 sections, 30 DOM nodes, 8 boxes, 5 text runs, 22 glyphs, 10 commands, and 8 batches. Its RGBA8 output has FNV-1a **`0xC8D915C5`**.

Each self-contained package loads with one header read and one payload read. Semantic/layout/paint access does not rebuild the DOM, reflow the document, recreate batches, or fix pointers. Repeated builds, reordered manifests, and CRLF input produce byte-identical output. The rejection matrix covers 26 invalid documents plus malformed UTF-8 and verifies that rejected inputs create no package.

See [`tests/cases/001160_html20_forms/README.md`](../tests/cases/001160_html20_forms/README.md) for commands, exact PNG hashes, and pass criteria. `tools/html20_evidence.py --check` regenerates the JSON, manifests, and PNG files from actual reference RGBA output. `tools/check_manifests.py` validates their pinned identities.
