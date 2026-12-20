# 000030 — Resource-mode CLI and sidecar integration

## What is tested

The real C++20 baker with embedded, external-baked, and external-runtime sources: deterministic main/resource packages, dependency graphs, content lookup, source maps, external callbacks, and malformed-input handling.

## References

- `athena.h`, resource sections 4, 14, and 15, plus resource lookup/read APIs in SECTION 26.
- `tools/athena_bake.cpp`, source modes and `depends` manifest command.
- Tests `000029_resource_graph` and `000028_multi_document_cli`.

A browser reference is not applicable yet. This stage validates resource metadata and I/O rather than HTML/CSS parsing or rendering.

## Inputs and environment

- `resources.athbake`: HTML/CSS metadata, embedded `font.bin`, external-baked `packed.bin`, and missing `runtime/missing.bin` with declared `size=5`.
- `reordered.athbake`: the same sources and dependencies in a different declaration order.
- Directed dependencies include `USES` and `PREFETCH` bits. A repeated dependency is merged into one record.
- Invalid manifests cover cycles, unknown dependencies, missing external-baked files, conflicting modes for one path, and invalid external-runtime sizes.

## Expected behavior

HTML/CSS payload expectations use canonical LF bytes matching the baker; binary resources remain byte-exact.

- Main packages and `.resources` sidecars are byte-identical across declaration orders and release/debug builds of the same mode.
- Embedded `FONT` is read through a direct view. External-baked `PACKED` occupies one 16-byte-header + six-byte-payload sidecar and reads `ACK` at absolute offset 17.
- Missing external-runtime input is accepted without bake-time I/O; five bytes are read later through the callback with the normalized logical path.
- Content lookup finds `PACKED`; dependency ranges contain the correct targets and relation bits. Header external-resource/preload flags are set.
- Debug source maps point to embedded payload offsets or the external-baked sidecar offset without duplicating resource bytes.
- Cycles and invalid inputs return errors and leave no main package, temporary file, or sidecar.
- The application prints `athena resource CLI smoke: success` and exits with code 0.

## Pass criteria

All CLI, deterministic-output, resource metadata, dependency, callback, and malformed-input checks pass on VS2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. Expected source sizes and debug offsets are derived from actual fixture bytes, so LF and CRLF checkouts are both supported. The main package always loads with exactly two reads; external reads use their separately instrumented callback.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_resource_cli_smoke$' --output-on-failure
```
