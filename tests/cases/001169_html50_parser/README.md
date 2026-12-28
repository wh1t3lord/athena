# 001169 — HTML 5.0 tokenization and tree construction

## What is tested

This case executes `html-profile html5.0` with the default-on `ATHENA_HTML50_ENABLED`. It covers all 101 elements in the pinned HTML 5.0 inventory, streaming tag/attribute tokenization, implied `HTML`/`HEAD`/`BODY`, RCDATA/RAWTEXT/PLAINTEXT, character references, duplicate attributes, non-void self-closing syntax, table insertion and foster parenting, active-formatting reconstruction, optional ends, and actual RGBA8 rendering. C99, C++11, and C++20 consumers validate the resulting linear DOM and two-read packages.

The normative reference is [W3C HTML 5.0](https://www.w3.org/TR/2014/REC-html5-20141028/), Recommendation of 28 October 2014. Browser DOM evidence is captured through `Runtime.evaluate` in **Brave Browser 159.1.101.68 (Chromium 159)**. Four canonical browser trees have **zero differences** from Athena's trees after discarding whitespace-only text nodes and comment/DOCTYPE node kinds. Template children are read from the browser's `template.content`. This is structural evidence, not a claim of pixel parity or complete HTML 5.0 conformance.

## Inputs

- [`index.html`](input/index.html) contains all 101 inventory elements, including forms, media, tables, template, Ruby, and raw-text elements.
- [`implied.html`](input/implied.html) has no explicit root structure and exercises implied `HTML`/`HEAD`/`BODY`, a named entity, and decimal/hex character references.
- [`recovery.html`](input/recovery.html) covers misnested formatting, foster text before a table, implied `TBODY`, duplicate `value` attributes, and media metadata.
- [`tokens.html`](input/tokens.html) covers a non-void self-closing start tag, an abrupt comment, uppercase raw end tags, RCDATA replacement characters, raw script text, and PLAINTEXT with a literal apparent end tag.
- [`site.css`](input/site.css) supplies zero body margin/padding and black text. [`pixel.rgba`](input/pixel.rgba) is the embedded single-pixel resource `41 42 43 44`.
- Four `.athbake` manifests select HTML 5.0/CSS3. The bake test creates repeated, reversed-manifest, CRLF, recovery, malformed UTF-8, and embedded-NUL inputs under the build directory.
- `browser-*.json` files in `golden/` are actual pinned Brave `Runtime.evaluate` metadata, not generated from Athena's DOM.

The rendering environment is 640×480, DPR 1, 16 px base font, white clear color, and Athena's 5×7 reference rasterizer. Regeneration tolerance is zero.

## Expected behavior

- All 101 names are present. `HTML` has `lang="en"`; the implied document has sibling `HEAD` and `BODY` under `HTML`, with the paragraph under `BODY`.
- `TITLE`/`TEXTAREA` decode entities. Numeric surrogate references become U+FFFD. `SCRIPT` preserves `<`; PLAINTEXT preserves the literal `</plaintext>` text without entity decoding.
- The first duplicate attribute wins. A non-void self-closing start tag does not close the element. Comment nodes and DOCTYPE are outside the current public semantic-node kinds.
- Misnested `<b><i></b></i>` produces no extra direct `I` under the paragraph; the nested `I` remains under `B`. Reconstruction occurs before text/inline starts rather than unconditionally after end tags.
- Foster `A` and `C` merge into `AC` before `TABLE`; direct `TR` receives a real `TBODY`. `CAPTION` text remains inside `CAPTION`.
- FORM/media attributes are retained as metadata. This case does not execute scripts, decode media, perform fragment parsing, or claim complete form/playback behavior; those belong to stage 4.6.2 and later dependency stages.
- Package loading performs exactly one 64-byte header read and one aligned payload read. Semantic/layout/paint access uses precomputed linear records without runtime HTML parsing, DOM construction, or pointer fixups.

## Pass criteria

- C99, C++11, and C++20 consumers check all 101 names, implied structure, adoption/foster results, token text, attributes, two reads, and exact RGBA hashes for all four packages.
- Repeated builds, reversed manifests, and CRLF sources are byte-identical to committed packages. Recovery input succeeds; malformed UTF-8 and embedded NUL are rejected without output files. The disabled build has no feature 42 and cannot enable it in configuration.
- Index: **25,856 bytes**, FNV-1a **`0xFE1A2457`**; 25 sections, 180 nodes, 104 boxes, 70 text runs, 335 glyphs, 70 commands, one batch, three sources. RGBA **`0x5F474A15`**; PNG **3,861 bytes**, **`0x8AAF054F`**.
- Implied: **2,048 bytes**, **`0xDB6D3B41`**; 23 sections, seven nodes, three boxes, seven runs, 11 glyphs, seven commands, one batch. RGBA **`0xE97FB9D5`**; PNG **2,042 bytes**, **`0x1D2F241D`**.
- Recovery: **3,776 bytes**, **`0x2B0D1301`**; 23 sections, 26 nodes, 15 boxes, six runs, 11 glyphs, six commands, one batch. RGBA **`0x4BF99BA5`**; PNG **2,069 bytes**, **`0x9902FAF0`**.
- Tokens: **3,136 bytes**, **`0x1C9B378F`**; 23 sections, 12 nodes, six boxes, 12 runs, 36 glyphs, 12 commands, one batch. RGBA **`0x9071C7E5`**; PNG **2,205 bytes**, **`0xBC62890F`**.
- Decoded images are 640×480 RGBA8 with stride 2,560 and 1,228,800 bytes. `tools/html50_dom.py` reports four documents with zero differences.

Stage 4.11.19 preserves trailing whitespace after `</html>` in the existing body, as required by the after-after-body insertion mode. Brave confirms the same body tail for index and recovery. Each package gains one text node; layout, glyphs, commands, and RGBA remain unchanged.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html50_smoke athena_html50_cpp11_smoke \
  athena_html50_cpp20_smoke athena_html50_bake_smoke athena_html50_disabled_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001169_html50_parser/input/index.athbake \
  --output build/html50-work/index.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html50_smoke.exe \
  build/html50-work/index.athb \
  tests/cases/001169_html50_parser/golden/implied-v1.athb \
  tests/cases/001169_html50_parser/golden/recovery-v1.athb \
  tests/cases/001169_html50_parser/golden/tokens-v1.athb \
  build/html50-work/index.rgba \
  build/html50-work/implied.rgba \
  build/html50-work/recovery.rgba \
  build/html50-work/tokens.rgba

build/dev-zoom/Debug/athena_html50_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001169_html50_parser/input \
  tests/cases/001169_html50_parser/golden/index-v1.athb \
  tests/cases/001169_html50_parser/golden/implied-v1.athb \
  tests/cases/001169_html50_parser/golden/recovery-v1.athb \
  tests/cases/001169_html50_parser/golden/tokens-v1.athb \
  build/html50-bake-work

py -3 tools/html50_dom.py \
  --pair tests/cases/001169_html50_parser/golden/browser-index.json:tests/cases/001169_html50_parser/golden/index-v1.athb \
  --pair tests/cases/001169_html50_parser/golden/browser-implied.json:tests/cases/001169_html50_parser/golden/implied-v1.athb \
  --pair tests/cases/001169_html50_parser/golden/browser-recovery.json:tests/cases/001169_html50_parser/golden/recovery-v1.athb \
  --pair tests/cases/001169_html50_parser/golden/browser-tokens.json:tests/cases/001169_html50_parser/golden/tokens-v1.athb

py -3 tools/html50_evidence.py \
  --index-rgba build/html50-work/index.rgba \
  --implied-rgba build/html50-work/implied.rgba \
  --recovery-rgba build/html50-work/recovery.rgba \
  --tokens-rgba build/html50-work/tokens.rgba --check
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. To refresh browser metadata, run `tools/capture_brave.py --dom` with `--browser`, `--html`, `--output`, `--work`, and `--metadata`; use an isolated profile and DPR 1.

Evidence: [`html50-v1.json`](golden/html50-v1.json), [`dom-summary.json`](golden/dom-summary.json), four `browser-*.json` files, four `*-manifest.txt` files, and committed `.athb`/`.png` files.
