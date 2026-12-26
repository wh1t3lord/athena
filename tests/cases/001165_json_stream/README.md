# 001165 — Bounded JSON stream parser and value

## What is tested

Case `001165_json_stream` covers the DOM-producing `athena::json::stream_parser` and shared read-only `value`, `array`, and `object` views.

## Expected behavior

- One-byte input produces a linear preorder document with shared key/text storage.
- Duplicate object keys retain only the last visible value. Iteration skips superseded records and reports the unique object size.
- Embedded NUL strings, empty objects, signed and unsigned integers, precise doubles, array iterators, object lookup, and checked out-of-range access.
- `write_some` early completion, `write` extra-data errors, `finish`, `release`, reset, runtime disable, and independent document lifetimes after parser reset.
- Default construction has no hidden allocator. A caller resource is required for DOM production.
- The fixed C++11 target reserves 96 nodes and 4096 text bytes, parses 64 streamed strings, and verifies bounded exhaustion when no reservation is available.

## Resource and API contract

`stream_parser` has independent temporary and value resource arguments. The parser uses inline frames for depth 32; larger depth can use caller scratch. DOM nodes and text start with bounded capacities and grow only when `ATHENA_REALLOCATION_ENABLED=1` and runtime growth are enabled. Explicit `reserve` establishes an initial budget. `release` transfers the document to `value`; copies of a value or view share its read-only document and extend its lifetime.

The API mirrors Boost.JSON's streaming operations with `error_code` outputs in place of throwing overloads. `string_view` is a non-owning view, and value copies share immutable storage rather than performing a hidden deep copy.

## Pass criteria

All targets return zero and preserve independent document ownership and bounded-resource behavior. No external Boost dependency is required.

## Run

```sh
cmake --build build/vs22 --config Debug --target athena_json_stream_smoke athena_json_stream_cpp20_smoke athena_json_fixed_smoke
ctest --test-dir build/vs22 -C Debug -R "athena_json_(stream|fixed)" --output-on-failure
```
