# 000042 — Reference offscreen rendering

## What is tested

The C99 render API opens `000040_paint_frame/golden/paint-v1.athb` through exactly two reads, opens its precomputed paint frame, and renders rect, text, and image batches into caller-owned RGBA8 memory. The C++20 consumer repeats the same calls through the C ABI, including `char8_t` interoperability.

The test covers configuration and target validation, 64-byte aligned reference context storage, readback, batch statistics, concurrent-target rejection, target/context release ordering, and preservation of caller pixels after native target release.

## Expected behavior

- Environment: 640×480 pixels, 16 px base font, tightly packed RGBA8, opaque white clear color.
- The package remains alive throughout frame use; no display-list construction, layout, parsing, or batching occurs in `athena_render_draw`.
- Fifteen commands form seven batches. The empty nested clip suppresses one batch, producing six draw calls.
- The complete pixel buffer has FNV-1a `0xB350F915`; selected rect, image, clip, and background pixels are checked independently.
- `golden/reference.png` is the corresponding 640×480 RGBA8 reference image. Pixel tolerance is zero for the portable backend.
- A second active target returns `ATHENA_STATUS_BUSY`; releasing a context with a live target returns `ATHENA_STATUS_INVALID_STATE`.

## References

- [CSS Backgrounds and Borders Level 3](https://www.w3.org/TR/css-backgrounds-3/): bounded background color/image behavior.
- [CSS Overflow Level 3](https://www.w3.org/TR/css-overflow-3/): clipping behavior implemented by this slice.
- [Athena reference renderer](../../../docs/reference-renderer.md): exact resource, glyph, and ownership contracts.

Coverage status is **IMPLEMENTING**. Browser screenshot comparison belongs to stage 3.4; this case pins the backend result rather than claiming full browser or CSS conformance.

## Pass criteria

Both C99 and C++20 executables return zero, print FNV-1a `0xB350F915`, report six draw calls, and pass all pixel and lifetime assertions. The manifest validator independently verifies the PNG checksum and decoded RGBA8 hash.

## Run

```sh
athena_reference_offscreen_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
athena_reference_offscreen_cpp20_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
```

Or configure the repository with CMake and run `ctest -R reference_offscreen --output-on-failure`.

Regenerate the checked RGBA8 output and PNG after an intentional rendering change:

```sh
athena_reference_offscreen_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb build/reference-current.rgba
python3 tools/encode_reference_png.py build/reference-current.rgba tests/cases/000042_reference_offscreen/golden/reference.png
python3 tools/check_manifests.py
```
