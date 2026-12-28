# 001176 — HTML 5.0 control layout and paint

## What is tested

This case exercises optional feature ID 43 and `athena_html50_controls_open`. It covers text/password values, checked and unchecked choices, last-selected option text, multiline textarea, submit/button labels, an embedded image submitter, and a hidden input.

It also checks independent compile/runtime switches, `PROFILE_MISMATCH` for an ordinary package, absolute `left`/`top` geometry, linear text/glyph records, paint order, 19 commands, 13 batches/draw calls, and byte-identical reference/D3D11 output.

The normative reference is [W3C HTML 5.0 form controls](https://www.w3.org/TR/2014/REC-html5-20141028/#forms). The browser oracle is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. All **11 actual DOMRect/state records** match the baked geometry and initial state with zero unexpected differences. Canonical DOM has zero differences. Browser typography is not compared to Athena's deterministic 5×7 visual profile.

## Inputs

- [`controls.html`](input/controls.html) contains ten visible controls and one hidden input.
- [`controls.athbake`](input/controls.athbake) selects HTML 5.0/CSS3 and `html5-controls`.
- [`site.css`](input/site.css) assigns absolute rectangles with zero margin, border, and padding.
- [`pixel.bmp`](input/pixel.bmp) is the shared 58-byte, 24-bit 1×1 embedded image.
- [`browser-controls.json`](golden/browser-controls.json) contains actual DOMRect/state metadata.
- [`controls-v1.rgba`](golden/controls-v1.rgba) is 1,228,800 bytes of actual reference output, FNV-1a **`0xED077C05`**.
- [`dom-summary.json`](golden/dom-summary.json) records one canonical DOM comparison with zero differences.

The package is **7,424 bytes**, FNV-1a **`0xEEDE24AB`**, with 25 sections, one document, three sources, and exactly two sequential reads. Repeated, reversed-manifest, and CRLF builds are byte-identical.

## Expected behavior

All ten visible boxes match these rectangles and colors:

```text
text      10,10   80x20   light gray       password  100,10  80x20   light gray
check     200,10  16x16   dark gray        radio_a   224,10  16x16   light gray
radio_b   248,10  16x16   dark gray        single    300,10  60x20   light gray
area      10,50   80x32   light gray       submit    100,50  32x20   light gray
button    150,50  64x20   light gray       image     240,50  24x24   embedded BMP
```

`Hello` has five glyphs, password has six `*` glyphs, selected `B` has one, textarea lines have three glyphs at Y 50 and Y 66, `Go` has two, and `Press` has five. Hidden creates no box. Paint has 19 commands and 13 batches/draw calls. Reference and D3D11 pixels are identical with FNV-1a **`0xED077C05`**.

Runtime feature disable returns `UNSUPPORTED_FEATURE`; physical removal returns `NOT_COMPILED`; the ordinary activated-form package returns `PROFILE_MISMATCH` through the controls API.

## Pass criteria

- C99, C++11, and C++20 consumers validate every box, text run, glyph count, image command, runtime transition, and two-read load. The disabled consumer checks physical removal.
- The D3D11 consumer compares every output byte with the reference renderer and checks 19 commands and 13 draw calls.
- `tools/html50_controls_evidence.py --smoke <consumer>` writes a fresh RGBA output and compares every byte with the committed golden. `--check` reproduces the JSON and manifest with zero changed files.
- `tools/html50_dom.py` reports one DOM document with zero differences. Browser DOMRect/state has zero differences.
- Repeated, reversed-manifest, and CRLF builds match the committed package. Registry and manifest guards pass.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html50_controls_smoke \
  athena_html50_controls_cpp11_smoke athena_html50_controls_cpp20_smoke \
  athena_html50_controls_disabled_smoke athena_html50_controls_d3d11_smoke \
  athena_html50_controls_bake_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001176_html50_controls/input/controls.athbake \
  --output build/html50-controls-work/controls.athb \
  --paint --viewport 640x480 --font-size 16

build/dev-zoom/Debug/athena_html50_controls_smoke.exe \
  tests/cases/001176_html50_controls/golden/controls-v1.athb \
  tests/cases/001174_html50_activated_forms/golden/activated-v1.athb \
  build/html50-controls-work/controls.rgba

build/dev-zoom/Debug/athena_html50_controls_d3d11_smoke.exe \
  tests/cases/001176_html50_controls/golden/controls-v1.athb

build/dev-zoom/Debug/athena_html50_controls_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001176_html50_controls/input \
  tests/cases/001176_html50_controls/golden/controls-v1.athb \
  build/html50-controls-bake-work

py -3 tools/html50_controls_evidence.py \
  --smoke build/dev-zoom/Debug/athena_html50_controls_smoke.exe
py -3 tools/html50_controls_evidence.py --check
py -3 tools/html50_dom.py \
  --pair tests/cases/001176_html50_controls/golden/browser-controls.json:tests/cases/001176_html50_controls/golden/controls-v1.athb
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. The D3D11 target verifies `NOT_COMPILED` on non-Windows. Refresh browser metadata with `tools/capture_brave.py --dom --controls`, then regenerate the DOM summary and evidence. Full UA widgets, typography, editing, and general CSS positioning remain separate work.
