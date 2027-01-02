# 001297 — CSS Grid Level 1 upstream inventory and explicit grid size

## What is tested

This case executes the pinned WPT [`explicit-grid-size-001.html`](https://github.com/web-platform-tests/wpt/blob/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-grid/grid-definition/explicit-grid-size-001.html) fixture at revision `4ad746aa56904f76f7ae069c404c66de1e30564d`, with a localized stylesheet and deterministic IDs. It verifies area-derived explicit tracks, default implicit tracks, mixed template/area dimensions, auto-height flow, and the `pink` named color.

The inventory also includes [`grid-align-baseline-001.html`](https://github.com/web-platform-tests/wpt/blob/4ad746aa56904f76f7ae069c404c66de1e30564d/css/css-grid/alignment/grid-align-baseline-001.html) as an explicit pending input for vertical inline-axis baseline and text intrinsic work. Every input has a `.url` provenance sidecar.

## Inputs

- [`explicit-grid-size-001.html`](input/upstream/explicit-grid-size-001.html) and [`grid-align-baseline-001.html`](input/upstream/grid-align-baseline-001.html) — unmodified pinned WPT sources.
- [`explicit.html`](input/explicit.html), [`explicit.css`](input/explicit.css), [`grid.css`](input/grid.css), and [`explicit.athbake`](input/explicit.athbake) — deterministic localized input; inline upstream style is moved unchanged into the shared source pipeline and body margins are reset for stable flow.
- [`wpt-inventory.txt`](input/wpt-inventory.txt) — one supported, one pending, zero excluded inputs.
- [`explicit-v1.athb`](golden/explicit-v1.athb), [`explicit-v1.rgba`](golden/explicit-v1.rgba), [`explicit-v1.json`](golden/explicit-v1.json), and [`explicit-manifest.txt`](golden/explicit-manifest.txt) — executable evidence.
- [`browser-explicit.json`](golden/browser-explicit.json) and [`browser-explicit.png`](golden/browser-explicit.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed track lists.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

The package has **48,128 bytes**, 37 sections, eleven containers, 34 tracks, 27 items, and 38 clips/commands/batches. Loading performs two sequential reads. Package FNV-1a is `0x3C847B4A`, RGBA FNV-1a is `0x2D42C585`; 36 draw calls are issued for the visible viewport.

Default grids create one implicit track per axis. Area-only grids use their area dimensions without the implicit flag. Mixed template/area grids keep template values for declared tracks and AUTO values for area-derived tracks. Auto-height containers resolve to 10, 50, 10, 100, 20, 50, 10, 100, 20, 60, and 100px, so following flow siblings no longer overlap.

All **27 upstream `data-offset`/size checks** and all eleven computed track lists match. Brave confirms **0 differing pixels / 307,200**, and D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

## Pass criteria

- Every upstream item has the expected relative offset and size, and every container has the expected computed track list.
- Default/area/template flags and auto-height flow are correct.
- Package and RGBA identities reproduce byte-for-byte and D3D11 matches reference.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_upstream_smoke athena_css3_grid_upstream_d3d11_smoke --parallel 8
py -3 tools/grid1_upstream_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_upstream_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_upstream_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_upstream" --output-on-failure
```

Vertical inline-axis baseline and complete CSS Grid/WPT remain subsequent work. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
