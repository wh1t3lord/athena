# 001192 — CSS1 background-image and repeat

## What is tested

This case validates 11 elements and 13 records in optional section 43 version 1. It covers `none`, embedded `url(...)`, default `repeat`, `repeat-x`, `repeat-y`, `no-repeat`, repeat reset, invalid repeat suppression, and the absence of implicit background-image inheritance.

A 1×1 embedded BMP distinguishes natural-size no-repeat rendering from stretched HTML `<img>` rendering. A 64×16 box contains 1024 tiles at default repeat, 64 tiles at repeat-x, and 16 tiles at repeat-y. Seven image groups produce 3,154 commands and seven clipped batches/draw calls. All 11 repeat/image computed values match Brave exactly.

Twenty origin/center assertions compare Athena reference RGBA with Brave's `fromSurface=true` PNG. The initial child correctly shows its parent's repeated background rather than inheriting an image declaration.

## Inputs

- [`background.html`](input/background.html) — standards-mode document with stable IDs and empty 64×16 blocks.
- [`background.css`](input/background.css) — image URLs and repeat declarations.
- [`background.athbake`](input/background.athbake) — HTML5 document, CSS1 profile, `css1-background` directive, embedded BMP, and dependency graph.
- [`pixel.bmp`](input/pixel.bmp) — 58-byte uncompressed 24-bit 1×1 image with RGBA `0x40C080FF`.
- [`browser-background.json`](golden/browser-background.json) — Brave Browser 159.1.101.68 computed images/repeats and DOMRects at 640×480, DPR 1.
- [`browser-background.png`](golden/browser-background.png) — real Brave `fromSurface=true` capture with pinned SHA-256.
- [`background-v1.athb`](golden/background-v1.athb) — deterministic 105,344-byte package.
- [`background-v1.rgba`](golden/background-v1.rgba) — Athena reference RGBA output.

Normative references are CSS1 [`background-image`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#background-image) and [`background-repeat`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#background-repeat).

## Expected behavior

`athena_css1_background` returns a 12-byte record containing node and image string IDs, signed Q4 position fields reserved for the following stage, repeat/attachment/position flags, and a zeroed reserved field. Default repeat sets both axis bits; no-repeat clears both; repeat-x/y select one axis. Invalid repeat declarations leave the default intact.

No-repeat emits one natural 1×1 image command. Repeat variants emit bounded tile commands with border-box clips. Existing HTML image elements retain their previous stretch path. Feature 53 has independent compile-time and runtime switches; the `css1-background` directive selects the versioned behavior for this document.

Package loading performs two sequential reads. The compile-disabled API returns `ATHENA_STATUS_NOT_COMPILED`; runtime disabling rejects section 43. A bake without the directive omits that section and preserves legacy behavior.

## Pass criteria

- All 11 records and repeat values match the CSS1 oracle and Brave with zero differences.
- The package contains 3,154 valid tile commands, seven batches, seven clips, and seven draw calls.
- Every tile is 1×1, inside its box, and clipped; all 20 origin/center samples match Brave.
- Repeated bakes are byte-identical and physical preorder is valid.
- C99 smoke validates records, geometry, pixels, two reads, and runtime switches; compile-disabled smoke validates feature removal.
- `tools/css1_background_evidence.py --bake <athena_bake> --smoke <athena_css1_background_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_background_smoke athena_css1_background_disabled_smoke -j 4
py -3 tools/css1_background_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_background_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_background_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

Background position, attachment, full shorthand, additional codecs, and complete CSS1 are outside this case's support claim.
