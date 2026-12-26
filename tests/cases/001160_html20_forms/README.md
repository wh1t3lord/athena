# 001160 — HTML 2.0 forms and document structure

## What is tested

This case executes the HTML 2.0 profile selected by `html-profile html2.0` and `ATHENA_HTML20_ENABLED=1`. It covers RFC 1866 document normalization, exact public declarations, Level 1/Strict restrictions, iterative DOM construction, Latin-1/entity validation, initial FORM state, GET/POST urlencoding, basic layout/paint, two-read loading, and reference RGBA8 output.

The normative reference is [RFC 1866, *Hypertext Markup Language — 2.0*](https://www.rfc-editor.org/rfc/rfc1866.txt), November 1995, particularly §§5.1–5.3 and 8.1–8.2. The reviewed RFC source SHA-256 is `fb868a2d946c25b621ee8afaa1cbf0e4d609ffc26f88bcd188f9684e9be7152c`. Evidence is `SPEC_GOLDEN`; modern Brave's HTML5 tree construction is not treated as an RFC 1866 emulator.

The implementation and its boundaries are described in [the HTML 2.0 guide](../../../docs/html-2.0.md). This is a focused historical profile, not a claim that all later HTML revisions or general SGML behavior are complete.

## Inputs

- [`index.html`](input/index.html) is based on the RFC questionnaire and adds a selected option and a six-character password. It exercises empty text, default-first radio, unchecked checkbox, empty/selected options, empty textarea, password, submit, and reset.
- [`fallback.html`](input/fallback.html) exercises BASE fallback, URL escaping, hidden input, checked checkbox, `MULTIPLE SELECT`, textarea line breaks, and submit omission.
- [`site.css`](input/site.css) supplies only body margin/padding integration. It is not a CSS conformance fixture.
- [`forms.athbake`](input/forms.athbake) and [`fallback.athbake`](input/fallback.athbake) select HTML 2.0 and CSS Level 3 manifest profile.
- The C++20 bake test generates Strict/Level 1, old-style, raw-end/comment whitespace, duplicate-build, reversed-manifest, CRLF, invalid-input, and malformed UTF-8 fixtures under the build directory.

Both packages use 640×480 CSS pixels, a 16 px base font, white clear color, and Athena's reference 5×7 rasterizer. The packages contain one document, two sources, 23 sections, and optional feature ID 34.

## Expected behavior

- Omitted supported `HEAD`/`BODY` structure is normalized into a linear DOM. `TITLE` belongs to `HEAD`; the questionnaire `FORM` belongs to `BODY`. Supported optional end tags close without recursion.
- The four IETF public declarations select default, Level 1, Strict, and Strict Level 1 behavior. Other public identifiers are rejected. Raw end tags and comments accept their bounded whitespace forms.
- FORM ACTION→BASE→logical-path fallback is deterministic. GET and POST share the encoded fields, but POST exposes them as the body and preserves the target.
- Main POST target `http://www.w3.org/sample`, seven fields, body:

  ```text
  name=&gender=male&family=&other=&flavor=Peach+and+Orange%0D%0A&password=secret&nickname=
  ```

- Expanded POST target `http://host/base`, six fields, body:

  ```text
  q=a+b%26c&token=H&enabled=yes&multi=a&multi=B%0D%0A&lines=one%0D%0Atwo
  ```

- Unchecked choices, submit/reset, and initial image-submit controls are omitted. Hidden and checked values are included. Empty values remain present. Percent escapes use uppercase hexadecimal and line breaks use `%0D%0A`.
- The first unchecked same-named radio group member is selected even when nested inside paragraphs; a later member is unchecked. Hidden input has no box. Empty TEXT and radio VALUE do not create internal text runs.
- Password has six `*` glyphs. SELECT uses its original `Peach and Orange\n` string for encoding but 16 visible glyphs without a trailing newline. TEXTAREA preserves the semantic value `one\ntwo` and produces two three-character content runs with real line advancement.
- Layout control text is marked by `ATHENA_LAYOUT_TEXT_CONTROL` and points to an INPUT/SELECT element. Other packages and element kinds cannot use that flag.
- Loading performs exactly two sequential reads. DOM/layout/glyph/paint views borrow the package. No runtime parser, tree reconstruction, layout, batching, or pointer fixup is involved.

## Pass criteria

- C99, C++11, and C++20 consumers validate the exact requests, seven/six field counts, content type, profile mismatch, invalid arguments, bounded output, control DOM relationships, glyph contents, radio backgrounds, and hidden layout behavior.
- The C++20 bake suite confirms repeated, reordered, and CRLF builds are byte-identical to the committed packages. It accepts the Strict/Level 1/raw-end variants and rejects 26 invalid documents plus malformed UTF-8 without producing an output package.
- Main golden: **10,240 bytes**, FNV-1a **`0xBE6355F4`**; 65 nodes, 26 boxes, 33 text runs, 132 glyphs, 45 commands, 21 batches, no clips.
- Expanded golden: **3,776 bytes**, FNV-1a **`0x11F8EDEC`**; 30 nodes, 8 boxes, 5 text runs, 22 glyphs, 10 commands, 8 batches, no clips.
- Main decoded RGBA8 is 640×480, stride 2,560, 1,228,800 bytes, FNV-1a **`0x34870B45`**. PNG is 3,688 bytes, FNV-1a **`0xB5E63576`**.
- Expanded decoded RGBA8 has FNV-1a **`0xC8D915C5`**. PNG is 2,275 bytes, FNV-1a **`0x024A7384`**.
- Pixel tolerance for regeneration is zero. These are spec-derived Athena reference images, not browser captures. The physically disabled feature test returns `ATHENA_STATUS_NOT_COMPILED`.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html20_smoke athena_html20_cpp11_smoke \
  athena_html20_cpp20_smoke athena_html20_bake_smoke athena_html20_disabled_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001160_html20_forms/input/forms.athbake \
  --output build/html20-work/forms-v1.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001160_html20_forms/input/fallback.athbake \
  --output build/html20-work/fallback-v1.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html20_smoke.exe \
  build/html20-work/forms-v1.athb \
  build/html20-work/fallback-v1.athb \
  tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb \
  build/html20-work/forms-v1.rgba \
  build/html20-work/fallback-v1.rgba

build/dev-zoom/Debug/athena_html20_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001160_html20_forms/input \
  tests/cases/001160_html20_forms/golden/forms-v1.athb \
  tests/cases/001160_html20_forms/golden/fallback-v1.athb \
  build/html20-bake-work

py -3 tools/html20_evidence.py \
  --forms-rgba build/html20-work/forms-v1.rgba \
  --fallback-rgba build/html20-work/fallback-v1.rgba --check
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. CTest target `athena_html20_smoke` uses the committed goldens and only its three required package arguments; the two RGBA paths are optional evidence outputs.

Evidence: [`manifest.txt`](golden/manifest.txt), [`fallback-manifest.txt`](golden/fallback-manifest.txt), [`forms-v1.json`](golden/forms-v1.json), [`forms-v1.athb`](golden/forms-v1.athb), [`fallback-v1.athb`](golden/fallback-v1.athb), [`forms-v1.png`](golden/forms-v1.png), and [`fallback-v1.png`](golden/fallback-v1.png).
