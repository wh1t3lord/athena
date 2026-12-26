# HTML 1.0 draft profile

## Revision and scope

Athena's HTML 1.0 profile is based on [Hypertext Markup Language, `draft-ietf-iiir-html-01`](https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt), June 1993, document version 1.2, including the SGML DTD in that publication. Reviewed source SHA-256: `77e9ffd0d0433da9e4f7c525c6ed7f204ad804d877063e3c8eceaca09d1c8908`.

The implementation is an offline, bounded profile for document UI rendering. It covers the draft's 44 declared elements in the pinned inventory, DTD attributes and content models, old-style documents, Latin-1 text, linear DOM access, document references, basic layout, paint, and reference rendering. It does not use a modern HTML parser with a historical label.

Enable the offline parser with:

```cpp
// Enabled by default; opt out with:
#define ATHENA_HTML10_ENABLED 0
#define ATHENA_IMPLEMENTATION
#include "athena.h"
```

The baker must also enable its normal semantic/layout/paint features. Select `html-profile html1.0` in `.athbake` or `--html-profile html1.0` on the command line. The package stores HTML profile 1 and optional feature ID 32 (`ATHENA_FEATURE_HTML_1_0`). The optional marker lets a consumer without the offline HTML parser open already-computed binary sections. Producing an HTML 1.0 package from text requires the compile-time parser feature.

## Linear processing contract

HTML tokenization, DTD validation, string interning, DOM construction, CSS association, layout, paint, resource linking, and batch formation happen offline. The resulting package has a fixed 64-byte header followed by aligned sections containing offsets and 16-bit indices rather than pointers.

A self-contained package is loaded with one header read and one payload read. `athena_semantic_open`, `athena_layout_open`, `athena_paint_open`, and the DOM/CSS/resource accessors create bounded views over that storage. They do not reconstruct the DOM, shape text, reflow boxes, or create batches. Trees are stored in preorder with parent/sibling links and exclusive subtree ends; tests traverse them without recursion.

The reference fixture contains 121 DOM nodes, 45 boxes, 43 text runs, 297 glyphs, 49 commands, and 12 batches in 17,024 bytes across 25 sections. Its source and rendering hashes are listed in [`tests/cases/001157_html10_draft/golden/manifest.txt`](../tests/cases/001157_html10_draft/golden/manifest.txt).

## Element and content-model profile

The element set is:

```text
a address b base blockquote body cite code dd dfn dir dl dt em
h1 h2 h3 h4 h5 h6 head html i img isindex kbd key li link listing
menu nextid ol p plaintext pre samp strong title tt u ul var xmp
```

The following DTD rules are implemented by compact lookup functions:

| Context | Accepted element children |
| --- | --- |
| Document | One explicit `HTML`, or an implied `HTML` for old-style input |
| `HTML` | `HEAD`, `BODY`, old-style head/body content, `PLAINTEXT` |
| `HEAD` | `TITLE?`, `ISINDEX?`, `NEXTID?`, `LINK*`, `BASE?`; order-independent, with uniqueness for singleton elements |
| `BODY` | Body structure, headings, lists, `A`, `IMG`, character highlighting, and character data |
| `H1`–`H6` | Nonempty hypertext: `A`, `IMG`, inline highlighting, and character data |
| `A` | `IMG`, inline highlighting, and character data; nested `A` is rejected |
| Inline highlighting | Character data only |
| `DL` | `DT`, `DD`, `P`, hypertext, and character data |
| `UL`, `OL` | Nonempty `LI`, `P`, hypertext, or character data |
| `DIR`, `MENU` | Nonempty `LI`, hypertext, or character data |
| `BLOCKQUOTE`, `ADDRESS` | Nonempty hypertext, `P`, or character data |
| `PRE` | Nonempty character data, inline highlighting, `A`, or `P`; `IMG` and paragraph-formatting blocks are rejected |
| `XMP`, `LISTING` | CDATA through the matching end tag |
| `PLAINTEXT` | EMPTY marker; the rest of the file is retained as raw text |

`P`, `DT`, `DD`, `LI`, and `PLAINTEXT` retain the historical EMPTY behavior. `ISINDEX`, `NEXTID`, `LINK`, `BASE`, and `IMG` are also EMPTY. The parser does not apply HTML5 implied end tags or foster parenting.

Attribute lookups implement:

| Element | Attributes and validation |
| --- | --- |
| `A`, `LINK` | `NAME`, `HREF`, `REL`, `REV`, `URN`, `TITLE`, `METHODS`; `NAME` is NMTOKEN |
| `BASE` | Optional `HREF` |
| `IMG` | Optional `SRC`; a present reference must resolve to a declared resource |
| `NEXTID` | Required `N` with NAME syntax |
| `PRE` | Optional `WIDTH` with NUMBER syntax |
| `UL`, `OL`, `DIR`, `MENU` | Optional `COMPACT` |

Anchor `NAME` values are unique within a document. Duplicate attributes and unknown attributes are rejected. Attribute and tag names are ASCII case-insensitive; attribute values remain case-sensitive.

## Text and encoding

The draft specifies ASCII or ISO Latin-1 source bytes. The offline decoder expands bytes `0x80`–`0xFF` to their corresponding Unicode code points and stores valid UTF-8. Raw UTF-8 input is not substituted for this historical encoding rule.

All 65 named entity mappings in the reviewed DTD tables are supported, together with `&quot;`, decimal references, and hexadecimal references. Numeric values must be in `1..255`; zero and larger values are rejected. Undeclared entities are errors. `&apos;` is not declared by this draft and is rejected in this profile.

The semantic DOM stores text as UTF-8. The reference glyph backend uses its bounded 5×7 font and marks unsupported scalar values as fallback glyphs; Latin-1 decoding is tested independently of raster coverage.

## Historical layout defaults

Metadata (`HEAD`, `TITLE`, `ISINDEX`, `NEXTID`, `LINK`, `BASE`) has no paint box. `A`, `IMG`, and character-highlighting elements are inline. Document structure, headings, lists, quotations, addresses, and preformatted blocks are block boxes.

Repeated ASCII spaces are retained. Preformatted line boundaries are preserved, except one immediately after an opening tag or before a closing tag. Horizontal tabs advance to the next 8-column stop. Ancestor lookup is bounded and iterative, so inline elements nested in `PRE` retain fixed-width behavior.

`P` has a 16 px vertical margin in the 16 px reference environment, except inside `PRE`, where it acts as a line break without that margin. `XMP`, `LISTING`, and `PLAINTEXT` preserve raw text, including a literal `&lt;` sequence; `TITLE` expands character references. `PLAINTEXT` continues through EOF and includes an EOF newline when present. Raw markup in these text modes is not reinterpreted as elements. Comments accept whitespace between their closing `--` and `>`.

The draft leaves several presentation details to the renderer. Athena's 16 px base size, 5×7 reference font, exact box metrics, and fallback glyph are therefore profile choices recorded by the golden, not claims about a universal historical browser appearance. CSS1 declarations in the fixture are a basic integration input; full CSS1 behavior belongs to stage 5.1.

## Images and navigation

A present `IMG SRC` is resolved during baking to a source declared by the manifest. RGBA4 supplies one pixel with intrinsic dimensions 1×1. The bounded 58-byte, 24-bit, 1×1 BMP profile is supported when BMP is compiled. The test's RGBA4 pixel is checked after alpha blending over the background. A missing resource fails the bake; omitted `SRC` is valid and emits no image command. Arbitrary codecs and external-runtime images without offline intrinsic metadata are outside this profile slice.

`BASE`, `LINK`, and `A` attributes are preserved in the DOM. The navigation test uses two HTML documents and a manifest `reference` record, then verifies `athena_package_document_navigate`, source mappings, both DOM roots, and the absent reverse edge. Network retrieval, interactive activation, and general URI resolution against `BASE` are host-application responsibilities. No network operation occurs during package loading or rendering.

`ISINDEX` and `NEXTID` have their historical DOM/metadata behavior. An interactive search interface and editor ID allocation are application features and are not fabricated by the renderer. DOM mutation and scripting are handled by their later planned stages.

## C99 access and boundaries

Consumers use the existing bounded C99 API: `athena_dom_document_root`, `athena_dom_node`, `athena_dom_subtree`, `athena_dom_attribute_find`, `athena_semantic_string`, `athena_package_document_navigate`, and resource view/read functions. Handles are 16-bit indices; text uses byte-counted `athena_text_view_t`, so C++20 `char8_t` does not enter the ABI.

This profile deliberately has explicit limits: it is not a general SGML implementation, modern browser recovery engine, network stack, interactive forms implementation, arbitrary image decoder, mutable DOM, or script host. Unsupported behavior returns a status or is rejected during baking rather than silently producing a misleading package.

## Reproduce the evidence

See [`tests/cases/001157_html10_draft/README.md`](../tests/cases/001157_html10_draft/README.md) for exact commands and pass criteria. The generated files are:

- `golden/html10-v1.athb` — deterministic semantic/layout/paint/resource package;
- `golden/html10-v1.json` — machine-readable element and behavior coverage;
- `golden/html10-v1.png` — 640×480 reference output;
- `golden/manifest.txt` — package, RGBA, PNG, and profile hashes.

`tools/html10_evidence.py --check` regenerates and compares the metadata from the pinned package and actual RGBA output. `tools/generate_feature_registry.py --check` verifies all linked registry records. `tools/check_manifests.py` validates package hashes, source provenance, section counts, decoded pixels, evidence links, committed solutions, and previous goldens.
