# 001156 — Bounded per-feature registry runner

## What is tested

The standalone C99 runner validates the generated per-feature registry without STL strings, dynamic containers, mutable globals, or runtime allocation by Athena. It checks the case identity, required metadata, status transitions, normative HTTPS references, profile lists, relative input paths, FNV-1a input hashes, required English README sections, and evidence required by `PASS` records. `--all` traverses every registry entry sequentially in one process using bounded stack buffers.

The current registry contains 1,094 feature cases: 440 unique CSS properties, 144 unique HTML elements with profile mappings, 112 RCSS properties, 23 RML elements, and 363 additional grammar, selector, unit, media, descriptor, DOM, and RML behavior cases. Registry metadata validation does not claim full feature conformance; each `IMPLEMENTING` case retains its future behavioral evidence requirement.

## Expected behavior

Valid metadata and unchanged inputs pass. Duplicate or unknown fields, invalid identities, malformed hashes, oversized lines or inputs, traversal paths, missing README sections, unsupported status values, missing `N/A` reasons, explicit `FAIL` cases, and `PASS` without evidence are rejected. Inputs are capped at 65,535 bytes each and manifest lines at 4,095 bytes. The runner uses only caller-owned stack state and C99 file I/O.

The `--self-test` mode exercises duplicate fields, unknown keys, hexadecimal parsing, path traversal rejection, path-capacity checks, and a known FNV-1a vector through a temporary C99 stream. Temporary files are owned and closed by the C runtime and are not written into the repository.

## Pass criteria

`--self-test` returns zero and reports all bounded checks. `--all` returns zero after validating all 1,094 feature cases and reports their exact status counts. `--case` returns zero for an individual valid case and prints its status. Any mismatch returns a nonzero exit code with the affected case path. No `IMPLEMENTING` or `N/A` result may be reported as a feature-conformance pass.

The C99 target compiles with warnings as errors on VS2013–VS2026, GCC, and Clang, including C++20 mixed-language builds and ASan/UBSan configurations. The generator must produce zero changed files on a repeated `--check` run.

## Run

```sh
python3 tools/spec_inventory.py --output tests/standards/inventory.json --offline
python3 tools/generate_feature_registry.py --check
athena_feature_registry_smoke --self-test
athena_feature_registry_smoke --all tests standards/feature-cases.txt
athena_feature_registry_smoke --case tests/cases/000544_css_color
python3 tools/check_manifests.py
```

Normative inventory provenance is pinned in `tests/standards/references.txt`; case-specific references are stored in `tests/standards/coverage.txt` and each numbered case README.
