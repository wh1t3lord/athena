# Athena semantic image

## Scope and status

The semantic image is an optional, deterministic, offline representation of document structure and CSS source tables. It is loaded through direct views after the package's two-read sequence. Loading does not parse HTML/CSS, allocate nodes, fix serialized pointers, or perform layout and paint.

The semantic layer itself does not implement complete HTML tree construction, CSS cascade, computed styles, or rendering. The separate bounded basic layout profile computes a limited cascade and geometry offline; its records and restrictions are specified in [`layout-image.md`](layout-image.md). Complete HTML/CSS conformance and painting belong to later stages.

The implementation uses the default-on `ATHENA_SEMANTIC_ENABLED` and `ATHENA_PACKAGE_LOADER_ENABLED`; define either to `0` to opt out. The compiled feature has stable bit ID 25. `athena_bake --semantic` independently enables semantic generation for an invocation. Packages without semantic data retain their existing bytes and behavior.

## Sections and record layouts

Semantic sections use optional section flags and `ATHENA_PACKAGE_SECTION_VERSION` 1. The required feature bitmap advertises semantic support to readers. Existing IDs, strides, and packages are unchanged.

| Section | ID | Record | Size |
| --- | ---: | --- | ---: |
| `DOM` | 1 | `athena_dom_node_t` | 24 bytes |
| `CSS` | 2 | `athena_css_rule_t` | 16 bytes |
| `STRINGS` | 3 | UTF-8 byte pool | compact |
| `STRING_TABLE` | 16 | `athena_interned_string_t` | 8 bytes |
| `DOM_ATTRIBUTES` | 17 | `athena_dom_attribute_t` | 8 bytes |
| `CSS_SELECTOR_PARTS` | 18 | `athena_css_selector_part_t` | 16 bytes |
| `CSS_DECLARATIONS` | 19 | `athena_css_declaration_t` | 8 bytes |
| `CSS_LOOKUP` | 20 | `athena_css_lookup_t` | 8 bytes |
| `DOM_ID_LOOKUP` | 21 | `athena_dom_id_lookup_t` | 4 bytes |
| `CSS_CLASS_NAMES` | 22 | 16-bit string ID | 2 bytes |

A string record contains a 32-bit offset into the pool, a 16-bit byte length, and a zero reserved field. The table is sorted by unsigned UTF-8 bytes and contains no duplicates. Multiple documents, attributes, text nodes, and CSS records share the same entry for equal strings. No string is required to have a trailing null byte.

## Linear DOM

Each HTML source produces one document root. Roots follow canonical document IDs, and every document's nodes are contiguous in preorder. A node contains only 16-bit values:

- interned name and text IDs;
- parent, first child, next/previous sibling;
- exclusive `subtree_end` for constant-time subtree views;
- first attribute and attribute count;
- document ID, HTML source index, and kind/self-closing bit flags.

`athena_dom_subtree` returns a direct preorder range without traversal. Child and sibling iteration follows indices without recursion. Attribute records are contiguous per node and sorted by folded name; duplicate folded names are rejected. `DOM_ID_LOOKUP` is sorted by value string ID and then node index.

Validation checks every link, parent/child range, sibling chain, subtree end, attribute range, ID reference, document/source association, string reference, and reserved field. HTML element and attribute names must already be ASCII-lowercase.

## CSS source tables

Rules preserve source order within each canonical CSS source. A rule references its selector text, source index, selector-part range, and declaration range.

The supported selector grammar is a sequence of compounds separated by descendant whitespace. Each compound supports a type name or `*`, one `#id`, and any number of `.class` components. Class names are stored in a sorted per-part table. The lookup table is sorted by string ID, kind, rule index, and part index. Tag names use ASCII folding for lookup; IDs and classes remain case-sensitive.

Declarations preserve source order and contain property/value string IDs plus independent `IMPORTANT` and `CUSTOM_PROPERTY` bit flags. Non-custom property names are lowercase; custom property names preserve case. Values remain raw UTF-8 after outer whitespace and a trailing important marker are removed. Nested function parentheses/brackets, quoted strings, escapes, and comments are respected when finding declaration boundaries.

This is a source semantic table, not a cascade or computed-style result.

## Offline grammar and limits

The initial bounded HTML parser supports a single explicit document element per HTML source, nested elements, the standard void elements used by HTML, explicit closing tags, comments, doctypes, quoted/unquoted attributes, and UTF-8 text. It decodes the five predefined XML/HTML entities and numeric character references. Input must be valid UTF-8 without null bytes.

The bounded parser currently requires balanced explicit structure. It does not infer optional tags, implement HTML adoption-agency behavior, parse scripting raw-text states, or provide the complete named-entity inventory. Unsupported or malformed input returns a status and produces no output package.

The offline builder uses bounded 16-bit vectors and a 256-entry open-element stack. It supports at most 65,535 records per semantic table and 65,535 pooled string bytes in this stage. Limits are reported explicitly; there is no truncation or unbounded growth. Chunked residency and larger documents belong to the streaming stage.

## Runtime API and complexity

`athena_semantic_open` initializes a caller-owned `athena_semantic_image_t` containing direct section views. It validates the package and semantic graph once, without allocating. The package and its payload must outlive the image and all returned views/strings.

- String lookup: `O(log strings)` comparisons.
- Document root and ID lookup: `O(log nodes)` and `O(log IDs)`.
- CSS lookup: `O(log lookup entries)` plus the returned match count.
- Subtree, selector-part, and declaration ranges: constant-time view construction after validation.

All returned records are copied to caller storage or exposed as bounded views. Runtime APIs never modify the package. `ATHENA_SEMANTIC_ENABLED=0` returns `ATHENA_STATUS_NOT_COMPILED` from `athena_semantic_open`; lookup helpers return zero.

## Determinism and compatibility

The builder interns strings through sorted lookup while retaining stable temporary IDs. A single final permutation remaps semantic records to the sorted string table. Sources, sections, attributes, classes, ID entries, and CSS lookup entries are canonicalized before writing.

Test `000034_semantic_image` pins a 2,624-byte package with FNV-1a `0x9AD323B7`. Test `000035_semantic_cli` proves that repeated and reverse-order real CLI invocations reproduce it exactly. The original compatibility golden remains unchanged.

New semantic data belongs in parallel optional sections or independent bit flags. Existing record strides, field meanings, and numeric IDs are stable. Incompatible changes require the documented offline migration process rather than runtime major migration.
