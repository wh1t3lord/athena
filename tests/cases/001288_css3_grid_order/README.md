# 001288 — CSS Grid Level 1 order-modified placement and painting

## What is tested

This case covers stable `order` sorting for automatic and definite placement, order-modified painting, fully automatic cursor independence, and legal overlap between definite items. The normative reference is [CSS Grid reordering and accessibility](https://www.w3.org/TR/css-grid-1/#order-property).

Three containers exercise an overlap with order-dependent visible color, three fully automatic items with DOM orders 3/1/2, and a mixture of definite items plus one automatic item. DOM preorder remains unchanged.

## Inputs

- [`order.html`](input/order.html), [`order.css`](input/order.css), and [`order.athbake`](input/order.athbake) — three containers, fourteen tracks, and ten items.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`order-v1.athb`](golden/order-v1.athb), [`order-v1.rgba`](golden/order-v1.rgba), [`order-v1.json`](golden/order-v1.json), and [`order-manifest.txt`](golden/order-manifest.txt) — deterministic executable evidence.
- [`browser-order.json`](golden/browser-order.json) and [`browser-order.png`](golden/browser-order.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed order and rectangles.

## Expected behavior

The package has **8,192 bytes**, 34 sections, three containers, fourteen tracks, ten items, and ten ordered clips/commands/batches/draw calls. Package FNV-1a is `0x97C35A9A`, RGBA FNV-1a is `0x91208305`, and loading performs two sequential reads.

In the overlap, `overlap-b` paints first, the full-size `overlap-a` covers it, and `overlap-c` paints last in the second cell. The visible image is red except for the blue bottom-right cell. In the flow container, the order 1 green item takes column 1, order 2 blue takes column 2, and order 3 red takes column 3. In the definite container, the order 0 automatic yellow item takes the free second cell in row 1.

Placement uses a stable insertion sort over item indices and existing Display 3 order values. The paint builder maps those values to `stack_z_` and preserves stable command ordering. No DOM tree rewrite or new binary field is required. Repeated/reversed/CRLF bakes are deterministic and both invalid manifests are rejected.

Brave confirms all **13 named DOMRects** and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly.

## Pass criteria

- Automatic and definite placements follow stable order-modified document order.
- Definite overlap is accepted and its paint order matches Brave exactly.
- All 13 rectangles, Display 3 order values, package/RGBA identities, and D3D11 parity match.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_grid_order_smoke athena_css3_grid_order_d3d11_smoke --parallel 8
py -3 tools/grid1_order_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_grid_order_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_grid_order_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_grid_order" --output-on-failure
```

`fr` tracks, intrinsic `auto` tracks, and complete CSS Grid/WPT are not claimed. See [`docs/css-grid-1.md`](../../../docs/css-grid-1.md).
