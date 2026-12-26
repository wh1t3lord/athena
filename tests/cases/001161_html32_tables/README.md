# 001161 — HTML 3.2 tables and legacy presentation

## What is tested

This case executes the HTML 3.2 profile selected by `html-profile html3.2` and `ATHENA_HTML32_ENABLED=1`. It covers all 70 element names in the pinned inventory, DTD attributes/content models, raw STYLE/SCRIPT, Latin-1 and additional entities, optional table end tags, iterative DOM construction, table grid geometry, legacy presentation, inherited FORM encoding, two-read loading, and reference RGBA8 output.

The normative reference is the [W3C HTML 3.2 Reference Specification](https://www.w3.org/TR/REC-html32), Recommendation of 14 January 1997. The reviewed source SHA-256 is `61e75644c6351f93fd5f8b0d4e92fbcd93686b8cdf5b3a5fe70a44155b9ff27d`. Evidence is `SPEC_GOLDEN`; modern Brave is not used as an HTML 3.2 parser oracle.

The supported profile and its limits are documented in [the HTML 3.2 guide](../../../docs/html-3.2.md). A complete CSS table algorithm, scripting, Java execution, and later HTML profiles are outside this case's evidence.

## Inputs

- [`index.html`](input/index.html) contains all 70 elements, raw STYLE/SCRIPT, APPLET/PARAM, an image map, legacy fonts and body colors, lists, FORM controls, plaintext through EOF, and the table fixtures.
- [`site.css`](input/site.css) supplies only body margin/padding integration.
- [`pixel.rgba`](input/pixel.rgba) is the embedded single-pixel RGBA resource `41 42 43 44`.
- [`tables.athbake`](input/tables.athbake) selects HTML 3.2, embeds the pixel, and records its dependency.
- The C++20 bake test creates repeated, reversed-manifest, CRLF, and 26 invalid inputs plus malformed UTF-8 under the build directory.

The outer table has `BORDER=2`, `CELLSPACING=2`, `CELLPADDING=2`, `WIDTH=80%`, and `ALIGN=CENTER`. It includes a bottom caption, a three-column `TH`, a two-row `TD`, a wide `TD`, and a nested fixed-width table with `NOWRAP` content. The rendering environment is 640×480, 16 px base font, white clear color, and Athena's 5×7 reference rasterizer. The fixture's BASEFONT level 3 selects 14 px table text.

## Expected behavior

- All 70 element names are present; `NEXTID` is absent. STYLE/SCRIPT remain hidden raw content. `PLAINTEXT` retains literal markup through EOF. `&nbsp;&copy;&iexcl;` becomes UTF-8 `C2 A0 C2 A9 C2 A1`.
- Table rows/cells close through the iterative optional-end stack. A nested table is measured independently from its containing cell and never changes another table's geometry range.
- The outer table is x=64, y=0, width=512, height=100. Caption width is 508 and its bottom edge equals the table bottom.
- The first row is 508×18. The three-column header is x=68, width=504, and its centered first glyph is at x=299.
- The two-row cell is 38 high: 18 + 18 + 2 cellspacing. It occupies the first column on the following row; that row's first cell shares the second column with the previous row's nonspanning cell. The wide cell is 504 wide. A spanning cell does not move subsequent cells to its bottom edge.
- The nested table is 40×20. Its nowrap text extends beyond its right boundary without `ATHENA_LAYOUT_GLYPH_LINE_BREAK`.
- Legacy colors remain `0xRRGGBBAA`. BASEFONT and relative font sizes use the bounded seven-level metric. FORM POST target is `submit`; body is `field=value&choice=Option&area=Text`, with three fields.
- Package loading performs exactly one header read and one payload read. Semantic/layout/paint access uses precomputed records without runtime table measurement or pointer fixups.

## Pass criteria

- C99, C++11, and C++20 consumers validate every element name, entity text, table/cell geometry, caption position, center glyph, nowrap overflow, inherited FORM body, and exact RGBA hash.
- Repeated builds, reordered manifests, and CRLF sources are byte-identical to the committed package. Twenty-six invalid documents and malformed UTF-8 are rejected without an output package.
- Package: **26,048 bytes**, FNV-1a **`0xE5AB314F`**; 25 sections, 192 nodes, 69 boxes, 81 text runs, 398 glyphs, 96 commands, 26 batches, no clips, one document, three sources.
- Decoded RGBA8 is 640×480, stride 2,560, 1,228,800 bytes, FNV-1a **`0xCF963BE4`**. PNG is 6,202 bytes, FNV-1a **`0x480434A3`**. Regeneration tolerance is zero.
- The physically disabled build reports no HTML 3.2 compiled feature and returns `ATHENA_STATUS_NOT_COMPILED` for the historical FORM API.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html32_smoke athena_html32_cpp11_smoke \
  athena_html32_cpp20_smoke athena_html32_bake_smoke athena_html32_disabled_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001161_html32_tables/input/tables.athbake \
  --output build/html32-work/tables-v1.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html32_smoke.exe \
  build/html32-work/tables-v1.athb build/html32-work/tables-v1.rgba

build/dev-zoom/Debug/athena_html32_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001161_html32_tables/input \
  tests/cases/001161_html32_tables/golden/tables-v1.athb \
  build/html32-bake-work

py -3 tools/html32_evidence.py --rgba build/html32-work/tables-v1.rgba --check
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. The smoke accepts the committed package alone; the second argument is the optional RGBA evidence output.

Evidence: [`manifest.txt`](golden/manifest.txt), [`tables-v1.json`](golden/tables-v1.json), [`tables-v1.athb`](golden/tables-v1.athb), and [`tables-v1.png`](golden/tables-v1.png).
