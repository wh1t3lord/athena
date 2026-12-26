# 001159 — Runtime from-memory source compilation

## What is tested

This case exercises the C99 source compiler and its C++11/C++20 consumers without requiring a text parser during binary loading or rendering.

The checks cover:

- raw HTML/CSS byte arrays copied into a caller-owned compilation session;
- byte-identical output against the existing offline-baked `000047_source_to_pixel` package;
- two sequential package reads followed by the exact reference RGBA8 frame;
- C++11 consumption of the C99 API and C++20 `char8_t` adaptation;
- a physically disabled compiler returning `ATHENA_STATUS_NOT_COMPILED` for every operation;
- repeated, reordered, independent multi-document sessions and source lifetime after `add_source`;
- canonical document IDs, default-document selection, shared CSS/resources, navigation references, and dependency ranges;
- metadata, embedded, external-baked, and external-runtime resource policies;
- caller-controlled runtime growth callbacks and balanced release, plus `ATHENA_REALLOCATION_ENABLED=0` with bounded caller storage and `NOT_COMPILED` when those callbacks are requested;
- malformed UTF-8, cancellation, repeated `finish`, and bounded-memory failure;
- a 65,400-byte text node, a string pool larger than 65,535 bytes, bounded ATCH output, repeated range reads, and eviction under a fixed resident-memory budget.

The multi-document fixture contains `a-first.html` and `z-last.html`, one shared stylesheet, one shared embedded resource, a four-byte external-baked image, and a 16-byte external-runtime resource. The two input orders must produce identical package and resource-sidecar bytes. All input arrays are overwritten after `add_source` and before `finish` to prove that the compiler owns its copied input bytes.

## Expected behavior

For the existing `000047` HTML/CSS inputs, the runtime compiler emits the same **3,008-byte, 23-section package** as the current offline baker, including FNV-1a **`0x564C3601`**. Loading performs exactly two reads. The reference renderer produces FNV-1a **`0x1840DDC5`**, one draw call, and the same pixels as the existing Brave comparison.

The advanced fixture requires:

- two canonical documents and two navigation edges;
- one shared CSS record and shared-style/shared-resource flags on both documents;
- an `ATHR` sidecar with one four-byte payload and a total size of 20 bytes;
- a readable 16-byte external-runtime resource with checked callback ranges;
- balanced runtime allocation/deallocation callbacks;
- no output changes after source arrays are destroyed or reordered.

For streaming, the text node itself is 65,400 bytes; the CSS makes the aggregate string pool exceed 65,535 bytes. Eight full range passes return every byte in order. The reference run uses a 4,400-byte semantic-stream session and records 2,045 evictions. These values describe the fixed test configuration, not a universal compile-memory minimum.

The current runtime grammar is the documented subset in [`docs/from-memory.md`](../../../docs/from-memory.md). The HTML 5.3/CSS Level 3 profile identifiers select that subset; they do not assert full HTML5 or CSS3 conformance. Streamed semantic compilation and precomputed layout/paint are separate modes. A non-streamed string pool larger than 65,535 bytes returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`. Exhausting the caller arena returns `ATHENA_STATUS_OUT_OF_MEMORY` without hidden growth.

## References

- [`000047_source_to_pixel`](../000047_source_to_pixel/README.md): existing offline package, actual Brave capture, and zero-difference RGBA fixture.
- [Athena from-memory compilation](../../../docs/from-memory.md): descriptors, ownership, flags, resource policies, and current grammar limits.
- [Athena binary package format](../../../docs/binary-format.md): versioned header, sections, two-read loading, and external resources.
- [Bounded shared strings](../../../docs/shared-strings.md): IDs, external chunks, leases, and fixed stream residency.
- [CSS Syntax Module Level 3](https://www.w3.org/TR/css-syntax-3/): source tokenization context for the supported subset.

The existing Brave capture is **159.1.101.67**, 640×480 at DPR 1. No new browser image is substituted for the runtime output: the C99 test compares the rendered result with the already validated RGBA hash and with the byte-exact offline package.

## Pass criteria

All listed targets must build with warnings treated as errors and return zero:

- `athena_from_memory_smoke`;
- `athena_from_memory_cpp11_smoke`;
- `athena_from_memory_cpp20_smoke`;
- `athena_from_memory_disabled_smoke`;
- `athena_from_memory_fixed_smoke` and `athena_from_memory_fixed_cpp20_smoke` with `ATHENA_REALLOCATION_ENABLED=0`;
- the corresponding native Visual Studio project variants.

Package and sidecar comparisons use exact bytes, with no tolerance. The RGBA comparison uses the existing zero-tolerance fixture. Every range view is released, the stream finishes with no leased chunks, and growth callbacks have equal allocation/deallocation counts.

## Run

```sh
athena_from_memory_smoke \
  tests/cases/000047_source_to_pixel/input/index.html \
  tests/cases/000047_source_to_pixel/input/site.css \
  tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb

athena_from_memory_cpp11_smoke \
  tests/cases/000047_source_to_pixel/input/index.html \
  tests/cases/000047_source_to_pixel/input/site.css \
  tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb

athena_from_memory_cpp20_smoke
athena_from_memory_disabled_smoke
athena_from_memory_fixed_smoke \
  tests/cases/000047_source_to_pixel/input/index.html \
  tests/cases/000047_source_to_pixel/input/site.css \
  tests/cases/000047_source_to_pixel/golden/source-to-pixel-v1.athb
athena_from_memory_fixed_cpp20_smoke
```

Or use CMake:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_from_memory_smoke athena_from_memory_cpp11_smoke \
           athena_from_memory_cpp20_smoke athena_from_memory_disabled_smoke \
           athena_from_memory_fixed_smoke athena_from_memory_fixed_cpp20_smoke
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R 'athena_from_memory'
```

Generated packages, sidecars, logs, and screenshots remain under `build/`; this case adds no generated binary artifacts to the repository.
