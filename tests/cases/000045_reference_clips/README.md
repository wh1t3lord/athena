# 000045 — Reference clipping

## What is tested

The C99 consumer renders the paint fixture and checks the outer `overflow:hidden` clip, its nested zero-height intersection, batch command coverage, and preservation of the underlying body background.

The case distinguishes the outer clip boundary from the background already painted beneath it. It also checks both horizontal image edges and the final scanline inside the parent clip.

## Expected behavior

- Environment: 640×480 RGBA8, opaque white clear, zero pixel tolerance.
- The outer clip is `(12,56,616,64)` with no parent and depth zero.
- The nested clip is `(18,144,32,0)`, parent zero, depth one. Its image command remains present in batch five but produces no draw call.
- Seven batches therefore produce six draw calls. The nested region at `(20,145)` preserves body color `0x202020FF`.
- The complete output matches `000042_reference_offscreen`, FNV-1a `0xB350F915`.

## References

- [CSS Overflow Level 3](https://www.w3.org/TR/css-overflow-3/#valdef-overflow-hidden): bounded hidden-overflow behavior.
- [Athena display list](../../../docs/paint-frame.md): precomputed parent links and intersected rectangles.

Coverage status is **IMPLEMENTING** for rectangular overflow clipping. Other overflow values, rounded clips, transforms, and full browser comparison remain in their respective stages.

## Pass criteria

The executable returns zero after checking parent/depth geometry, outer and nested boundary pixels, underlying colors, the empty-batch draw-count policy, and the full output hash.

## Run

```sh
athena_reference_clips_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
athena_reference_clips_cpp11_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
```

Or run `ctest -R reference_clips --output-on-failure` after a CMake build.
