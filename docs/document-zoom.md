# Document zoom and precomputed variants

## Scope

Athena document zoom changes the effective CSS viewport and selects a precomputed layout/display-list variant. It does not stretch a previously rendered bitmap. The implementation covers the supported basic layout profile, solid rectangles, nested clips, the 5×7 fallback glyph primitive, and the documented 1×1 image formats. Complete HTML/CSS/font/image conformance remains tracked separately in `TASKS.md`.

## Session and runtime API

`athena_zoom_config_t` is an independent caller-owned **8-byte** state containing `uint16_t percent` and an enabled switch. `athena_zoom_create()` returns 100% with the switch enabled when `ATHENA_ZOOM_ENABLED=1`; otherwise the state is disabled and mutating/opening zoom operations return `ATHENA_STATUS_NOT_COMPILED`.

```c
athena_zoom_config_t zoom = athena_zoom_create();
athena_paint_frame_t frame;
athena_zoom_set_percent(&zoom, 125u);
athena_status_t status = athena_paint_open_zoom(&package, 0, &zoom, &frame);
```

`athena_zoom_set_enabled`, `set_percent`, `step`, `reset`, and `effective_viewport` modify/read only the supplied session. Disabling the session preserves the stored percent but selects the original 100% frame. `step` saturates at 25% and 500%. Percent values between 25 and 500 can be baked; keyboard stepping uses the measured ladder below.

The switches are independent:

| Contract | Value |
| --- | --- |
| `ATHENA_ZOOM_ENABLED` | Compiles session and variant lookup support |
| `athena_zoom_config_t.enabled` | Selects stored percent versus 100% for one session |
| `ATHENA_RENDER_RUNTIME_ZOOM` | `0x08`; allows a zoomed frame in a render context |
| `ATHENA_RENDER_TARGET_ZOOMED` | `0x0004`; declares a physical target for a non-100% frame |
| `ATHENA_BMP_ENABLED` | Compiles bounded 24-bit 1×1 BMP decoding |
| `ATHENA_RENDER_RUNTIME_BMP` | `0x10`; enables BMP decoding in a render context |

`athena_render_config_create()` includes runtime zoom/BMP bits only when their corresponding compile-time support exists. Raw RGBA resources remain byte-exact and do not require the BMP switch.

## Offline baking

```sh
athena_bake --manifest site.athbake --output site.athb \
  --paint --viewport 640x480 --font-size 16 \
  --zoom 25,33,50,67,75,80,90,100,110,125,133,140,150,175,200,250,300,400,500
```

The CLI sorts and deduplicates up to 18 non-default percentages. It reuses builder storage but performs offline layout and display-list construction for every effective viewport. At least one non-default percent requires `--paint`. Omitting `--zoom`, or specifying only 100%, preserves the original package layout and bytes. Existing record types, IDs, and the 64-byte header are unchanged.

Optional sections 29–37 contain, respectively: 16-byte variant records, nested 24-byte directory records, and variant boxes/text/glyphs/profile/commands/batches/clips. Shared semantic tables, source strings, CSS, resources, and dependencies are stored once. Nested records contain relative offsets only; no pointers are serialized. Variant profiles are matched by binary lookup and validated before direct views are returned. A missing percent or profile returns `ATHENA_STATUS_PROFILE_MISMATCH`.

The original sections always represent 100%. `athena_paint_open_zoom` uses them directly at 100% or when the session is disabled. `athena_paint_open` retains its original behavior. No runtime cache, HTML/CSS parsing, DOM construction, relayout, display-list rebuilding, or allocation is performed by variant selection.

## Viewport and raster rules

The physical viewport is independent of OS DPR. General percentages use `floor(base_css_dimension * 100 / percent)`. The measured rational steps use exact ratios:

- 33% → `1/3`, 67% → `2/3`, 133% → `4/3`;
- 140% → `7/5`.

For a 640×480 physical viewport, examples are 25%→2560×1920, 67%→960×720, 125%→512×384, 150%→426×320, 400%→160×120, and 500%→128×96. A truncated CSS client width must not be multiplied back to obtain the target size. Each variant stores its base width/height, so 150% still targets 640×480 despite its 426-pixel CSS client width.

The raster maps CSS edges through the selected ratio and snaps them to the nearest physical pixel. This applies equally to reference/D3D11 geometry and clips. The 100% raster path is unchanged. These are geometric operations on precomputed CSS layout, not resampling of a completed image.

The BMP profile accepts exactly a 58-byte, uncompressed, 24-bit, 1×1 Windows BMP with a 40-byte DIB header, 54-byte pixel offset, one plane, and one padded four-byte BGR row. `biSizeImage` may be zero or four. Decoding returns RGBA8 with alpha 255. Other BMP dimensions/features and general image codecs belong to later stages.

## Measured controls

The pinned local Brave **159.1.101.67** exposes this 19-step keyboard ladder:

`25, 33, 50, 67, 75, 80, 90, 100, 110, 125, 133, 140, 150, 175, 200, 250, 300, 400, 500` percent.

The intermediate 133⅓% and 140% levels are included from measured browser behavior. `athena_conformance` supports Left/Right between visual numbered cases, Ctrl+plus/minus, Ctrl+wheel, Ctrl+0, and held-key repeat after 350 ms at 90 ms intervals. Cases `000048`–`000058` provide the shared zoom fixture; `000047` remains the original identity comparison. Each window owns its zoom/session/navigation state and one bounded scene.

## Browser evidence

`tools/capture_brave.py` drives an isolated browser process with a fixed viewport/DPR. Native Ctrl shortcuts and direct `IDC_ZOOM_*` commands were compared during development. Golden generation uses direct native commands to avoid Windows foreground variability, verifies actual `cssVisualViewport.zoom`, and captures with `fromSurface=true`. Pinch-only `Emulation.setPageScaleFactor` is not used as a substitute for document zoom. The capture helper closes only the process it created.

`tools/verify_zoom.py` bakes, renders, captures, and compares all 19 levels. Its `--resume` option reuses an existing Brave capture only after validating its driver, actual zoom factor, surface mode, and SHA-256. `tools/verify_zoom_wrapping.py` additionally captures `Range.getClientRects()` and verifies 3 lines at 100% and 6 at 125%.

The shared fixture is 16,064 bytes with 34 sections. Numbered cases `000048`–`000058` have independent README files, real Brave PNGs, black diff images, and zero-tolerance manifests. Case `000059` covers independent sessions and repeated bounded switching, `000060` covers controls, and `000061` covers transparent-text reflow without depending on font pixels.

## Verification commands

```sh
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH \
  --work build/zoom-verification
python3 tools/verify_zoom.py --browser PATH --baker PATH --runner PATH \
  --work build/zoom-verification --resume
python3 tools/verify_zoom_wrapping.py --browser PATH --baker PATH --runner PATH \
  --work build/zoom-wrapping-verification
python3 tools/check_manifests.py
```

All browser comparisons require 640×480, DPR 1, Brave 159.1.101.67, zero different pixels, zero maximum channel delta, and zero total channel delta.
