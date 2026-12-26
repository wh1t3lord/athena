# 001157 — HTML 1.0 draft profile

## What is tested

This case executes the HTML 1.0 profile selected by `html-profile html1.0` and `ATHENA_HTML10_ENABLED=1`. It covers all 44 element records from the pinned [HTML 1.0 inventory](../../standards/inventory.json), the associated DTD attributes and content models, document parsing, linear DOM access, encoding, navigation, historical display defaults, offline layout/paint, two-read loading, and reference RGBA8 output.

The normative reference is [Hypertext Markup Language, `draft-ietf-iiir-html-01`](https://www.w3.org/MarkUp/draft-ietf-iiir-html-01.txt), June 1993, document version 1.2. The reviewed source SHA-256 is `77e9ffd0d0433da9e4f7c525c6ed7f204ad804d877063e3c8eceaca09d1c8908`. The DTD appears in the same source. This is a historical specification golden, not a comparison with modern Chromium's different tree-construction rules.

The 44 elements are:

- Document and metadata: `html`, `head`, `body`, `title`, `isindex`, `nextid`, `link`, `base`.
- Text and hypertext: `a`, `img`, `em`, `tt`, `strong`, `b`, `i`, `u`, `code`, `samp`, `kbd`, `key`, `var`, `dfn`, `cite`.
- Structure: `p`, `h1`–`h6`, `address`, `blockquote`, `dl`, `dt`, `dd`, `ul`, `ol`, `dir`, `menu`, `li`, `pre`, `xmp`, `listing`, `plaintext`.

The four document-behavior registry cases `000322`–`000325` link to this case's executable evidence. Element registry rows receive an HTML 1.0-specific status; a multi-profile element case remains open for its later HTML revisions.

## Inputs

- [`index.html`](input/index.html) contains all 44 elements, all 65 named entity mappings from the reviewed DTD tables, decimal and hexadecimal character references, old EMPTY syntax, nested inline content in `PRE`, preformatted boundary newlines, a tab, preserved spaces, and plaintext through EOF.
- [`site.css`](input/site.css) supplies the small basic color/background fixture. It is not a CSS1 conformance suite.
- [`pixel.rgba`](input/pixel.rgba) is the embedded four-byte single-pixel resource `41 42 43 44` (RGBA `0x41424344`).
- [`html10.athbake`](input/html10.athbake) selects HTML 1.0/CSS1, embeds the pixel, and records an HTML→image `uses|prefetch` dependency.
- The C++20 bake test creates additional old-style, Latin-1, invalid, and two-document inputs under the build directory. It never modifies the source fixtures.

The rendering environment is 640×480 CSS pixels, 16 px base font, white clear color, and Athena's reference 5×7 rasterizer. The golden package uses HTML profile 1, CSS profile 1, optional feature ID 32, 25 sections, three sources, and one document.

## Expected behavior

- Tag and attribute names are ASCII case-insensitive. HTML omitted-tag and old-style documents produce a real linear `<html>` element. `HEAD` permits its declared metadata, with at most one `TITLE`, `ISINDEX`, `NEXTID`, and `BASE`, plus any number of `LINK` elements.
- The draft's EMPTY elements are `ISINDEX`, `NEXTID`, `LINK`, `BASE`, `IMG`, `P`, `DT`, `DD`, `LI`, and `PLAINTEXT`. In particular, `P` and list markers are not converted into later-HTML paragraph/item containers. Raw plaintext text remains a following text node in document order.
- DTD content restrictions cover inline-only `#PCDATA`, headings, anchors, lists, `DL`, quotations, `ADDRESS`, and `PRE`. Required nonempty groups are checked. `NEXTID N` requires a NAME, `A NAME` requires NMTOKEN and is unique within its document, and `PRE WIDTH` requires NUMBER.
- Input bytes are ASCII or ISO Latin-1. Text and attributes are stored as UTF-8. The 65 named entities and numeric references through 255 are decoded; undeclared entities, `&apos;` (not declared by this DTD), zero, values above 255, and embedded NUL are rejected.
- Ordinary draft text retains repeated ASCII spaces. `PRE`, `XMP`, `LISTING`, and `PLAINTEXT` preserve line breaks. Boundary newlines immediately after opening or before closing preformatted tags are removed as required. Tabs expand to the next 8-column stop, including inside nested inline elements. `TITLE` expands character references, while `XMP`, `LISTING`, and `PLAINTEXT` retain a literal `&lt;` sequence. Whitespace between a comment's closing `--` and `>` is accepted.
- `TITLE` and other metadata are hidden. Text/hypertext elements are inline; structural elements are block boxes. `P` has a one-line vertical margin outside `PRE` and a line-break margin of zero inside it. The specification does not mandate this fixture's exact font raster or all box metrics; those metrics are the documented Athena historical rendering profile.
- An `IMG` with `src` resolves to a declared resource. RGBA4 and the bounded 1×1 24-bit BMP profile provide intrinsic 1×1 dimensions. Missing resources are rejected. Omitted optional `src` is accepted without an image command. The test checks the resource bytes, dependency edge, image geometry, and alpha-blended output pixel.
- Navigation tests bake two HTML documents with shared CSS. C99 lookups validate both DOM roots, `BASE`/`LINK`/`A` attributes, document/source mappings, forward navigation, and reverse-navigation absence. URL fetching and implicit resolution of arbitrary URI strings against `BASE` are application responsibilities; baked navigation records are supplied explicitly by the manifest.
- Loading performs one header read and one payload read. Semantic, layout, glyph, paint, batch, and resource views borrow the loaded linear package. No runtime HTML parsing, DOM construction, layout rebuilding, batching, or pointer fixup occurs.

The focused limits are documented in [the HTML 1.0 profile guide](../../../docs/html-1.0.md): no general SGML parser, modern HTML5 error recovery, interactive search/editor behavior, arbitrary image codecs, DOM mutation, or JavaScript is implied by this case.

## Pass criteria

- All 44 element names are found and checked for tokenization, DOM relationships, applicable attributes/content models, EMPTY declarations, and hidden/inline/block defaults. Parent, child, previous/next sibling, and subtree ranges are validated iteratively.
- Raw text, exact UTF-8 entities, preserved spaces, tab-expanded glyphs, plaintext lines, and image pixels match the expected values.
- Repeated builds, reordered manifests, and CRLF text inputs produce byte-identical packages. Invalid input produces no output package.
- The 19-input rejection matrix, missing `NEXTID N`, an empty heading, and embedded NUL give 22 rejected documents. Separate valid fixtures cover Latin-1, old-style documents, optional `src`, and two-document navigation.
- The golden package is exactly 17,024 bytes with FNV-1a `0xC8117CFE`, 121 DOM nodes, 45 boxes, 43 text runs, 297 glyphs, 49 paint commands, and 12 batches.
- The decoded RGBA8 output is exactly 640×480 with stride 2,560, 1,228,800 bytes, and FNV-1a `0x564B5E3A`. Pixel tolerance is zero. The PNG is 4,153 bytes with FNV-1a `0x638DB172`.
- C99, C++11, and C++20 consumers produce the same checked output where the corresponding toolchain is available. The C++20 bake test covers the behavior that cannot be exercised by the committed package alone.

## Run

From the repository root, using a configured build directory such as `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug --target athena_bake athena_html10_smoke athena_html10_bake_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001157_html10_draft/input/html10.athbake \
  --output build/html10-bake-work/html10-v1.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html10_smoke.exe \
  tests/cases/001157_html10_draft/golden/html10-v1.athb \
  build/html10-bake-work/html10-v1.rgba

build/dev-zoom/Debug/athena_html10_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001157_html10_draft/input \
  tests/cases/001157_html10_draft/golden/html10-v1.athb \
  build/html10-bake-work

py -3 tools/html10_evidence.py \
  --rgba build/html10-bake-work/html10-v1.rgba --check
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent executable paths without `.exe` on non-Windows hosts. The C++11 target is `athena_html10_cpp11_smoke`; the C++20 consumer is `athena_html10_cpp20_smoke`.

Evidence: [`manifest.txt`](golden/manifest.txt), [`html10-v1.json`](golden/html10-v1.json), [`html10-v1.athb`](golden/html10-v1.athb), and [`html10-v1.png`](golden/html10-v1.png).
