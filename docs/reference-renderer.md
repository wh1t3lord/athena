# Athena reference and D3D11 offscreen rendering

## Scope

Stage 3.3 consumes a validated `athena_paint_frame_t` and renders its existing rect, text, and image commands in batch order. The draw entry point does not parse HTML/CSS, construct DOM or layout records, or rebuild the display list. Package storage must outlive the frame and all borrowed glyph/resource views.

The portable reference backend writes caller-owned RGBA8 memory. The optional Windows D3D11 backend creates an actual device and pipeline and can render into an Athena-owned offscreen texture. Both produce identical bytes for the pinned paint fixture using opaque white clear color.

This is a bounded rendering slice: images are embedded 1×1 raw RGBA8 resources or the explicitly enabled 58-byte 24-bit BMP profile, glyphs use a built-in 5×7 lookup at 2× scale, and clips are axis-aligned rectangles. General image decoding, font shaping, atlas packing, transforms, and full browser comparison belong to subsequent stages. [Document zoom](document-zoom.md) adds precomputed viewport variants and per-session compile/runtime switches.

## Compilation and runtime selection

```cpp
#define ATHENA_PACKAGE_LOADER_ENABLED 1
#define ATHENA_SEMANTIC_ENABLED 1
#define ATHENA_LAYOUT_ENABLED 1
#define ATHENA_PAINT_ENABLED 1
#define ATHENA_BACKEND_REFERENCE_ENABLED 1
#if defined(_WIN32)
    #define ATHENA_BACKEND_D3D11_ENABLED 1
#endif
#define ATHENA_IMPLEMENTATION
#include "athena.h"
```

Feature bit 29 advertises the reference renderer; bit 14 advertises D3D11. Missing compiled support returns `ATHENA_STATUS_NOT_COMPILED`. The runtime backend is selected independently through `athena_render_config_t::backend`.

D3D11 runtime flags are bit flags:

- `ATHENA_RENDER_RUNTIME_ALLOW_WARP` permits WARP device creation;
- `ATHENA_RENDER_RUNTIME_FORCE_WARP` selects WARP explicitly for deterministic tests;
- `ATHENA_RENDER_RUNTIME_DIRECT_TARGET` enables caller-provided native render targets.

Reference rendering ignores D3D11 selection flags and requires caller pixels. `athena_render_config_create` returns a reference configuration with a 16,384-vertex bound and 393,216 bytes of D3D11 scratch. Both context size and alignment are queried through `athena_render_context_layout`; the reference context currently requires 64 bytes at 64-byte alignment.

## Caller-owned targets and lifetime

```c
athena_render_config_t config = athena_render_config_create();
config.clear_color = 0xFFFFFFFFu;
config.runtime_flags = 0u;

uint32_t context_bytes;
uint16_t context_alignment;
athena_render_context_layout(&config, &context_bytes, &context_alignment);
/* Allocate and align context_bytes using the application's memory resource. */

athena_render_context_t context;
athena_render_init(&context, context_storage, context_bytes, &config);

athena_render_target_t target;
athena_render_target_init(&target, 640u, 480u, pixels,
    640u * 480u * 4u, 640u * 4u);
athena_render_draw(&context, &frame, &target, &stats);
athena_render_readback(&context, &target);
athena_render_target_release(&context, &target);
athena_render_release(&context);
```

Pixels use RGBA8 channel order and `stride_bytes >= width * 4`. The buffer-size calculation is checked for overflow. `pixels == NULL` with `pixels_size == 0` is valid for native-only D3D11 output; a subsequent CPU readback returns `ATHENA_STATUS_INVALID_ARGUMENT`.

`athena_render_draw` borrows the target and activates it. One context cannot draw into another active target; it returns `ATHENA_STATUS_BUSY`. `athena_render_release` rejects a live target. After `athena_render_target_release`, native texture/view pointers are cleared while caller pixel bytes remain valid. A context is released only after all its targets are released.

The library performs no hidden heap allocation for context, pixel, or scratch storage. D3D11 device and native resource objects are created explicitly and owned by their context/target. `athena_render_readback` is an explicit synchronous staging operation; ordinary drawing does not issue a readback or block on a GPU query.

## Batches, primitives, and clipping

Batches retain their original order and command coverage. Rectangles use a white 1×1 texture on D3D11 or direct pixel filling in the reference backend. Text looks up each positioned glyph, skips spaces, and uses an outlined fallback for codepoints outside the built-in table. Images resolve their resource index and require exactly four embedded bytes or the bounded 58-byte BMP profile.

The current image path samples one RGBA8 texel across the command rectangle and multiplies it by the command tint. Invalid resource sizes return `ATHENA_STATUS_UNSUPPORTED_FEATURE` before drawing. External image resources are not decoded by this slice.

Clip coordinates use floor for the left/top and ceil for the right/bottom, bounded by the target. Zoomed geometry and clips first map CSS edges through the variant ratio and snap them to the nearest physical pixel. Parent clips are already intersected by the offline paint builder. Empty clips suppress drawing but leave their commands and batches visible in statistics. `draw_call_count` counts emitted nonempty batches, while `batch_count` reports all baked batches.

## D3D11 shader contract

`tools/shaders/athena_render.hlsl` contains the shared vertex/pixel source. The exact source, Windows SDK compiler identity, targets, flags, source SHA-256, binary SHA-256 values, and generated DXBC arrays are embedded in `athena.h` under `ATHENA_BACKEND_D3D11_ENABLED`.

Regenerate and validate with Windows SDK `10.0.26100.0` x64 tools:

```sh
python3 tools/embed_d3d_shaders.py --write
python3 tools/embed_d3d_shaders.py --require-fxc
```

`ATHENA_FXC` or `--fxc` can select that pinned compiler explicitly. The default check validates source identity, embedded metadata, DXBC structure, and byte-array formatting without requiring Windows. `--require-fxc` additionally compiles both profiles and compares every byte. No runtime shader compiler is used.

## Deterministic verification

- `000042_reference_offscreen`: two-read loading, rect/text/image batches, readback, lifetime, and full output FNV-1a `0xB350F915`.
- `000043_reference_text`: all glyph positions/masks, spaces, fallback codepoints, and FNV-1a `0x262F6B85`.
- `000044_reference_image`: raw RGBA tint/alpha, two batches, FNV-1a `0xF49AA5C5`, and rejection of an eight-byte image payload.
- `000045_reference_clips`: parent/nested/zero-area clipping and the six-draw-call policy.
- `000046_d3d11_offscreen`: real C99/C++20 WARP pipelines, native-only output, repeated draw/readback, and exact `memcmp` parity with the reference backend.

Reference image tolerance is zero. The recorded D3D11 result is specifically a WARP result. Stage 3.4 adds an actual [Brave source-to-pixel comparison](browser-comparison.md) for the bounded rect/clip fixture; broader browser and text comparisons remain separate work.
