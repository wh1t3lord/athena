# Athena conformance application

## Visual comparison

`athena_conformance` exposes all **1,156 ordered numbered cases**. Cases `000047`–`000058` use interactive visual comparison; every other case opens a bounded registry metadata view containing `case.txt` and its input HTML/CSS. The metadata view is explicitly labeled as non-conformance evidence. Left/Right and held-key navigation traverse the complete manifest with wraparound, including the generated registry cases, and each window owns its navigation state.

The visual path loads a baked package through two reads, opens its precomputed paint frame or per-session zoom variant, renders caller-owned RGBA8 through the reference backend, and decodes the pinned Brave screenshot with Windows Imaging Component (WIC). The shared zoom package contains all 19 measured levels; additional intermediate levels use the validated shared references in `000048_zoom_025/golden`.

The left pane cycles through **Athena**, **Brave**, and **diff**. The right pane always shows Brave. Matching diff pixels are black; mismatches are magenta. The current fixture has zero different pixels and zero maximum channel delta at 640×480/DPR 1.

The application links `athena_implementation_bake_cpp11` because the visual path requires package, semantic, layout, paint, and reference-renderer features. Minimal implementation variants remain available to applications that do not use those features.

## Controls

- **Left/Right**: move through the ordered manifest with wraparound.
- **Held Left/Right**: immediate step, then a 350 ms delay and repeats every 90 ms using the shared `case_navigation` state.
- **Tab**: cycle the left pane through Athena, Brave, and diff.
- **Ctrl+plus/minus**: move through the measured 19-step zoom ladder with endpoint saturation.
- **Ctrl+wheel**: move one zoom step per notch.
- **Ctrl+0**: restore 100% and the original package sections.
- **Held zoom keys**: use the same immediate action, 350 ms delay, and 90 ms repeat interval.
- **Escape**: close the window.

Every changed percent selects a precomputed frame and matching real browser capture. The window owns its 8-byte zoom session and bounded scene. Case `000047` remains the identity baseline; zoom controls apply to `000048`–`000058`.

The native Win32 window has per-instance state through `GWLP_USERDATA`. Rendering uses `SetDIBitsToDevice` with top-down 32-bit pixels converted from RGBA to the Windows channel order. No mutable global application state or external GUI library is used. `user32`, `gdi32`, and `windowscodecs` are system libraries.

## Commands

```sh
# List all cases or select a nonvisual case
athena_conformance --root . --list
athena_conformance --root . --case 000005

# Open the interactive 000047 comparison
athena_conformance --root . --case 000047

# Select the initial left view
athena_conformance --root . --case 000047 --view diff
athena_conformance --root . --case 000047 --view athena
athena_conformance --root . --case 000047 --view brave

# Export the selected view as a PPM instead of opening a window
athena_conformance --root . --case 000047 --view athena --ppm build/athena-view.ppm

# Validate manifest, README files, rendering, native window, and held-key repeat
athena_conformance --root . --smoke
```

On non-Windows platforms `--smoke` renders the same Athena image and verifies the diff/mismatch model without creating a native window. Browser and diff PNGs are independently validated by `tools/check_manifests.py` and `tools/compare_png.py`. The Windows smoke creates a real hidden HWND, renders both images, drives navigation and view changes, and closes automatically.

`--view` and `--ppm` require `--case`. A different output directory can be selected by the caller; application-generated files belong under `build/` and are not committed.

## Reference

The visual fixture, browser provenance, and zero-tolerance comparison are defined in [browser-comparison.md](browser-comparison.md). The application uses the pinned `brave.png` captured by `tools/capture_brave.py`; it does not replace the browser image with an Athena-generated substitute. Browser version **159.1.101.67** is displayed alongside the current case identifier.
