# 000033 — Golden rebuild reproducibility

## What is tested

The real C++20 `athena_bake` executable rebuilding the pinned golden package from its original HTML/CSS manifest and proving byte-for-byte compatibility across repeated runs.

## References

- `tests/cases/000031_compatibility/golden/single-document-v1.athb` and `manifest.txt`.
- `tests/cases/000026_bake_cli/input/release.athbake`.
- `tools/athena_bake.cpp` and the deterministic C99 writer.

A browser reference is not applicable because this test validates deterministic binary packaging rather than rendering.

## Inputs and environment

- The committed 384-byte golden package with FNV-1a `0x0A6184C2`.
- The original release manifest and real CLI executable for the current platform.
- Two independent output paths in a build-only work directory.
- `.gitattributes` pins the source HTML/CSS to LF and the golden to binary, so checkout EOL settings cannot change the expected bytes.

## Expected behavior

- Both rebuilt packages have exactly 384 bytes and are identical to the committed golden.
- Both rebuilt packages have FNV-1a `0x0A6184C2`.
- The committed golden is never modified by the test.
- The application prints `athena golden rebuild smoke: success` and exits with code 0.

## Pass criteria

Both real CLI rebuilds match the golden on VS2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. A mismatch fails without modifying the pinned fixture.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_golden_rebuild_smoke$' --output-on-failure
```
