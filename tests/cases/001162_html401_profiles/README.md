# 001162 — HTML 4.01 Strict, Transitional, and Frameset

## What is tested

This case executes `html-profile html4.01` with `ATHENA_HTML401_ENABLED=1`. Exact DOCTYPE public identifiers select Strict, Transitional, or Frameset behavior. Tests cover all 77 Strict inventory elements, 14 Transitional additions, Frameset/`NOFRAMES`, iterative preorder DOM, optional end tags, implied `TBODY`, table row groups and spans, required attributes, initial FORM encoding, two-read loading, and reference RGBA8 rendering.

The normative reference is the [W3C HTML 4.01 Specification](https://www.w3.org/TR/1999/REC-html401-19991224), Recommendation of 24 December 1999. Evidence is `SPEC_GOLDEN`; modern Brave is not used as a historical DTD parser oracle. The [HTML 4.01 guide](../../../docs/html-4.01.md) records DTD hashes, supported behavior, and current limits.

## Inputs

- [`strict.html`](input/strict.html) contains all 77 Strict elements, raw `SCRIPT`/`STYLE`, preserved event attributes, required form attributes, enabled/disabled options, and the table fixtures.
- [`transitional.html`](input/transitional.html) contains all 14 legacy additions, presentation attributes, raw `LISTING`/`XMP`/`PLAINTEXT`, `APPLET`, and `IFRAME` fallback.
- [`frameset.html`](input/frameset.html) uses a root `FRAMESET` with `COLS`, a `FRAME`, and `NOFRAMES` fallback containing an explicit `BODY`.
- [`site.css`](input/site.css) supplies body margin/padding integration.
- [`pixel.rgba`](input/pixel.rgba) is the embedded single-pixel RGBA resource `41 42 43 44`.
- The three `.athbake` manifests select HTML 4.01/CSS3. Strict embeds the pixel and records its dependency.
- The C++20 bake test creates repeated, reversed-manifest, CRLF, and 38 invalid inputs plus malformed UTF-8 under the build directory.

The Strict table has `BORDER=2`, `CELLSPACING=2`, `CELLPADDING=2`, and `WIDTH=80%`. It contains a caption, `COLGROUP`, `THEAD`, `TFOOT`, and two `TBODY` sections in source order. One cell spans two rows within the first body; a nested direct-row table tests implied `TBODY`. The environment is 640×480, 16 px base font, white clear color, and Athena's 5×7 reference rasterizer.

## Expected behavior

- All 77 Strict names are present. Transitional contributes `applet`, `basefont`, `center`, `dir`, `font`, `iframe`, `isindex`, `listing`, `menu`, `plaintext`, `s`, `strike`, `u`, and `xmp`. Frameset contributes `frame`, `frameset`, and `noframes`.
- Strict rejects deprecated markup and attributes. Transitional raw text retains literal markup; `PLAINTEXT` continues through EOF. Frameset has no implied root `BODY`; its fallback body belongs to `NOFRAMES`.
- The nested direct-row table has a real `TBODY` DOM node. Section `subtree_end` values remain bounded and do not include subsequent groups.
- The Strict table is x=0, width=512, height=132. Its top caption is y=table.y+2 and width=508.
- Visual section order is `THEAD`, first `TBODY`, second `TBODY`, `TFOOT`, independent of source order. The footer remains inside the table's outer box.
- The two-row cell is 42 high and occupies the first column on the following row. That row's first cell shares the second column with the previous row's nonspanning cell. A span crossing section boundaries is rejected.
- Required `IMG`/`AREA ALT`, `FORM ACTION`, `MAP NAME`, `OPTGROUP LABEL`, `BDO DIR`, `SCRIPT`/`STYLE TYPE`, `PARAM NAME`, and the first `FIELDSET LEGEND` are enforced. IDs are unique. Event attributes remain metadata.
- FORM POST produces target `submit` and body `field=value&readonly=read&choice=Option&area=Text`, with four fields. GET appends the same query. Disabled controls/options and file input are absent; disabled options do not become the default selection.
- Package loading performs exactly one header read and one payload read. Semantic/layout/paint access uses precomputed linear records without runtime DOM or table construction.

## Pass criteria

- C99, C++11, and C++20 consumers check all element names, profile structure, table geometry, FORM results, and exact RGBA hashes for all three packages.
- Repeated builds, reversed manifests, and CRLF sources are byte-identical to committed packages. Thirty-eight invalid documents and malformed UTF-8 are rejected without output files.
- Strict: **24,640 bytes**, FNV-1a **`0x05E9714F`**; 25 sections, 208 nodes, 83 boxes, 61 text runs, 292 glyphs, 77 commands, 29 batches, no clips, one document, three sources. RGBA **`0xF6702265`**; PNG **5,045 bytes**, **`0xFF860266`**.
- Transitional: **8,512 bytes**, **`0x4C391442`**; 23 sections, 52 nodes, 17 boxes, 28 text runs, 151 glyphs, 29 commands, two batches. RGBA **`0x32DB6F45`**; PNG **3,261 bytes**, **`0x95458DD9`**.
- Frameset: **2,368 bytes**, **`0x8CA04F76`**; 23 sections, 19 nodes, five boxes, three text runs, nine glyphs, three commands, one batch. RGBA **`0x17C860E5`**; PNG **2,044 bytes**, **`0x3AD37954`**.
- Decoded images are 640×480 RGBA8 with stride 2,560 and 1,228,800 bytes. Regeneration tolerance is zero. The physically disabled build reports no HTML 4.01 feature and returns `ATHENA_STATUS_NOT_COMPILED` for the historical FORM API.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html401_smoke athena_html401_cpp11_smoke \
  athena_html401_cpp20_smoke athena_html401_bake_smoke athena_html401_disabled_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001162_html401_profiles/input/strict.athbake \
  --output build/html401-work/strict-v1.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html401_smoke.exe \
  build/html401-work/strict-v1.athb \
  tests/cases/001162_html401_profiles/golden/transitional-v1.athb \
  tests/cases/001162_html401_profiles/golden/frameset-v1.athb \
  build/html401-work/strict-v1.rgba \
  build/html401-work/transitional-v1.rgba \
  build/html401-work/frameset-v1.rgba

build/dev-zoom/Debug/athena_html401_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001162_html401_profiles/input \
  tests/cases/001162_html401_profiles/golden/strict-v1.athb \
  tests/cases/001162_html401_profiles/golden/transitional-v1.athb \
  tests/cases/001162_html401_profiles/golden/frameset-v1.athb \
  build/html401-bake-work

py -3 tools/html401_evidence.py \
  --strict-rgba build/html401-work/strict-v1.rgba \
  --transitional-rgba build/html401-work/transitional-v1.rgba \
  --frameset-rgba build/html401-work/frameset-v1.rgba --check
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. The smoke accepts three packages alone, a fourth argument for Strict RGBA output, or all three RGBA output paths after the packages.

Evidence: [`html401-v1.json`](golden/html401-v1.json), the three `*-manifest.txt` files, and the committed `.athb`/`.png` files for each profile.
