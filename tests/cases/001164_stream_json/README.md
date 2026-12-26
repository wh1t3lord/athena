# 001164 — Streaming JSON SAX parser

## What is tested

Case `001164_stream_json` exercises `athena::json::basic_parser` against RFC 8259 grammar and the incremental SAX contract of Boost.JSON revision `926b8eda434bf76d0beb7ab2c49a9102cc60faf9`. The adapted implementation retains the Boost Software License 1.0 and its copyright notices in `athena.h`.

## Expected behavior

- Whole-buffer parsing, every two-buffer split, and one-byte chunks produce the same normalized semantic digest.
- Arrays, objects, keys, strings, literals, signed and unsigned integers, doubles, comments, trailing commas, and special floating-point literals.
- UTF-8 sequences across arbitrary boundaries, UTF-16 surrogate pairs, replacement behavior under the corresponding option, and malformed input rejection.
- Correctly rounded precise doubles, including `0.1`, minimum normal and subnormal values, maximum finite double, signed zero, overflow, and a discarded-precision tie case.
- Default inline depth, caller scratch for 64 levels, excessive-depth rejection, a 20,000-byte streamed string, sticky errors, reset, and feature-disabled C99 consumption.

The parser does not copy the input document. Unescaped runs and numeric trailing fragments are transient views valid only during a callback. The default 32 frames occupy inline parser storage; larger depth requires caller scratch or an explicit `memory_resource`.

## Run

```sh
cmake -S . -B build/vs22 -G "Visual Studio 17 2022" -A x64
cmake --build build/vs22 --config Debug --target athena_json_sax_smoke athena_json_sax_cpp20_smoke athena_json_disabled_smoke
ctest --test-dir build/vs22 -C Debug -R "json" --output-on-failure
```

## Pass criteria

All three executables return zero and print their success messages. No package or pixel golden is associated with this parser case. The bounded DOM `stream_parser` and serializer are subsequent parts of stage 1.10.

## Pinned Boost.JSON differential oracle

Run the external oracle through WSL:

```sh
wsl.exe -e bash -lc 'cd /mnt/d/prj/cpp/athena && python3 tools/check_json_oracle.py'
```

The tool verifies every dependency's exact Git commit, writes `build/json-oracle/revisions.txt`, compiles `json_oracle.cpp` in C++20 mode, and runs Boost's pinned `parse-vectors.hpp` against Athena. It compares acceptance, normalized DOM/SAX events, and precise numeric bit patterns for complete and one-byte feeds. Boost is used only by this build-only oracle; normal Athena targets do not include or link it.

SAX preserves every key event, while the bounded `stream_parser` implements last-key-wins object semantics. The harness also serializes each accepted document through Boost and Athena with one-byte reads, comparing exact output including duplicate-key replacement and scientific doubles.

The extended one-byte case `string_incomplete_surrogates_escape_valid` exposes a pinned upstream chunk anomaly. Boost's slow resume path at `basic_parser_impl.hpp:1697` retains the new leading surrogate without flushing the replacement already accumulated in its local temporary buffer; a buffer boundary can therefore lose one replacement. The harness requires Athena's whole and one-byte results to match each other and Boost's whole-buffer result, and reports this separately as `upstream chunk anomalies` instead of hiding the difference. The pinned upstream source and whole-buffer behavior are the reference evidence.
