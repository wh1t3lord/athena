# Runtime from-memory source compilation

## Scope

The default-on `ATHENA_SOURCE_COMPILE_ENABLED` adds a C99 compiler for the currently supported HTML/CSS source subset; define it to `0` to remove the compiler. It turns caller-provided bytes into the same versioned ATHB package used by the offline tools. The binary loader and renderer consume that package without parsing text or rebuilding DOM, layout, or paint structures.

Feature bit **33**, `ATHENA_FEATURE_SOURCE_COMPILER`, reports availability when the compiler, baker, semantic image, basic layout, paint, and package loader are compiled. The implementation is C++11; declarations are C99. The public C ABI contains no STL objects, exceptions, RTTI, serialized pointers, or `char8_t` types.

The HTML 5.3 and CSS Level 3 profile identifiers currently select the supported subset described below. They do not indicate full HTML5/CSS3 conformance. Offline HTML 1.0 parsing remains a separate feature; later profile stages extend the shared binary representation.

## Compilation contract

The typical sequence is:

```c
athena_source_compile_config_t config = athena_source_compile_config_create();
athena_status_t status = ATHENA_STATUS_SUCCESS;
athena_source_session_t session;
athena_source_output_t output = {0};
athena_source_input_t input = {0};
uint16_t source_index = ATHENA_INVALID_ID16;

config.memory = arena;
config.memory_size = arena_bytes;
output.package = package_bytes;
output.package_capacity = package_capacity;

if (athena_source_compile_init(&session, &config) == ATHENA_STATUS_SUCCESS)
{
    input.logical_path = athena_text_view_from_z("index.html");
    input.bytes = athena_text_view_make(html_bytes, html_size);
    input.kind = ATHENA_SOURCE_KIND_HTML;
    input.resource_mode = ATHENA_RESOURCE_MODE_METADATA;

    if (athena_source_compile_add_source(&session, &input, &source_index) ==
        ATHENA_STATUS_SUCCESS)
    {
        /* Add CSS, resources, documents, references, and dependencies here. */
        status = athena_source_compile_finish(&session, &output);
    }
}
athena_source_compile_release(&session);
```

`athena_source_compile_add_source` copies and validates the input before returning. Text sources are normalized from CRLF/bare CR to LF; binary resource bytes are unchanged. The caller may release or overwrite its input arrays afterward. File input uses the same descriptor: the caller reads a file into its chosen bounded buffer and passes those bytes to `add_source`. Case `001159_from_memory` compares this path with the actual offline-baked file.

A session owns only its internal state and allocations requested through the explicitly enabled growth callbacks. The caller retains ownership of scratch memory, output memory, source arrays, and callback user data. `athena_source_compile_release` destroys session state and releases enabled callback allocations; it does not free the caller's arena or output buffers. Release after a failed initialization is safe.

`finish` can be called once. Cancellation is sticky for that session; a repeated `finish` returns `ATHENA_STATUS_INVALID_STATE`. A failed operation does not create an output file or invoke a hidden global allocator.

## Memory and runtime switches

`config.memory` and `memory_size` define the initial aligned arena. Source records, interned strings, DOM/CSS records, and output descriptors use bounded vectors and chunks. Exhaustion returns `ATHENA_STATUS_OUT_OF_MEMORY`; a mismatched pointer/alignment or invalid descriptor returns `ATHENA_STATUS_INVALID_ARGUMENT`.

The switches are independent:

| Compile-time feature | Runtime flag | Effect |
| --- | --- | --- |
| `ATHENA_SOURCE_COMPILE_ENABLED` | `ATHENA_SOURCE_COMPILE_SEMANTIC` | Compile linear DOM/CSS/string records; required by the current compiler. |
| `ATHENA_LAYOUT_ENABLED` | `ATHENA_SOURCE_COMPILE_LAYOUT` | Emit the supported precomputed basic-layout profile. |
| `ATHENA_PAINT_ENABLED` | `ATHENA_SOURCE_COMPILE_PAINT` | Emit ordered paint commands, batches, and clips; requires layout. |
| `ATHENA_SOURCE_COMPILE_ENABLED` | `ATHENA_SOURCE_COMPILE_DEBUG_SOURCES` | Embed eligible source bytes and emit source maps. |
| `ATHENA_SOURCE_COMPILE_ENABLED` | `ATHENA_SOURCE_COMPILE_RUNTIME_SOURCES` | Embed eligible source bytes with runtime-source flags. |
| CPU + semantic streaming | `ATHENA_SOURCE_COMPILE_STREAM` | Externalize semantic sections into an ATCH sidecar; layout/paint are not emitted in this mode. |
| `ATHENA_REALLOCATION_ENABLED` | `ATHENA_SOURCE_COMPILE_REALLOCATION` | Permit upstream allocation through the supplied callbacks after the initial arena is exhausted. |

The reallocation runtime flag requires both callbacks and the corresponding compile-time feature. Without it, no callback is used. A physically disabled compiler returns `ATHENA_STATUS_NOT_COMPILED` from every source operation; `athena_source_compile_config_create` remains available and `release` leaves a zeroed session.

With `ATHENA_REALLOCATION_ENABLED=0`, the existing `enable_growth` contract remains unchanged and returns `NOT_COMPILED`. Source compilation uses the separate `enable_bounded_growth` opt-in: it permits chunk allocation only when the memory resource reports `has_bounded_storage()` (fixed/pool storage or monotonic storage without an upstream resource). Heap-backed resources are rejected. The fixed C99/C++20 targets prove ordinary package parity and streamed large text without upstream allocation; requesting the reallocation runtime flag returns `NOT_COMPILED`.

Streaming bounds the resident binary reader, not the cost of the original source arrays. Compilation still uses the caller's bounded arena and can reject a document that exceeds it. The compile-time and stream-reader budgets must be evaluated separately.

## Documents and canonical output

`config.document_count` is the exact number of documents expected by `finish`. `add_document` starts an explicit document; otherwise the first source creates an implicit document named `document`. The default is selected by `default_document_id` or `athena_source_compile_set_default`.

Logical paths are relative UTF-8. Separators are normalized to `/`; empty and `.` components are removed. Absolute paths, drive-qualified paths, `..`, control bytes, malformed UTF-8, and conflicting duplicates are rejected.

Sources are canonicalized by path and documents by logical name. References, mappings, resource lookups, and dependencies are sorted into deterministic lookup ranges. The pre-canonical default-document ID is remapped after sorting, so reversed insertion order does not change the package.

An identical logical source may be attached to multiple documents. Path, kind, storage mode, external size, and every source byte must match. Conflicting data or attaching the same source twice to one document is rejected. Shared CSS applies only to documents that reference it; shared HTML is parsed once per attached document ID.

Navigation references name their target document and are resolved during `finish`. Dependencies name source resources and combine `ATHENA_RESOURCE_DEPENDENCY_USES` and `ATHENA_RESOURCE_DEPENDENCY_PREFETCH` bit flags. Missing targets and invalid/duplicate relations are rejected.

## Resource output modes

| Mode | Package representation | Caller responsibility |
| --- | --- | --- |
| `ATHENA_RESOURCE_MODE_METADATA` | Manifest and content metadata; no payload by default | Read or supply data later if required. |
| `ATHENA_RESOURCE_MODE_EMBEDDED` | Bytes in the sources section | Keep the output package alive while using direct views. |
| `ATHENA_RESOURCE_MODE_EXTERNAL_BAKED` | Absolute offsets into an `ATHR` resource sidecar | Provide `output.resources`; persist or consume its bytes. |
| `ATHENA_RESOURCE_MODE_EXTERNAL_RUNTIME` | Logical path and declared external size | Provide the resource through `athena_resource_read` on the I/O thread. |

External-baked/runtime resources remain external even when debug or runtime-source flags are enabled. External-baked output contains a 16-byte `ATHR` header followed by deterministic payload bytes. External-runtime HTML/CSS is rejected by the current runtime compiler because its source bytes are required for compilation; this mode is for resources.

Package, resource, and chunk outputs use separate caller buffers and capacities. A short output buffer returns `ATHENA_STATUS_OUT_OF_MEMORY`. `output.payload_alignment` reports the alignment required by the package loader.

## Streamed semantic output

`ATHENA_SOURCE_COMPILE_STREAM` writes semantic sections as external descriptors in ATHB and emits a 16-byte `ATCH` header followed by ordered bounded chunks. `config.chunk_bytes` selects the chunk size. The required feature bits include both semantic streaming and CPU streaming.

The compiler's string pool uses stable chunks with 32-bit serialized offsets and 16-bit string IDs. Internal lookups use the original contiguous string, so a string crossing a chunk boundary does not alter CSS behavior. Stream output reads directly from chunks. An ordinary non-streamed package uses a bounded flattened pool. The current implementation rejects a string pool larger than 65,535 bytes and oversized embedded/source byte sections with `ATHENA_STATUS_UNSUPPORTED_FEATURE`; streamed output uses chunks instead.

The resulting main package still loads with the two-read package API. ATCH data uses its separate `athena_semantic_stream_open`/range APIs and explicit I/O callback. The stream reader has fixed slots, explicit leases, generation-safe eviction, and no synchronous render-thread file I/O.

Case `001159_from_memory` verifies a 65,400-byte text node and a larger aggregate string pool. Eight passes with 256-byte chunks return identical bytes. Its reference stream session occupies 4,400 bytes and records 2,045 evictions; these are fixture results, not a minimum compile-arena size or a performance benchmark.

## Current source and rendering subset

The runtime parser currently accepts:

- UTF-8 HTML with explicit element nesting, comments, a simple doctype, attributes, text, and the standard void-element lookup;
- type and single `#id` CSS selectors;
- the basic `display`, `width`, `height`, `margin`, `padding`, `background`, `background-color`, `color`, `overflow`, `font-size`, and `background-image` declarations used by the existing profile;
- deterministic block/inline boxes, solid rectangles, background-image resource references, and rectangular hidden-overflow clips.

The following require later profile stages: full error recovery and implied HTML structure, complete entity decoding, general selector/cascade parsing, full CSS value grammar, complete text shaping/painting, tables/forms, scripting, and all historical/XHTML behaviors. An unsupported source construct returns an error; it is not silently promoted to a browser-compatible implementation.

## C++20 UTF-8 interoperability

C++20 `u8` literals have type `const char8_t[]`. Use `athena::make_literal(u8"...")` or `athena::make_text_view(pointer, byte_size)`: the adapter reinterprets only at the C++ boundary and returns the ordinary `athena_text_view_t` containing `const char*` and a 32-bit byte size. No conversion allocation or `std::u8string` is required. C99 and pre-C++20 callers use ordinary UTF-8 byte arrays.

## Verification

- `athena_from_memory_smoke`: exact offline package parity, two reads, RGBA parity, malformed input, cancellation, and OOM.
- `athena_from_memory_cpp11_smoke`: the same C99 scenario through a C++11 consumer.
- `athena_from_memory_cpp20_smoke`: independent/reordered sessions, shared resources, external I/O, growth callbacks, `char8_t`, and streamed large text.
- `athena_from_memory_disabled_smoke`: physical feature removal and `NOT_COMPILED` behavior.
- `athena_from_memory_fixed_smoke` and `athena_from_memory_fixed_cpp20_smoke`: bounded package parity and advanced streaming with `ATHENA_REALLOCATION_ENABLED=0`.

See [`tests/cases/001159_from_memory/README.md`](../tests/cases/001159_from_memory/README.md) for exact evidence and commands.
