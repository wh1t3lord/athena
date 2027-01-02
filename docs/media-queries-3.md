# Media Queries Level 3 implementation notes

## Scope

Athena implements a bounded [Media Queries Level 3](https://www.w3.org/TR/mediaqueries-3/) evaluator for `screen`, `print`, `all`, and unknown media types. Supported grammar includes `not`, `only`, `and`, comma-separated OR branches, and nested conditional groups.

Supported features are `min-width`, `max-width`, `min-height`, `max-height`, `orientation`, `aspect-ratio`, `min-resolution`, and `max-resolution`. Width/height values are integer CSS pixels; resolution values are decimal `dppx` stored in Q8. Aspect ratios use exact cross multiplication, and orientation compares width with height. Print uses 300 dpi in the executable environment.

The binary contains a baked 640×480/DPR 1 base frame and 12 exact viewport variants with actual offline conditional-rule re-evaluation, layout, and painting. Runtime variant lookup does not perform relayout. Complete Media Queries Level 3 and all value units are not claimed.

## Binary and API model

Default-on feature 116 and `ATHENA_MEDIAQUERIES3_ENABLED` use the existing extension bitmap independently of Conditional 3. The manifest must enable `conditional3` before `mediaqueries3`.

Optional section 148 stores 32-byte `athena_media_query_t` records: Conditional group/source IDs, flags, media type, width/height bounds, aspect numerator/denominator, resolution bounds, baked viewport/DPR, and result bits. Each comma branch has its own record and shares the Conditional group index. Postfix Conditional records retain their existing 18-byte ABI and marker operations, so old packages remain unchanged.

`athena_media_query_at()` validates and returns a record. `athena_media_query_matches()` evaluates one record for an explicit environment without parsing. `athena_media_query_evaluate()` evaluates all OR branches and ancestor groups for a supplied viewport, DPR, and media type. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`.

Sections 149–157 add 16-byte exact viewport descriptors and precomputed layout/paint directories. `athena_media_variant_at()` exposes descriptor lookup, while `athena_paint_open_media()` opens a ready frame for a matching environment and returns `PROFILE_MISMATCH` for an unbaked one. It does not parse or relayout. The offline parser creates numeric records and baked match bits directly. Baked flags are revalidated by recomputing their recorded environment.

## Executable evidence

Case `001305_media_queries` has 16 groups and 17 OR branches covering width/height bounds, portrait/landscape, exact aspect ratios, resolution, `not/only/and/or`, nested conditions, print, and an unknown media type. The nested outer group is evaluated separately from its inner group, so group IDs are Conditional record indices rather than ordinal group numbers.

The responsive package is **39,744 bytes**, has 41 sections, 33 Conditional records, 17 media records, 12 variant descriptors and 84 directory records. Package FNV-1a is `0xE72DB257`. The base frame has 15 commands/batches/draw calls and RGBA FNV-1a `0x7592C1C5`.

Brave **159.1.101.68** supplies `matchMedia` for 12 standard viewport sizes, the 640×480 base, and print. All **224 group/environment evaluations** match Athena exactly. The baked colors and base PNG have **0 differing pixels / 307,200**, with D3D11/reference parity. Every one of the 12 responsive frames also matches its real viewport screenshot exactly: **0 differing pixels / 12,073,916** in total. Repeated, reversed-source-order, and CRLF bakes are byte-identical; two invalid manifests are rejected.

Run:

```bat
py -3 tools/media_queries_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_media_queries_smoke.exe --disabled-smoke build/vs26/Debug/athena_media_queries_disabled_smoke.exe --variants-smoke build/vs26/Debug/athena_media_variants_smoke.exe --variants-d3d-smoke build/vs26/Debug/athena_media_variants_d3d11_smoke.exe --d3d-smoke build/vs26/Debug/athena_media_queries_d3d11_smoke.exe --check
```

Refresh the browser oracle after reviewing an input or environment change:

```bat
py -3 tools/media_queries_capture.py --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe"
```
