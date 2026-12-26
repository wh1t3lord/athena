# 001158 — Bounded shared-string storage

## What is tested

This case validates Athena's shared-string representation and the way it is consumed through C99, C++11, and C++20 callers. It covers stable 16-bit string IDs, complete byte comparison during lookup, deduplication, FNV-1a collisions, external string chunks, explicit view leases, eviction, repeated access, and a fixed memory ceiling.

The main input is [`index.html`](input/index.html). It contains two distinct IDs, `LGKDIUXG` and `GMIIZGAK`, which both produce FNV-1a `0x1B75C11C`. Their complete byte sequences differ and must resolve to different interned string and DOM IDs. Both elements also contain the text `shared`; its two text nodes must reference the same interned string ID.

The C++20 runner generates an independent document with a 65,400-byte text node and bakes it through `athena_bake --semantic-stream --chunk-bytes 256`. Eight full passes read that string through external 256-byte chunks. The runner also measures linear stack lookup versus the binary interned-table lookup over 32,768 identical queries. Timing is reported without assuming that either method is faster on every compiler or machine.

This case also verifies the string-related policy across applications and offline tests: bounded char arrays, `athena_text_view_t`, and `std::filesystem::path` are used instead of `std::string` and `path.string()` conversions. The C++20 `char8_t` integration example remains valid because `char8_t` never enters the C ABI.

## Inputs

- [`index.html`](input/index.html): colliding IDs and two shared text nodes.
- [`site.css`](input/site.css): selectors for both IDs.
- [`shared.athbake`](input/shared.athbake): deterministic HTML/CSS source declarations.
- `build/shared-strings-bake-work/index.html`: generated 65,400-byte text fixture, created only under the build directory.
- `build/shared-strings-bake-work/huge.athb` and `.chunks`: generated streamed package and sidecar.

The committed semantic package is [`shared-v1.athb`](golden/shared-v1.athb), 1,408 bytes across 16 sections, with FNV-1a `0xBC35FB0C`. It uses one document and two sources and loads through the instrumented two-read API.

## Expected behavior

- The two colliding IDs resolve to different DOM nodes and different interned string IDs, even though their FNV-1a values are equal. Lookup compares every byte and is case-sensitive.
- The two `shared` text nodes reuse one string ID. Linear stack search and binary table lookup return the same ID for both collision inputs and for shared text.
- The huge text node has one interned record with `size == 65400`. Its sidecar can exceed 65,535 bytes after chunk padding and the 16-byte header; the writer does not require one contiguous 16-bit vector.
- External chunks preserve absolute sidecar offsets, section coverage, string lengths, and record boundaries. Empty sections start validation at their own offsets, including documents without attributes.
- A second range operation while a view is leased returns `ATHENA_STATUS_BUSY`. Releasing the view allows progress. Eviction and rereading are generation-safe and keep `resident_chunks <= slot_count` with zero leased chunks after each pass.
- Eight passes return exactly 65,400 `x` bytes each. The default stream session remains 4,400 bytes, independent of the huge string, with 2,045 evictions in the reference run.
- Repeated builds and reordered manifests produce byte-identical small packages. The previous `000036_semantic_stream` main package and `.chunks` sidecar also remain byte-identical.
- Applications and CLI tests retain their existing command-line and rendered output while using bounded text storage.

## Pass criteria

- C99, C++11, and C++20 consumers load the committed package with two reads and verify both colliding IDs, full-byte comparisons, stable deduplication, and missing/case-mismatched lookup rejection.
- The C++20 runner verifies the small golden, deterministic reordered output, all huge-string bytes, lease blocking, repeated eviction, fixed 4,400-byte session memory, and 2,045 evictions.
- Linear-stack and binary lookup return identical IDs for 32,768 queries each. The output records elapsed microseconds for comparison without a machine-independent timing threshold.
- `tools/check_manifests.py` validates the package size/hash, collision metadata, input hashes, and source text policy. `std::string`, `std::to_string`, `std::stoul`, and `path.string()` are rejected in application/tool/test C++ sources by the source contract.

## Run

From the repository root:

```sh
cmake --build build/dev-zoom --config Debug --target \
  athena_bake athena_shared_strings_smoke athena_shared_strings_bake_smoke

build/dev-zoom/Debug/athena_shared_strings_smoke.exe \
  tests/cases/001158_shared_strings/golden/shared-v1.athb

build/dev-zoom/Debug/athena_shared_strings_bake_smoke.exe \
  build/dev-zoom/Debug/athena_bake.exe \
  tests/cases/001158_shared_strings/input \
  tests/cases/001158_shared_strings/golden/shared-v1.athb \
  build/shared-strings-bake-work

py -3 tools/check_manifests.py
```

Use `athena_shared_strings_cpp11_smoke` or `athena_shared_strings_cpp20_smoke` for the corresponding consumer language mode, and remove `.exe` on non-Windows hosts.

Evidence: [`manifest.txt`](golden/manifest.txt), [`shared-v1.json`](golden/shared-v1.json), and [`shared-v1.athb`](golden/shared-v1.athb).
