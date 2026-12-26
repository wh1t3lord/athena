# 001168 — XHTML 1.0 and XHTML 1.1 profiles

## What is tested

This case executes `html-profile xhtml1.0` and `html-profile xhtml1.1` with the default-on `ATHENA_XHTML_ENABLED`. It covers XHTML 1.0 Strict, Transitional, and Frameset, plus XHTML 1.1 with all 77 Strict-compatible elements and six Ruby elements. Tests exercise iterative XML parsing, exact DOCTYPE identifiers, the XHTML namespace, case-sensitive names and enumerated values, quoted/full attributes, required end tags, CDATA, entities, XML whitespace normalization, unique IDs, `xml:lang` priority, Appendix B exclusions, explicit table sections, simple/complex Ruby, initial FORM encoding, two-read loading, and reference RGBA8 rendering.

The normative references are [XHTML 1.0 Second Edition](https://www.w3.org/TR/2002/REC-xhtml1-20020801) and [XHTML 1.1 Second Edition](https://www.w3.org/TR/2010/REC-xhtml11-20101123). Evidence is `SPEC_GOLDEN`; modern Brave's HTML5 parser is not used as a historical XML/DTD oracle. Official DTD/module extraction is reproducible through `tools/spec_inventory.py`. The [XHTML guide](../../../docs/xhtml.md) records source hashes, behavior, and limits.

## Inputs

- [`strict.html`](input/strict.html) contains all 77 Strict elements, XML declarations, CDATA `SCRIPT`/`STYLE`, `apos`, lowercase hexadecimal and named references, full boolean attributes, normalized `id`, and a nested direct-row table.
- [`transitional.html`](input/transitional.html) contains all 14 legacy additions with explicit end tags and CDATA legacy text.
- [`frameset.html`](input/frameset.html) uses a root `FRAMESET`, an empty `FRAME`, and `NOFRAMES` fallback.
- [`xhtml11.html`](input/xhtml11.html) contains simple and complex Ruby, `rbspan`, direct `TR` table children, unique fragments, and a form.
- [`site.css`](input/site.css) supplies body margin/padding integration; [`pixel.rgba`](input/pixel.rgba) is the embedded single-pixel resource `41 42 43 44`.
- Four `.athbake` manifests select XHTML 1.0 or 1.1 and CSS3. The C++20 bake test creates repeated, reversed-manifest, CRLF, explicit empty-end, malformed XML, and malformed UTF-8 inputs under the build directory.

The environment is 640×480, DPR 1, 16 px base font, white clear color, and Athena's 5×7 reference rasterizer. Regeneration tolerance is zero.

## Expected behavior

- Exact public and system identifiers select the profile. The root requires `xmlns="http://www.w3.org/1999/xhtml"`; prefixed extension documents are outside this profile. XHTML 1.1 excludes legacy/frames markup and removes `target` and the applicable `name` attributes.
- XML names and enumerated values are case-sensitive. End tags, quoted values, full boolean attributes, and proper nesting are mandatory. Both `/>` and explicit empty-element end tags work. HTML optional-end recovery and implied `TBODY` insertion do not occur.
- `SCRIPT`/`STYLE` CDATA preserves `<`; `&apos;`, lowercase `&#x...;`, and the pinned HTML/XHTML named entity lookup are supported. Invalid XML characters/references, uppercase hexadecimal syntax, unknown entities, form feed, and malformed comments are rejected.
- `xml:lang` takes priority over `lang` through `athena_dom_language`. Non-CDATA language/ID whitespace is normalized; IDs are nonempty XML names and unique per document.
- Deep `a`, `pre`, `button`, `label`, and `form` exclusions are enforced. Direct table `TR` children remain direct children. Simple Ruby and complex `RBC`/`RTC` content models are checked.
- The Strict form produces POST body `field=value&readonly=read&choice=Option&area=Text`, with four fields. GET appends the same query. XHTML 1.1 produces `field=value`.
- Package loading performs exactly one 64-byte header read and one aligned payload read. Semantic/layout/paint access uses precomputed linear records without runtime XML parsing, DOM construction, table construction, or pointer fixups.

## Pass criteria

- C99, C++11, and C++20 consumers check the 77-element Strict inventory, 14 Transitional additions, Frameset fallback, six Ruby elements, XML metadata, direct table structure, FORM results, two reads, and exact RGBA hashes for all four packages.
- Repeated builds, reversed manifests, and CRLF sources are byte-identical to committed packages. The bake suite rejects 60 malformed documents and malformed UTF-8 without output files. Valid documents with `<p />`, `<br></br>`, optional `LINK/@href`, unnamed form controls, `PARAM` without `name`, and `FIELDSET` without `LEGEND` succeed.
- Strict: **25,600 bytes**, FNV-1a **`0x687490CA`**; 25 sections, 205 nodes, 82 boxes, 71 text runs, 306 glyphs, 87 commands, 29 batches, three sources. RGBA **`0x0A404765`**; PNG **5,128 bytes**, **`0xB16F8F4B`**.
- Transitional: **7,808 bytes**, **`0x69B76149`**; 23 sections, 53 nodes, 17 boxes, 24 text runs, 117 glyphs, 25 commands, two batches. RGBA **`0x1B157F65`**; PNG **3,046 bytes**, **`0xC81B6D4B`**.
- Frameset: **2,368 bytes**, **`0x4DEB6CF1`**; 23 sections, 17 nodes, five boxes, three text runs, nine glyphs, three commands, one batch. RGBA **`0x17C860E5`**; PNG **2,044 bytes**, **`0x3AD37954`**.
- XHTML 1.1: **9,344 bytes**, **`0x6CDB8243`**; 23 sections, 71 nodes, 33 boxes, 24 text runs, 84 glyphs, 30 commands, 13 batches. RGBA **`0x31691CB5`**; PNG **3,146 bytes**, **`0xC861CE81`**.
- Decoded images are 640×480 RGBA8 with stride 2,560 and 1,228,800 bytes. The physically disabled build has no feature 41, returns `ATHENA_STATUS_NOT_COMPILED` for XHTML language/FORM operations, and cannot enable the feature in configuration.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_xhtml_smoke athena_xhtml_cpp11_smoke \
  athena_xhtml_cpp20_smoke athena_xhtml_bake_smoke athena_xhtml_disabled_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001168_xhtml_profiles/input/strict.athbake \
  --output build/xhtml-work/strict.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_xhtml_smoke.exe \
  build/xhtml-work/strict.athb \
  tests/cases/001168_xhtml_profiles/golden/transitional-v1.athb \
  tests/cases/001168_xhtml_profiles/golden/frameset-v1.athb \
  tests/cases/001168_xhtml_profiles/golden/xhtml11-v1.athb \
  build/xhtml-work/strict.rgba \
  build/xhtml-work/transitional.rgba \
  build/xhtml-work/frameset.rgba \
  build/xhtml-work/xhtml11.rgba

build/dev-zoom/Debug/athena_xhtml_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001168_xhtml_profiles/input \
  tests/cases/001168_xhtml_profiles/golden/strict-v1.athb \
  tests/cases/001168_xhtml_profiles/golden/transitional-v1.athb \
  tests/cases/001168_xhtml_profiles/golden/frameset-v1.athb \
  tests/cases/001168_xhtml_profiles/golden/xhtml11-v1.athb \
  build/xhtml-bake-work

py -3 tools/xhtml_evidence.py \
  --strict-rgba build/xhtml-work/strict.rgba \
  --transitional-rgba build/xhtml-work/transitional.rgba \
  --frameset-rgba build/xhtml-work/frameset.rgba \
  --xhtml11-rgba build/xhtml-work/xhtml11.rgba --check
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. The smoke accepts four packages alone or four additional RGBA output paths.

Evidence: [`xhtml-v1.json`](golden/xhtml-v1.json), the four `*-manifest.txt` files, and the committed `.athb`/`.png` files for each profile.
