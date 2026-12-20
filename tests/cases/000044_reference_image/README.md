# 000044 — Reference image primitives

## What is tested

The C++20 image consumer draws an embedded 1×1 raw RGBA8 resource over an opaque background, checks its tint and alpha blending across the exact destination rectangle, and verifies two ordered batches. The full pixel hash and all four boundary sides are checked.

A separate C++20 integration test invokes the real `athena_bake --paint` on a structurally valid image whose payload contains eight bytes. Baking succeeds, while rendering returns `ATHENA_STATUS_UNSUPPORTED_FEATURE` without activating the target.

## Expected behavior

- Environment: 640×480 RGBA8, opaque white clear, zero pixel tolerance for the reference backend.
- The background command covers `(8,8)–(40,24)` with `0x808080FF`.
- The image command uses resource bytes `ABCD` (`41 42 43 44` hexadecimal), white tint, and the same destination rectangle.
- The resulting pixels are `0x6F6F70FF`; outside pixels remain `0xFFFFFFFF`.
- Two commands produce two draw calls and full RGBA8 FNV-1a `0xF49AA5C5`.
- Only exactly four bytes are accepted for the current raw RGBA8 resource representation. The malformed-data integration test verifies the explicit error path.

## References

- [CSS Backgrounds and Borders Level 3](https://www.w3.org/TR/css-backgrounds-3/#background-image): bounded background-image behavior.
- [Athena reference renderer](../../../docs/reference-renderer.md): resource ownership and current image limits.

Coverage status is **IMPLEMENTING**. PNG/JPEG decoding, multi-pixel sampling, external image upload, and browser image-rendering comparison are later work.

## Pass criteria

Both executables return zero. The image test verifies all destination pixels, boundaries, batch counts, and the full hash. The malformed-data test proves that the baker emitted a package and that the renderer rejected the invalid resource before drawing.

## Run

```sh
athena_reference_image_cpp11_smoke tests/cases/000044_reference_image/golden/image-v1.athb
athena_reference_image_cpp20_smoke tests/cases/000044_reference_image/golden/image-v1.athb
athena_reference_image_bake_smoke path/to/athena_bake tests/cases/000044_reference_image/input build/reference-image-work
```

Rebuild the valid package with `athena_bake --manifest tests/cases/000044_reference_image/input/image.athbake --output tests/cases/000044_reference_image/golden/image-v1.athb --paint`.
