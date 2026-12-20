# Athena browser comparison

## Supported end-to-end path

Stage 3.4 validates a deterministic source fixture through `athena_bake --paint`, a two-read package load, validated precomputed layout/paint views, and reference RGBA8 rendering. Rendering does not parse the source, construct DOM/layout records, or rebuild display-list batches.

Case `000047_source_to_pixel` is the initial browser comparison. It uses three solid rectangles and one hidden-overflow clip so the result depends on geometry, paint order, and color conversion rather than platform font rasterization. Its zero-tolerance result is specific to that fixture; general HTML/CSS and text parity are tracked separately.

## Brave capture

`tools/capture_brave.py` uses only the Python standard library. It:

- starts the selected Brave executable with an isolated profile in the caller-selected build directory;
- waits for its loopback DevTools endpoint;
- opens a WebSocket and calls `Page.enable`, `Emulation.setDeviceMetricsOverride`, `Page.navigate`, and `Page.captureScreenshot`;
- records the browser version, capture method, viewport, DPR, source path, byte size, and SHA-256;
- closes only the browser process started by the tool.

No browser profile, credentials, remote service, third-party Python package, or persistent cache is shared with the capture. Temporary profiles and logs stay in `build/`. The source is loaded through a `file:` URL. DevTools listens on loopback with a dynamically allocated port.

The tested local executable is Brave **159.1.101.67**, corresponding to `BRAVE_LOCAL`/`BRAVE_RELEASE` in `tests/standards/references.txt`. The browser JSON uses repository-relative source paths so machine-specific profile locations are not embedded in golden metadata.

The built-in Brave `--screenshot` command stalled in the local environment. DevTools `Page.captureScreenshot` provides the actual browser-produced image with an explicit lifecycle, viewport, and DPR; no alternative renderer or generated browser substitute is used.

## Pixel comparison

`tools/compare_png.py` decodes both images with `tools/png_rgba.py`. The codec accepts RGB8 and RGBA8 PNGs, expands RGB to opaque RGBA, verifies chunk CRCs and scanline filters, and requires known compression/filter/interlace modes.

For each channel, the comparator records absolute delta, maximum delta, total delta, and the number of pixels exceeding the configured tolerance. `--require-equal` requires zero differing pixels after tolerance is applied. The diff is black for matching pixels and magenta for mismatches. `--tolerance 0` means byte equality across the complete image.

PNG compression and color type may differ between the browser and Athena. Comparison therefore uses decoded RGBA pixels, not compressed file bytes. The current case produces:

- package: 3,008 bytes, FNV-1a `0x564C3601`;
- Athena RGBA: FNV-1a `0x1840DDC5`;
- Brave RGBA: FNV-1a `0x1840DDC5`;
- different pixels: 0;
- maximum channel delta: 0;
- total channel delta: 0.

## Reproduction

Build the package and render the C99/C++20 consumer. To emit a fresh RGBA file, pass its path as the second consumer argument and encode it:

```sh
athena_source_to_pixel_smoke \
  tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb \
  build/athena-000047.rgba
python3 tools/encode_reference_png.py \
  build/athena-000047.rgba \
  tests/cases/000047_source_to_pixel/golden/athena.png
```

Capture the same HTML and compare:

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

`athena_source_to_pixel_bake_smoke` verifies repeated, reverse-order, and generated-CRLF baker output. HTML/CSS bytes are normalized to LF in place before content IDs and baking, so checkout EOL policy cannot change the package. Binary resources remain byte-exact. `python3 tools/check_manifests.py` validates the package, decoded images, browser provenance, hashes, and zero-diff result on every hosted platform without launching a browser. Its negative self-test alters one channel by one and requires comparator exit code 2, one magenta pixel, and exact mismatch metrics. A real browser capture is required when changing the reference input, layout behavior, rasterization, or comparison environment.
