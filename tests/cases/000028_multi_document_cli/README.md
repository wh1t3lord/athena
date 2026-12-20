# 000028 — Multi-document `athena_bake` integration

## What is tested

The real C++20 baker with multiple document scopes: canonical document IDs, default-document selection, forward navigation references, shared CSS/resources, interned strings, debug source maps, and two-read loading.

## References

- `athena.h`, SECTIONS 07A, 08, and 26.
- `tools/athena_bake.cpp`, `document`, `default-document`, and `reference` manifest commands.
- Tests `000026_bake_cli` and `000027_document_manifest`.

A browser reference is not applicable yet. This stage packages source-level document relationships; it does not claim semantic DOM construction, CSS parsing, resource-graph traversal, or rendering.

## Inputs and environment

- `multi.athbake` declares `home` before `admin`; canonical sorting assigns IDs `admin=0` and `home=1`, with `home` as the default.
- `reordered.athbake` changes document/source/default declaration order without changing semantics.
- Both documents share `shared/site.css` and `admin.txt`. Home also uses `home.css`.
- Navigation references are forward and backward: admin → home and home → admin.
- Separate manifests cover duplicate document/HTML/reference declarations and missing default/reference/HTML targets.

## Expected behavior

HTML/CSS payload expectations use canonical LF bytes matching the baker; binary resources remain byte-exact.

- The two manifest orders produce byte-identical release packages and byte-identical debug packages.
- The global source manifest contains five records. Shared CSS/resource records occur once and carry `ATHENA_SOURCE_FLAG_SHARED`; debug payload and maps are not duplicated per document.
- Admin has three source mappings; home has four. Mapping order is HTML, CSS by path, then resources. Both documents carry shared-style/resource flags, and only home has the default flag.
- Document names share the source string pool. Navigation lookup resolves both directions to the correct global HTML source index.
- Every generated package loads with exactly two reads. Invalid references, duplicates, and missing required targets produce no output or temporary file.
- Existing single-document manifests from test `000026_bake_cli` continue to work through an implicit document scope.
- The application prints `athena multi-document CLI smoke: success` and exits with code 0.

## Pass criteria

All CLI, metadata, sharing, source-map, navigation, and malformed-input checks pass on VS2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. No absolute paths, host pointers, or machine-specific ordering enter the package.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_multi_document_cli_smoke$' --output-on-failure
```
