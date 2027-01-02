# 001305 — Media Queries Level 3 evaluator

## What is tested

This case verifies `screen`, `print`, `all`, and unknown media types; `not/only/and/or`; nested conditional groups; width/height bounds; orientation; exact aspect ratio; and resolution. It also checks runtime/compile switches, malformed result bits, reference/D3D11 parity, and deterministic package generation.

Feature 116 and optional section 148 store 32-byte media records with numeric feature bounds and baked environment results. `athena_media_query_evaluate()` evaluates OR branches and ancestor groups without CSS parsing or DOM mutation.

## Inputs

- [`media.html`](input/media.html), [`media.css`](input/media.css), and [`media.athbake`](input/media.athbake) — 16 groups and 17 OR branches.
- [`browser-media.json`](golden/browser-media.json) and [`browser-media.png`](golden/browser-media.png) — real Brave `matchMedia`, computed colors, and screenshot at 640×480/DPR 1.
- [`athena-media.json`](golden/athena-media.json) — Athena evaluator output for the same 14 environments.
- [`media-v1.athb`](golden/media-v1.athb), [`media-v1.rgba`](golden/media-v1.rgba), [`media-v1.json`](golden/media-v1.json), and [`media-manifest.txt`](golden/media-manifest.txt) — executable evidence.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.

## Expected behavior

The package has **10,240 bytes**, 32 sections, 33 Conditional records, 17 media records, and FNV-1a `0x43D6D3C8`. Loading takes two sequential reads. The baked frame has 15 commands/batches/draw calls and RGBA FNV-1a `0x7592C1C5`.

All **224 group/environment evaluations** match Brave `matchMedia` across 12 standard viewport sizes, 640×480, and print. The baked computed colors and screenshot have **0 differing pixels / 307,200**, with D3D11/reference parity. Repeated, reversed-source-order, and CRLF bakes are byte-identical; both invalid manifests are rejected.

## Pass criteria

- Group IDs, OR branches, feature bounds, and baked result bits validate exactly.
- Every evaluator result matches Brave for the same environment.
- Baked colors and full RGBA match Brave and D3D11 byte-for-byte.
- Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`; malformed result bits are rejected.

## Run

```bat
py -3 tools/media_queries_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_media_queries_smoke.exe --disabled-smoke build/vs26/Debug/athena_media_queries_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_media_queries_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_media_queries" --output-on-failure
```

Responsive frame variants, dynamic relayout, all value units, and complete Media Queries Level 3 remain subsequent work. See [`docs/media-queries-3.md`](../../../docs/media-queries-3.md).
