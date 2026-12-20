# 000046 — D3D11 offscreen and CPU parity

## What is tested

C99 and C++20 consumers create a real D3D11 device and pipeline using `D3D11_DRIVER_TYPE_WARP`, embedded offline-compiled shader bytes, an input layout, vertex and constant buffers, texture views, point sampling, blending, viewport, and scissor state.

The test covers an Athena-owned native offscreen texture without caller pixels, explicit rejection of an impossible readback, native handle cleanup, an RGBA8 target with readback, repeated draws, target reuse, release ordering, and complete pixel comparison against the portable reference backend.

## Expected behavior

- Environment: Windows with D3D11 WARP, 640×480 RGBA8, opaque white clear, zero pixel tolerance.
- Both backends report 15 commands, seven batches, and six draw calls.
- The native-only target exposes a texture, render-target view, and shader-resource view until `athena_render_target_release`; its CPU readback request returns `ATHENA_STATUS_INVALID_ARGUMENT`.
- Two consecutive draws with readback produce the same bytes as the reference backend: FNV-1a `0xB350F915`.
- Native pointers and the internal-native flag are cleared on release. The caller retains ownership of pixel and context storage.
- On non-Windows systems the test requires `ATHENA_STATUS_NOT_COMPILED` for D3D11 layout and initialization, and checks that feature bit 14 is absent. This is an explicit availability assertion, not a GPU test result.

## References

- [Direct3D 11 API](https://learn.microsoft.com/en-us/windows/win32/direct3d11/atoc-dx-graphics-direct3d-11): device, pipeline, and offscreen resource behavior.
- [Athena reference renderer](../../../docs/reference-renderer.md): backend flags, ownership, and parity contract.
- `tools/shaders/athena_render.hlsl`: exact source embedded as D3D11 shader bytes.

The recorded Windows result is a real **WARP pipeline PASS** for this fixture. Hardware-vendor coverage and other graphics APIs are tracked separately.

## Pass criteria

On Windows, both executables return zero after full `memcmp` parity and all lifetime assertions. On other platforms, both return zero only after verifying the documented `NOT_COMPILED` behavior. `python3 tools/embed_d3d_shaders.py --require-fxc` reproduces both embedded arrays using Windows SDK `10.0.26100.0` x64 `fxc`.

## Run

```sh
athena_d3d11_offscreen_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
athena_d3d11_offscreen_cpp20_smoke tests/cases/000040_paint_frame/golden/paint-v1.athb
python3 tools/embed_d3d_shaders.py --require-fxc
```
