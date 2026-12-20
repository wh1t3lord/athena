# Athena conformance application

## Visual comparison

`athena_conformance` exposes the ordered numbered manifest and the first interactive visual case, `000047_source_to_pixel`. The visual path loads the baked package through two reads, opens its precomputed paint frame, renders caller-owned RGBA8 through the reference backend, and decodes the pinned Brave screenshot with Windows Imaging Component (WIC).

The left pane cycles through **Athena**, **Brave**, and **diff**. The right pane always shows Brave. Matching diff pixels are black; mismatches are magenta. The current fixture has zero different pixels and zero maximum channel delta at 640×480/DPR 1.

The application links `athena_implementation_bake_cpp11` because the visual path requires package, semantic, layout, paint, and reference-renderer features. Minimal implementation variants remain available to applications that do not use those features.

## Controls

- **Left/Right**: move through the ordered manifest with wraparound.
- **Held Left/Right**: immediate step, then a 350 ms delay and repeats every 90 ms using the shared `case_navigation` state.
- **Tab**: cycle the left pane through Athena, Brave, and diff.
- **Escape**: close the window.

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
