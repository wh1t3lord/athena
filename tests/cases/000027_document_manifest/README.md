# 000027 — Multi-document manifest and lookup

## What is tested

Versioned document records, document-source mappings, navigation references, stable 16-bit document IDs, binary lookup, direct source-range views, and two-read loading of a multi-document package.

## References

- `athena.h`, SECTIONS 07A, 08, and 26.
- `ATHENA_PACKAGE_SECTION_DOCUMENTS`, `DOCUMENT_REFERENCES`, and `DOCUMENT_SOURCES`.
- Tests `000024_two_read_loader` and `000025_deterministic_bake`.

A browser reference is not applicable because this test validates binary metadata and lookup behavior rather than rendering.

## Inputs and environment

- Two canonical documents with IDs 0 and 1, names `home` and `admin`, and default document ID 1.
- Three source mappings covering HTML, CSS, and a resource.
- One navigation reference from document 0 to document 1.
- An unknown document ID, a forged out-of-range source view, and the reverse navigation query.

## Expected behavior

- The C99 writer serializes the 20-byte document and 8-byte mapping/reference records without pointers.
- The package loads with exactly two callback reads and preserves document count/default ID metadata.
- Document lookup finds IDs through binary search; unknown IDs return zero.
- Source lookup returns direct, correctly bounded subviews of the shared mapping section and rejects forged ranges.
- Navigation lookup returns the source HTML index only for the existing directed relation.
- The application prints `athena document manifest smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan, without allocation, recursion, out-of-bounds access, or pointer fixups.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_document_manifest_smoke$' --output-on-failure
```
