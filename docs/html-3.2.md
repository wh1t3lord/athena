# HTML 3.2 tables and legacy presentation

## Revision and profile

Athena's HTML 3.2 profile targets the [W3C HTML 3.2 Reference Specification](https://www.w3.org/TR/REC-html32), Recommendation of 14 January 1997. The reviewed source has SHA-256 `61e75644c6351f93fd5f8b0d4e92fbcd93686b8cdf5b3a5fe70a44155b9ff27d`.

`ATHENA_HTML32_ENABLED` is enabled by default and can be set to `0` to opt out. Select `html-profile html3.2`. Packages record HTML profile 3 and optional feature ID 35 (`ATHENA_FEATURE_HTML_3_2`). Existing package section layouts and older feature IDs are unchanged.

The offline parser handles all 70 elements in the pinned inventory, including tables, legacy font/presentation elements, image maps, APPLET/PARAM, and raw STYLE/SCRIPT placeholders. It supports the exact `-//W3C//DTD HTML 3.2//EN` declaration, omitted supported structure, Latin-1, historical and additional Latin-1 entities, and iterative preorder DOM construction. `NEXTID` is rejected because it is not part of this DTD.

The evidence is a historical spec-derived golden. It does not treat modern Brave's HTML5 parser as an HTML 3.2 oracle, and it does not claim a complete CSS table algorithm or Java execution.

## Document and attribute behavior

`HEAD` accepts `TITLE`, `ISINDEX`, `BASE`, `META`, `LINK`, `STYLE`, and `SCRIPT`, with the applicable singleton checks. STYLE and SCRIPT are raw hidden content, not a script engine. `PLAINTEXT` closes at EOF. `TR`, `TH`, and `TD` receive optional end tags through the same bounded stack used for the older profiles.

The parser supports `CAPTION?` followed by `TR+` inside TABLE. Only whitespace text is accepted between those structural elements. Cells accept body content, including nested tables and form fields. FORM ancestry is checked iteratively, so a FORM cannot be nested through a table cell.

Attribute lookup covers table widths, borders, cellspacing/cellpadding, positive spans, horizontal/vertical alignment, `NOWRAP`, cell dimensions, legacy `FONT`/`BASEFONT`, body colors, images/image maps, APPLET/PARAM, lists, and existing FORM controls. Percent and pixel lengths use checked 32-bit parsing. Spans are limited to 255 rows/columns and may not extend beyond the table. The 16 VGA color names and `#RRGGBB` map to `0xRRGGBBAA`.

The additional Latin-1 entity table includes `&nbsp;`, `&copy;`, `&iexcl;`, and the other ISO Latin-1 names absent from the HTML 1.0 draft subset. `&apos;` and undeclared entities are rejected. Invalid DTD content, unknown attributes, missing required attributes, malformed values, and malformed UTF-8 fail before output is written.

## Linear table grid

Each TABLE is measured once per offline layout environment. Its direct rows and cells are placed in preorder without recursive traversal:

1. A fixed 256-column occupancy array tracks active rowspans. A new cell starts at the first contiguous free column range. Later rows never overwrite a spanning cell.
2. Text estimates and declared cell widths establish column requirements. Colspan requirements are distributed over the covered columns. An explicit table pixel/percentage width selects the final available width; an auto table is capped by its containing width.
3. Final column widths determine wrapped line counts, row heights, and content heights. Cell width includes the covered columns and their internal cellspacing. Cell height includes all spanned rows and their internal cellspacing.
4. Cells use `CELLPADDING` for content insets and their computed `x` offset for the column position. A rowspan does not advance later cells to its bottom edge: close-box restores the current row origin.
5. `TH` defaults to centered text unless the row/cell alignment overrides it. `TD` defaults left. Horizontal alignment is applied to glyph positions. Vertical alignment defaults to middle, with top/bottom alternatives.
6. `NOWRAP` suppresses automatic line breaks and permits glyph overflow beyond the cell. Text wrapping in other cells uses the computed content width.
7. A bottom caption remains first in the DOM but is positioned relative to the table bottom. Row layout still starts at the top of the table. A visible border uses a precomputed grid background with cell backgrounds over the content area.

Nested tables are measured when their preorder node is encountered, using the containing cell's content width. Geometry is sorted by 16-bit DOM index and found with binary lookup; positional ranges of another table are never used for a nested table's cells.

The resulting ordinary linear boxes, text runs, glyphs, commands, and batches are loaded through the same two-read binary contract. No runtime DOM construction, table measurement, pointer fixup, or allocation is needed.

## Legacy presentation

`BASEFONT` levels 1–7 and relative `FONT SIZE` changes use a bounded seven-step metric table. `BIG` and `SMALL` apply a one-step delta. Body `BGCOLOR`/`TEXT`, `FONT COLOR`, image dimensions, and horizontal rules use the same `0xRRGGBBAA` representation. `BR` advances a real line; `HR` uses its pixel/percentage width and pixel size.

STYLE, SCRIPT, MAP, AREA, PARAM, and BASEFONT do not create paint boxes. APPLET exposes its fallback content. Image resources continue to use the bounded RGBA4/BMP profile. Interactive image-map navigation, Java applet execution, scripting, full CSS font styling, scrolling form widgets, and arbitrary image codecs belong to their respective later stages.

FORM behavior is inherited from RFC 1866. `athena_html20_form_encode` accepts both HTML 2.0 and HTML 3.2 semantic images and preserves its allocation-free caller-output API. Other profiles return `ATHENA_STATUS_PROFILE_MISMATCH`; disabling both historical features returns `ATHENA_STATUS_NOT_COMPILED`.

## Executable evidence

The package is **26,048 bytes**, FNV-1a **`0xE5AB314F`**, with 25 sections, 192 DOM nodes, 69 boxes, 81 text runs, 398 glyphs, 96 commands, and 26 batches. It contains all 70 element names and a three-column table with a bottom caption, `COLSPAN=3`, `ROWSPAN=2`, a nested table, and a `NOWRAP` overflow fixture. The spanning cell occupies the first column on the following row, whose first cell shares the second column with the previous row's nonspanning cell.

The outer table is 512×100 at x=64. Its first row is 508×18, the spanning header is 504 wide, the two-row cell is 38 high, and the nested table is 40×20. The centered header's first glyph is at x=299. The nested nowrap text crosses its cell's right edge without a line-break flag.

The reference 640×480 RGBA8 output has FNV-1a **`0xCF963BE4`**. The PNG is 6,202 bytes with FNV-1a **`0x480434A3`**. FORM encoding produces target `submit` and body `field=value&choice=Option&area=Text` with three fields.

Repeated builds, reordered manifests, and CRLF text inputs are byte-identical. The bake suite rejects 26 invalid documents plus malformed UTF-8 without producing output. C99, C++11, C++20, and physically disabled targets validate the implementation and binary image.

See [`tests/cases/001161_html32_tables/README.md`](../tests/cases/001161_html32_tables/README.md) for exact commands and pass criteria. `tools/html32_evidence.py --check` regenerates the JSON, manifest, and PNG from the actual reference output.
