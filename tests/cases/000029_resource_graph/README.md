# 000029 — Resource graph and external reads

## What is tested

Versioned resource records, resource index/content-ID lookup, dependency ranges, embedded direct data, external-baked offsets, external-runtime callbacks, and two-read loading of the containing package.

## References

- `athena.h`, SECTIONS 07A, 08, and 26.
- `ATHENA_RESOURCE_MODE_EMBEDDED`, `EXTERNAL_BAKED`, and `EXTERNAL_RUNTIME`.
- Tests `000024_two_read_loader` and `000027_document_manifest`.

A browser reference is not applicable because this test validates binary resource metadata and I/O behavior rather than rendering.

## Inputs and environment

- Four resources: metadata-only CSS, embedded `abc`, external-baked `xyz`, and external-runtime `run!`.
- A content lookup section sorted by content ID/resource index and three directed dependencies.
- An instrumented callback that checks path, offset, range, and read count, with a forced short-read mode.
- A 16-byte `ATHR` sidecar header with version, resource count, and payload size.

## Expected behavior

- Resource index and content-ID lookups return the correct records through binary search.
- Embedded data is returned as a direct view without callback I/O; metadata and external resources reject direct-data access.
- Dependency views preserve source ranges and relation flags and reject forged ranges.
- External-baked read at resource offset 1 reads `yz` at sidecar offset 17. External-runtime read returns `run!` with the expected logical path.
- Short reads return `ATHENA_STATUS_IO_ERROR`; out-of-range requests and zero-length reads do not invoke the callback.
- The containing package loads with exactly two read callbacks.
- The application prints `athena resource graph smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan, without allocation, recursion, pointer fixups, or out-of-bounds accesses.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_resource_graph_smoke$' --output-on-failure
```
