# PMR string

## Purpose and feature switches

`athena::pmr::string` is a C++11-compatible, polymorphic-memory-resource string with an API shaped after safe `std::pmr::string` operations. It provides inline storage for short strings and contiguous caller-resource storage for larger text without introducing a global allocator or an implicit interning cache.

`ATHENA_STRING_ENABLED` and `ATHENA_REALLOCATION_ENABLED` are enabled by default; define either to `0` to remove that support. `ATHENA_FEATURE_STRING` has append-only feature ID 37. Physical growth also requires the runtime `enable_growth(1)` opt-in before reserve can grow an allocation. The targeted disabled target explicitly sets `ATHENA_STRING_ENABLED=0` and reports no feature 37.

The class is not serialized and is not part of the C99 ABI. Existing packages and their layouts are unchanged.

## Storage and ownership

The inline capacity is **15 bytes**, including room for the trailing null at index 15. Size and capacity use 32-bit values, so strings larger than the 16-bit vector limit are supported subject to the resource budget. `npos` is `0xFFFFFFFF`. On x64 the current object occupies 48 bytes; on x86 it occupies 40 bytes. These are implementation details, not a serialization ABI.

`data()`, `c_str()`, and iterators address the inline array or one contiguous resource allocation. The inline array and heap pointer are separate fields, avoiding union aliasing and making ownership transitions explicit. Growth normally selects capacities 31, 63, 127, and so on, or the exact requested size when necessary. Every allocation includes one trailing null. `clear()` retains capacity; `shrink_to_fit()` returns to inline storage when possible.

A string never owns its `memory_resource`. The resource must outlive the string and all views. The default resource pointer is null, which permits inline operations but rejects larger allocations with `ATHENA_STATUS_OUT_OF_MEMORY`. `system_memory_resource`, `fixed_buffer_resource`, and caller resources are supported through the existing C++ memory-resource API.

Copy construction retains the source resource and growth setting. Move construction steals a heap allocation when resources match; otherwise it copies through the destination resource. Move assignment clears the source after a successful cross-resource copy. `swap()` requires equal resources, matching the non-propagating allocator constraint.

## Checked and compatible operations

Read-only and lookup operations include size/length/capacity/empty, data access, iterators, `front`/`back`, `at`, `operator[]`, `try_at`, `compare` and its positional forms, `find`/`rfind`, first/last-of and first/last-not-of, `substr`, and `view()`. C++20 consumers additionally get `contains`, `starts_with`, and `ends_with`.

Mutation and resource operations include `assign`/`append` (including ranges), `insert`, `replace`, `erase`, `resize`, `reserve`, `shrink_to_fit`, `push_back`/`pop_back`, `clear`, `enable_growth`, and `swap`. Assignment, concatenation, comparison, and `operator+` follow the usual string forms. Embedded null characters are supported when a size is supplied.

Fallible operations return `athena_status_t` and retain the previous contents when an allocation or argument check fails. `status()` reports the most recent mutating operation's status. Constructors store allocation failure in the new object rather than throwing. This is the intentional exception-free counterpart to throwing standard-library overloads. `substr()` represents an invalid position with `ATHENA_STATUS_INVALID_ARGUMENT`; `try_at()` provides pointer-plus-status access.

`resource()` and `get_allocator()` expose the non-owning resource pointer. There is no default global allocator: this is the other deliberate difference from standard `std::pmr::string`, whose default allocator is the process-wide new/delete resource.

## Shared strings and cache policy

Mutable strings are **not** automatically deduplicated. Automatic hashing would add CPU work, collision handling, and resident memory to every append, including strings used only once. Immutable names that benefit from deduplication should use the existing shared-string records and explicit leases. `view()` supplies an allocation-free `athena_text_view_t` for those explicit interning/lookup paths without a second owner or an implicit cache.

Small strings use inline storage and avoid allocation entirely. Large strings remain contiguous for sequential access and direct views; no per-character linked list is introduced. Memory and cache comparisons must be measured against views/shared IDs before selecting a representation.

## Tests

Case `001163_pmr_string` exercises:

- empty/default strings and inline-only text, embedded nulls, and `char8_t` input;
- self-append, self-insert, self-replace, copy/move/swap, range operations, positional compare, and lookup boundaries;
- growth opt-in, reserve/shrink behavior, fixed-pool exhaustion, unchanged content after failure, and final resource balance;
- C++20 `starts_with`, `ends_with`, and `contains`;
- differential insert/replace/substr/append results against `std::pmr::string`;
- physical removal of feature 37.

See [`tests/cases/001163_pmr_string/README.md`](../tests/cases/001163_pmr_string/README.md) for build and run commands. The case is behavioral evidence and does not require a binary package or a pixel golden.
