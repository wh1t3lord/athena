# Streaming JSON

Athena provides an incremental SAX parser, a bounded DOM producer, shared read-only values, and streaming serialization in `athena.h`. The implementation is adapted from Boost.JSON revision `926b8eda434bf76d0beb7ab2c49a9102cc60faf9` under Boost Software License 1.0, retaining the original copyright notices and source URL.

## Defaults and feature removal

`ATHENA_JSON_ENABLED` and `ATHENA_JSON_PRECISE_ENABLED` are enabled by default. Define either to `0` in the implementation and consumers to remove it. `ATHENA_FEATURES_DEFAULT=0` explicitly selects the whole-library minimal profile.

No global allocator, parser singleton, mutable global cache, exception, RTTI, `std::string`, or external Boost dependency is used. Boost is required only by the optional build-time differential oracle.

## External Boost.JSON adapter

Default Athena core does not require Boost and does not advertise feature 40. For an explicit external integration, include the Boost declarations before Athena:

```cpp
#include <boost/json/stream_parser.hpp>
#include "athena.h"
```

In exactly one implementation translation unit, include the Boost implementation once:

```cpp
#include <boost/json/src.hpp>
#define ATHENA_IMPLEMENTATION
#include "athena.h"
```

This activates `athena::json::external::stream_parser` and `ATHENA_FEATURE_JSON_EXTERNAL_BOOST` when `ATHENA_JSON_EXTERNAL_BOOST_ENABLED=1`. Setting that macro to `0` removes the adapter and feature 40 even if Boost headers are present. No Boost header is included automatically by Athena.

The adapter supports `reset`, chunked `write_some`, `write`, `finish`, `done`, `release`, parse options, and runtime `enable(false)`. Reset preserves the runtime disabled state. `boost::json::storage_ptr` and `boost::json::value` retain Boost ownership and allocation behavior; they are not converted into Athena's immutable value storage. Allocation behavior belongs to the supplied Boost resource.

`source_revision()` returns `926b8eda434bf76d0beb7ab2c49a9102cc60faf9`, and `source_url()` identifies the upstream Boost.JSON repository. Case `001167_boost_json_adapter` checks default core without Boost, explicit physical opt-out, resource ownership, chunking, `finish`/`release`, options, and runtime switching through the pinned oracle script.

## SAX parser

`athena::json::basic_parser<Handler>` accepts any buffer split, including every byte individually. Its handler receives synchronous `on_*` callbacks and transient `string_view` ranges; those ranges must not be retained after the callback.

```cpp
athena::json::parse_options options;
options.numbers = athena::json::number_precision::precise;
athena::json::basic_parser<handler> parser(options);
athena::json::error_code error;
parser.write_some(true, "[1,", 3, error);
parser.write_some(false, "2]", 2, error);
if (error || !parser.done())
    return 1;
```

The parser stores only continuation state and bounded numeric storage. Default depth 32 uses inline frames. Larger `max_depth` requires aligned caller scratch or an explicit `memory_resource`. `enable(false)` disables a parser at runtime; subsequent writes report `error::disabled`. Errors are sticky until `reset`.

Options cover comments, trailing commas, invalid UTF-8, invalid UTF-16, infinity/NaN literals, maximum depth, and number precision. UTF-8 and UTF-16 continuation state is preserved across input boundaries.

## Bounded DOM and stream parser

`athena::json::stream_parser` implements `reset`, `write_some`, `write`, `finish`, `done`, and `release`. `write_some` stops after a complete value and reports the consumed byte count. `write` additionally rejects extra data. `finish` reports incomplete input, and `release` transfers document ownership to `value`.

DOM production requires an explicit caller resource; no hidden default allocator is used. Temporary parser storage and value storage can use separate resources. Initial DOM capacity is 32 nodes and 256 text bytes. `reserve(nodes, chars, error)` establishes a larger initial budget. Growth requires compiled reallocation and runtime growth; `enable_growth(false)` disables subsequent growth while preserving existing data.

```cpp
athena::system_memory_resource memory;
athena::json::stream_parser parser(&memory);
athena::json::error_code error;
parser.write("{\"key\":[1,true]}", 16, error);
athena::json::value root = parser.release(error);
if (error || !root.is_object())
    return 1;
const athena::json::value first = root["key"][0];
```

Nodes form a linear preorder document with shared key/text storage. Objects retain the last visible duplicate key. `value`, `array`, and `object` copies share immutable document storage and extend its lifetime; they do not perform hidden deep copies. `try_at` reports missing indices and keys through `error::out_of_range`.

## Precise numbers

Precise parsing uses bounded 80-limb integer arithmetic, up to 768 significant digits, iterative division, and round-to-nearest-even. It does not use locale-dependent `strtod`. Signed and unsigned integer callbacks preserve their full 64-bit ranges. Floating-point overflow and underflow follow the pinned Boost behavior, including exponent overflow errors where applicable.

## Streaming serialization

`athena::json::serializer` traverses values without recursion or a whole-document temporary string. `read` accepts buffers as small as one byte. Strings use bounded escape buffers, and containers use inline frames or caller scratch for deeper documents.

Finite doubles use shortest round-trip scientific formatting, including `0e+00`, `-0e+00`, `1e+00`, and `5e-324`. `serialize_options::allow_infinity_and_nan` independently selects `Infinity`/`NaN` or the default `±1e99999`/`null` representations.

The serializer does not own the input value or raw string; keep them alive until `done()` returns true. `last_error()` reports invalid input, excessive depth, and disabled precise formatting.

## Verification

- `001164_stream_json`: whole input, every two-buffer split, one-byte input, UTF, malformed inputs, precise numbers, and feature removal.
- `001165_json_stream`: bounded DOM, duplicate keys, traversal, independent lifetimes, runtime policies, and fixed reservations.
- `001166_json_serialization`: exact scientific doubles, escapes, containers, special values, and one-byte output.
- `tools/check_json_oracle.py`: exact dependency revisions, Boost parse vectors, normalized semantic events, and byte-exact serialization comparisons. The current differential result is **879 comparisons, 0 mismatches**, including four duplicate-key serialization checks.

One upstream chunk anomaly is recorded explicitly for `string_incomplete_surrogates_escape_valid`: Boost's slow resume path at `basic_parser_impl.hpp:1697` can lose a replacement at a buffer boundary. Athena preserves the whole-buffer result under every split; the harness reports this separately rather than treating the upstream loss as the required behavior.

Run the oracle through WSL:

```sh
wsl.exe -e bash -lc 'cd /mnt/d/prj/cpp/athena && python3 tools/check_json_oracle.py'
```
