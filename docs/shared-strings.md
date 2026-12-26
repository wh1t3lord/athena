# Bounded shared strings

## Storage and lookup

Athena stores semantic strings as UTF-8 bytes in a linear pool. Each `athena_interned_string_t` contains a 32-bit offset, a 16-bit byte length, and a reserved 16-bit field, for a stable eight-byte record. DOM, attribute, selector, and declaration records refer to those strings by 16-bit IDs rather than duplicating text.

`athena_semantic_string` returns a borrowed `athena_text_view_t`. `athena_semantic_string_find` performs binary lookup in the sorted string table and compares every byte before accepting a match. FNV-1a is a content/change identifier, not a string identity: colliding values must remain distinct IDs. `std::string` is not used by the library, applications, tools, or test C++ sources; bounded char arrays, byte-counted views, and native path handles are used instead. C++20 `char8_t` is converted at the API boundary without entering the C ABI.

The offline builder interns duplicate bytes once and sorts the final table deterministically. Direct consumers need no string cache or pointer fixups after loading a binary package.

## Collision and deduplication evidence

Case [`001158_shared_strings`](../tests/cases/001158_shared_strings/README.md) uses `LGKDIUXG` and `GMIIZGAK`, both with FNV-1a `0x1B75C11C`. They produce different DOM and interned IDs. Two text nodes containing `shared` reuse one ID. A linear stack search and binary table lookup produce identical IDs for both collision inputs and for shared text.

The committed package is 1,408 bytes across 16 sections, FNV-1a `0xBC35FB0C`, loaded through two reads. Reordered manifests and repeated builds reproduce it exactly.

## Huge strings and external chunks

A 65,400-byte text fixture is baked as a streamed semantic package. The string pool is divided into 256-byte chunks with deterministic padding and an `ATCH` header. Sidecar offsets and sizes are 32-bit; writer storage is chunked rather than one contiguous 16-bit vector, so padding and the header can take the sidecar beyond 65,535 bytes without changing the format.

The writer emits the header and then bounded chunks in order. The first 16 internal bytes are reserved for header accounting and are not duplicated in the output. Main-package and sidecar bytes from earlier goldens remain byte-identical.

Stream validation initializes expected offsets for every section, including empty sections. Consequently, documents without attributes or CSS class names do not fail merely because they have no first chunk.

## Leases and memory ceiling

`athena_semantic_stream_acquire` returns a full record chunk with `first_record` and `record_count`; individual records are addressed by their index relative to `first_record`. A successful view takes a lease and must be released. A second range operation while a view is outstanding returns `ATHENA_STATUS_BUSY`.

Eight complete passes over the 65,400-byte string return exactly the same bytes. The default stream session occupies 4,400 bytes and has four payload slots. The reference run records 2,045 evictions, no leases after each pass, and no growth with document size. In-flight chunks and leased residents cannot be evicted.

## Linear versus binary lookup

The C++20 runner measures 32,768 linear stack searches and 32,768 binary table lookups for the same ID. One VS2022 x64 Debug run reported 9,679 microseconds for linear search and 5,746 microseconds for binary lookup. These are environment-specific measurements, not performance guarantees or pass/fail thresholds. Correct IDs, deterministic output, bounded memory, and safe eviction are the acceptance criteria.

## Verification

- `athena_shared_strings_smoke` — C99 two-read, collision, stable ID, and full-byte checks.
- `athena_shared_strings_cpp11_smoke` and `athena_shared_strings_cpp20_smoke` — language interoperability.
- `athena_shared_strings_bake_smoke` — deterministic rebuild, huge streamed ranges, lease blocking, repeated eviction, memory ceiling, and timing.
- `athena_from_memory_cpp20_smoke` — the same bounded reader contract after runtime source compilation, including a 65,400-byte text node and chunked string-pool serialization. See [`from-memory.md`](from-memory.md).
- `tools/check_manifests.py` — package/collision/input evidence and source string policy.
- Existing `000036_semantic_stream` and `000037_semantic_stream_cli` goldens remain byte-identical.

See the [numbered case README](../tests/cases/001158_shared_strings/README.md) for exact commands and pass criteria.
