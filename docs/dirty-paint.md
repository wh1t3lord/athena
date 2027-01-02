# Dirty paint and immutable snapshots

## Scope

Athena provides bounded damage calculation and incremental rendering for immutable paint frames. Feature 115 and `ATHENA_DIRTY_PAINT_ENABLED` default to 1, with an independent runtime switch in the existing feature-extension bitmap. There is no mutable global cache or shared tracker.

The executable profile covers solid background transitions on reference and D3D11. Complex command coverage and complete damage tracking for arbitrary scene changes are subsequent work.

## Damage computation

`athena_damage_compute()` accepts previous/current frame views and a caller-provided array of up to 32 `athena_damage_rect_t` records. Each record is eight bytes with `uint16_t` x/y/width/height. A null previous frame produces one full-viewport region. Identical frames produce no regions.

Changed command, text, glyph, and clip bounds are merged when they overlap or touch. Background/color-only layout changes do not force a full redraw; other layout-box changes conservatively select it. Command-count changes, incompatible structural layout changes, transforms, and box shadows also select safe full repainting. A region-capacity overflow falls back to one full-viewport region rather than growing memory or dropping damage.

`athena_paint_snapshot()` copies the small frame view into caller-owned state. Package sections remain borrowed and immutable, so independent threads can open and copy views and compute damage concurrently without shared mutable state.

## Incremental rendering

`athena_render_draw_damage()` validates version, capacity, non-empty/non-overlapping bounds, and exact repainted-pixel count. It then reuses the ordinary reference or D3D11 draw loop with an optional region:

- only the region is cleared;
- region bounds intersect original paint clips and their axis flags;
- obvious non-intersecting solid rectangles are skipped;
- transformed and shadow commands use conservative full redraw during damage computation;
- actual draw calls and repainted pixels are accumulated in `athena_render_damage_stats_t`.

The region clear is counted as one draw call in both backends. Full-frame rendering through `athena_render_draw()` is unchanged. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled compute/draw returns `NOT_COMPILED`; malformed regions return `INVALID_ARGUMENT`.

## Executable evidence

Case `001304_dirty_paint` compares transition frames at 0 and 250 ms. The only damage is `(100,100,80,80)`, one 6,400-pixel region and two draw calls: clear plus changed solid. Reference and D3D11 output is byte-identical to the full frame and the existing real Brave PNG, with **0 differing pixels / 307,200**. The static sibling is unchanged. No-op, null-previous full redraw, overlap rejection, and runtime/compile disabling pass. Four C++20 workers complete 64 independent snapshot/damage computations.

The linked 7,936-byte transition package has FNV-1a `0xA275856C` and loads in two sequential reads. The incremental RGBA has FNV-1a `0x5BD785C5`.

Run:

```bat
py -3 tools/damage_evidence.py --smoke build/vs26/Debug/athena_damage_smoke.exe --disabled-smoke build/vs26/Debug/athena_damage_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_damage_d3d11_smoke.exe --threads-smoke build/vs26/Debug/athena_damage_threads_smoke.exe --check
```
