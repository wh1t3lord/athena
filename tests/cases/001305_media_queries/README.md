# 001305 — Media Queries Level 3 evaluator

## What is tested

This case verifies `screen`, `print`, `all`, and unknown media types; `not/only/and/or`; nested conditional groups; width/height bounds; orientation; exact aspect ratio; and resolution. It also checks runtime/compile switches, malformed result bits, reference/D3D11 parity, and deterministic package generation.

Feature 116 and optional section 148 store 32-byte media records with numeric feature bounds and baked environment results. `athena_media_query_evaluate()` evaluates OR branches and ancestor groups without CSS parsing or DOM mutation.

## Inputs

- [`media.html`](input/media.html), [`media.css`](input/media.css), and [`media.athbake`](input/media.athbake) — 16 groups and 17 OR branches.
- [`browser-media.json`](golden/browser-media.json), [`browser-media.png`](golden/browser-media.png), and the twelve `browser-media-WxH.png` files — real Brave `matchMedia`, computed colors, and viewport screenshots at DPR 1. The print capture has a distinct `browser-media-print-640x480.png` filename.
- The twelve `media-WxH.rgba` files — reference-renderer output from the precomputed responsive variants.
- [`athena-media.json`](golden/athena-media.json) — Athena evaluator output for the same 14 environments.
- [`media-v1.athb`](golden/media-v1.athb), [`media-v1.rgba`](golden/media-v1.rgba), [`media-v1.json`](golden/media-v1.json), and [`media-manifest.txt`](golden/media-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

The responsive package has **39,744 bytes**, 41 sections, 33 Conditional records, 17 media records, 12 variant descriptors, 84 directory records, and FNV-1a `0xE72DB257`. Loading takes two sequential reads. The base frame has 15 commands/batches/draw calls and RGBA FNV-1a `0x7592C1C5`.

All **224 group/environment evaluations** match Brave `matchMedia` across 12 standard viewport sizes, 640×480, and print. The baked computed colors and base screenshot have **0 differing pixels / 307,200**, with D3D11/reference parity. All 12 responsive frames match their real viewport screenshots exactly: **0 differing pixels / 12,073,916**. Repeated, reversed-source-order, and CRLF bakes are byte-identical; both invalid manifests are rejected.

## Pass criteria

- Group IDs, OR branches, feature bounds, and baked result bits validate exactly.
- Every evaluator result matches Brave for the same environment.
- Every one of the 12 exact media variants matches its real viewport frame; a missing environment returns `PROFILE_MISMATCH`.
- Baked colors and full RGBA match Brave and D3D11 byte-for-byte.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed result bits are rejected.

## Run

```bat
py -3 tools/media_queries_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_media_queries_smoke.exe --disabled-smoke build/vs26/Debug/athena_media_queries_disabled_smoke.exe --variants-smoke build/vs26/Debug/athena_media_variants_smoke.exe --variants-d3d-smoke build/vs26/Debug/athena_media_variants_d3d11_smoke.exe --d3d-smoke build/vs26/Debug/athena_media_queries_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_media_(queries|variants)" --output-on-failure
```

Dynamic runtime relayout, all value units, and complete Media Queries Level 3 remain subsequent work. See [`docs/media-queries-3.md`](../../../docs/media-queries-3.md).
