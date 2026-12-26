# Athena semantic chunk streaming

## Scope

Semantic streaming loads external DOM/CSS/string chunks through bounded caller-owned CPU storage. It does not construct a runtime DOM, allocate a resident document, or perform HTML/CSS parsing. Inline semantic packages continue to use the two-read loader and remain byte-compatible.

`ATHENA_SEMANTIC_STREAM_ENABLED=1` requires `ATHENA_SEMANTIC_ENABLED=1`, `ATHENA_CPU_STREAMING_ENABLED=1`, and `ATHENA_PACKAGE_LOADER_ENABLED=1`. Stable feature bit 26 advertises the format. `athena_bake --semantic-stream` independently enables streamed output; `--chunk-bytes N` selects the maximum chunk size and implies streamed mode.

## Files and records

The main package contains ordinary source/document metadata, external semantic section records, and section 23, the chunk directory. The sidecar is `<output>.chunks`.

The sidecar starts with a 16-byte `ATCH` header:

- four magic bytes;
- 16-bit format version 1;
- 16-bit chunk count;
- 32-bit payload bytes;
- 32-bit zero reserved field.

Every 16-byte directory record contains a 32-bit absolute sidecar offset and size, plus a 16-bit section ID, first record, record count, and flags. Chunk IDs are their canonical zero-based indices in this directory. Raw string chunks use `ATHENA_SEMANTIC_CHUNK_BYTE_RANGE` and have no record indices. Other chunks contain complete semantic records only.

External section offsets are absolute in the sidecar and are never converted into main-payload pointers. `athena_package_section_view` returns `ATHENA_STATUS_UNSUPPORTED_FEATURE` for them. Generic section views reject direct pointer access, while stream open uses the section records as metadata.

Raw string sections use a compact stride chosen by the baker. Chunks have a uniform stride; the last chunk contains deterministic zero padding where necessary. This preserves `size % stride == 0` and full sidecar coverage without changing interned string lengths. String range reads expose only requested bytes, excluding padding. The writer uses bounded chunk storage and a 32-bit sidecar size, so padded payloads and the 16-byte header may exceed 65,535 bytes without requiring one contiguous 16-bit vector. Empty sections initialize validation at their own offsets, including documents with no attributes or class names.

## Opening and ownership

`athena_semantic_stream_open` receives:

- the already loaded main package;
- the first 16 bytes of the sidecar and its actual file size;
- caller-provided aligned memory computed by `athena_semantic_stream_layout`;
- a bounded `athena_semantic_stream_config_t`;
- an `athena_cpu_stream_read_callback_t` and caller I/O context.

Open validates format/feature versions, all external sections, directory ordering, complete chunk coverage, strides, counts, alignments, sidecar ranges, and the maximum chunk size. The sidecar payload is not read during open. The package and directory must outlive the session; only the sidecar header is required at initialization.

The layout contains session metadata, fixed payload slots, CPU state, and two scratch buffers. No operation grows this memory. Defaults use four 256-byte slots and four requests; `read_ahead` must be smaller than the slot count. Runtime CPU enablement is independent of compile-time support.

## Residency protocol

`athena_semantic_stream_acquire` uses binary lookup by section/record and returns a full record chunk:

- `PENDING`: I/O was queued or is still pending; no data pointer is available.
- `SUCCESS`: a direct view and slot generation are available and must be released.
- `BUSY`: no slot is available because all entries are pending or leased, or the lease count is exhausted.

`athena_semantic_stream_prefetch` queues by chunk ID without acquiring a lease. Acquire can queue a bounded number of subsequent chunks at lower priority. `athena_semantic_stream_pump_io` invokes callbacks only on the caller's selected I/O thread and publishes completed slots.

Fixed-slot enqueue reserves a specific payload slot until the request is released or cancelled. A successful view increments a 16-bit lease count. Entries with active leases cannot be evicted or cancelled. Released resident entries are evicted by least-recent use; empty slots are used before eviction. The memory ceiling never depends on document size.

Each slot has an independent 16-bit nonzero generation, advanced on reset/reuse. This prevents a stale view from matching a different CPU request with the same request-local generation. Release validates slot, generation, coverage, pointer, and range ownership.

## Ranges and cancellation

`athena_semantic_stream_range_start` begins a sequential byte range over any semantic section. `range_next` requests only the portion within the next chunk and advances after a successful acquisition. One range is active per session. Another start returns `BUSY`; an outstanding view must be released before the next step. The last release is followed by `ATHENA_STATUS_END_OF_STREAM`.

`athena_semantic_stream_cancel` cancels pending I/O or invalidates an unleased resident chunk. A read cancelled in flight is recycled only after its callback exits. `athena_semantic_stream_range_cancel` releases range ownership and applies the same rule. Failed or truncated reads return `ATHENA_STATUS_IO_ERROR`; their slots can be retried safely.

Acquire, prefetch, release, range operations, and cancellation are serialized by the session producer. `pump_io` is called explicitly on the I/O thread. No blocking wait, synchronous render-thread file I/O, hidden allocation, or unbounded queue is used. Before `athena_semantic_stream_release`, callers complete I/O, release all views, and close/cancel active ranges.

`ATHENA_SEMANTIC_STREAM_ENABLED=0` returns `ATHENA_STATUS_NOT_COMPILED` from layout/open and other stream operations.

## Determinism and verification

Test `000036_semantic_stream` pins a 1,024-byte main package and 1,886-byte sidecar with 15 chunks. It checks priority ordering, LRU, leases, read-ahead, multi-chunk byte ranges, EOF, in-flight cancellation, stale generations, and independent sessions. Test `000037_semantic_stream_cli` proves repeated/reverse-order reproducibility, alternate sizes, and stale sidecar removal. Test `001158_shared_strings` additionally streams a 65,400-byte string with repeated eviction and a fixed session ceiling. Test `001159_from_memory` produces the ATCH sidecar through the runtime C99 compiler and verifies the same range/eviction behavior; [`from-memory.md`](from-memory.md) separates compile-arena and stream-resident budgets. Existing inline and compatibility goldens remain unchanged.

New chunk metadata belongs in parallel optional sections and independent bit flags. Existing IDs, strides, and record meanings are stable. Incompatible format changes use the documented offline migration process.
