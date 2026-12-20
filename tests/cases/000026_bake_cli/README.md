# 000026 — `athena_bake` command-line integration

## What is tested

The real C++20 `athena_bake` executable with real HTML and CSS files: deterministic release/debug builds, normalized source manifest paths, content IDs, optional embedded sources, debug-only source maps, profile overrides, two-read loading, and rejection of malformed inputs without partial output.

## References

- `tools/athena_bake.cpp` and `athena.h`, SECTIONS 07A and 28.
- Test `000025_deterministic_bake` for the shared C99 writer.
- Test `000024_two_read_loader` for the loading contract.

A browser reference is not applicable because this test validates binary packaging rather than rendering. These original manifests do not request `--semantic`; bounded semantic parsing and lookup are covered by tests `000034` and `000035`.

## Inputs and environment

- `input/index.html` links to `input/styles/site.css`.
- `input/release.athbake` selects HTML 5.3 and the CSS Level 3 manifest. Source order intentionally differs from canonical path order, and `./index.html` checks normalization.
- `duplicate.athbake`, `escape.athbake`, and `missing.athbake` cover normalized duplicate paths, parent traversal, and missing files.
- The test runs the CLI repeatedly into a build-only work directory. No generated package is committed.

## Expected behavior

HTML/CSS payload expectations use canonical LF bytes matching the baker; binary resources remain byte-exact.

- Repeated release builds are byte-identical; repeated debug builds are also byte-identical.
- The source manifest is sorted as `index.html`, `styles/site.css`, contains relative slash-separated paths and deterministic FNV-1a content IDs, and contains no machine-specific root.
- Release output omits source bytes and maps. Debug output embeds source bytes and 24-byte whole-source map records. `--runtime-sources` embeds bytes with the independent runtime-source flag and no debug maps.
- HTML 1.0 and CSS1 overrides are represented in the fixed header.
- Every generated package loads with exactly two reads. Embedded bytes and content IDs match the original fixtures.
- Invalid manifests, missing files, and invalid profiles return a nonzero exit code and leave neither output nor temporary files.
- The application prints `athena bake CLI smoke: success` and exits with code 0.

## Pass criteria

The real CLI and all package assertions pass on VS2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. The tool compiles as C++20 with warnings as errors, disabled exceptions, and disabled RTTI.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_bake_cli_smoke$' --output-on-failure
```

Direct CLI example:

```sh
athena_bake --manifest tests/cases/000026_bake_cli/input/release.athbake \
  --output build/example.athb --debug-source-maps
```
