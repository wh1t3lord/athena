# 000031 — Binary compatibility and pinned golden package

## What is tested

The pinned 384-byte golden package, its content ID, C99 two-read loading, document/resource lookup, and MAJOR/MINOR/PATCH/directory/serialization-ABI compatibility rules.

## References

- `golden/single-document-v1.athb` and `golden/manifest.txt`.
- `athena.h`, binary header validation and two-read loader.
- `docs/binary-format.md`, compatibility and offline migration policy.

A browser reference is not applicable because this test validates binary compatibility rather than rendering.

## Inputs and environment

- Committed golden package: 384 bytes, FNV-1a `0x0A6184C2`, format `1.1.0`, serialization ABI 1, directory version 1.
- The same input is loaded on all supported compilers and language modes.
- Header variants cover a backward MINOR, a newer PATCH, future MAJOR/MINOR/directory versions, an incompatible serialization ABI, an invalid header size, unknown optional/required features, and the 2,730-section directory limit.

## Expected behavior

- Golden bytes and content ID remain unchanged. Loading uses exactly two callback reads and returns the original caller payload pointer.
- The golden contains one default document, six sections, and metadata resources accessible through the C99 lookup APIs.
- The current version, backward MINOR, and newer PATCH are accepted. A valid empty backward-MINOR package completes after one header read.
- Future MAJOR/MINOR/directory versions are rejected before payload I/O. Incompatible serialization ABI returns `ATHENA_STATUS_UNSUPPORTED_ABI`; wrong header size returns `ATHENA_STATUS_UNSUPPORTED_VERSION`.
- Every loader rejection checks both the package's reported read count and the actual callback count.
- Unknown optional features are accepted; unknown required features return `ATHENA_STATUS_NOT_COMPILED` after the header read.
- A directory larger than 65,535 bytes / 2,730 records is rejected with `ATHENA_STATUS_UNSUPPORTED_FORMAT` instead of being truncated.
- The application prints `athena compatibility smoke: success` and exits with code 0.

## Pass criteria

All checks pass on VS2013/2017/2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. The golden validator confirms exact size/content ID and header versions without rewriting the fixture.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_compatibility_smoke$' --output-on-failure
```
