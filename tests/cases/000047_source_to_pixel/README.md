# 000047 — Source-to-pixel Brave comparison

## What is tested

This case exercises the complete supported-profile path:

1. `input/index.html` and `input/site.css` are baked with the real `athena_bake --paint --viewport 640x480 --font-size 16` command.
2. The resulting package is loaded through exactly two sequential reads.
3. `athena_paint_open` returns the precomputed layout and display list; the render path performs no HTML/CSS parsing, DOM/layout construction, or batching.
4. The reference backend renders caller-owned RGBA8 memory.
5. Brave renders the same source files through its DevTools Protocol. The comparator decodes both PNGs and compares every RGBA8 channel.

The fixture deliberately contains only solid rectangles and one rectangular clip. Font rasterization is outside this comparison. The parent is `(16,16,256,128)`, the oversized child is `(16,16,400,64)`, and the nested child is `(24,88,64,32)`.

## Expected behavior

- Three rectangle commands share one batch and produce one draw call.
- The oversized child is clipped at `x=272`; that boundary pixel is outside both the child and parent, so it remains white.
- The binary package is deterministic under repeated and reversed source declaration order: **3,008 bytes**, FNV-1a **`0x564C3601`**.
- Athena output has RGBA FNV-1a **`0x1840DDC5`**.
- Brave **159.1.101.67** captures the same RGBA hash through `Page.captureScreenshot` at **640×480, DPR 1**.
- Pixel tolerance is **zero**: `different_pixels=0`, `max_channel_delta=0`, and `total_channel_delta=0`.
- `golden/diff.png` is black where pixels match. Any mismatch outside the configured tolerance is magenta.

## References

- [CSS Backgrounds and Borders Level 3](https://www.w3.org/TR/css-backgrounds-3/#background-color): solid background painting.
- [CSS Overflow Level 3](https://www.w3.org/TR/css-overflow-3/#valdef-overflow-hidden): hidden-overflow clipping.
- [Chrome DevTools Protocol](https://chromedevtools.github.io/devtools-protocol/): browser navigation, viewport control, and screenshot capture.
- [Athena reference renderer](../../../docs/reference-renderer.md): bounded rasterization and caller ownership.
- [Browser comparison](../../../docs/browser-comparison.md): reproducible capture, comparison, and metadata contracts.

This is a real **PASS for the documented rect/clip fixture**, not a claim of full HTML/CSS or browser text-rendering conformance. Wider per-feature coverage remains tracked in `tests/standards/coverage.txt` and `TASKS.md`.

## Pass criteria

C99 and C++20 consumers return zero after checking baked commands, batch statistics, exact geometry, representative pixels, the complete RGBA hash, and target/context release. The C++20 baker integration builds the package four times and requires byte-identical output, including reverse-order input and a generated CRLF copy of the HTML/CSS/manifest. Text source line endings are normalized to LF before content IDs and baking; binary resources are not modified.

The manifest validator decodes Athena, Brave, and diff PNGs; verifies their SHA-256 metadata and RGBA hashes; checks browser version/viewport/DPR; and requires zero mismatched pixels. It also injects a one-channel mismatch and requires comparator exit code 2, one magenta pixel, and exact mismatch metrics. A browser is not needed for these hosted golden checks.

## Run

```sh
athena_bake --manifest tests/cases/000047_source_to_pixel/input/source-to-pixel.athbake \
  --output tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb \
  --paint --viewport 640x480 --font-size 16

athena_source_to_pixel_smoke tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb
athena_source_to_pixel_cpp20_smoke tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb
athena_source_to_pixel_bake_smoke path/to/athena_bake \
  tests/cases/000047_source_to_pixel/input \
  tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb \
  build/source-to-pixel-work
```

Capture and compare with the pinned local Brave:

```sh
python3 tools/capture_brave.py \
  --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe" \
  --html tests/cases/000047_source_to_pixel/input/index.html \
  --output tests/cases/000047_source_to_pixel/golden/brave.png \
  --metadata tests/cases/000047_source_to_pixel/golden/browser.json \
  --work build/brave-000047-cdp --width 640 --height 480 --dpr 1

python3 tools/compare_png.py \
  --athena tests/cases/000047_source_to_pixel/golden/athena.png \
  --brave tests/cases/000047_source_to_pixel/golden/brave.png \
  --diff tests/cases/000047_source_to_pixel/golden/diff.png \
  --metadata tests/cases/000047_source_to_pixel/golden/comparison.json \
  --tolerance 0 --require-equal
```

To export fresh Athena pixels, pass an output path as the second argument to `athena_source_to_pixel_smoke`, then encode them with `tools/encode_reference_png.py`. The capture tool uses an isolated profile under `build/` and closes only the browser process it started.
