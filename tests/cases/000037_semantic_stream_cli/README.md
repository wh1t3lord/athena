# 000037 — Deterministic streamed semantic baker

## What is tested

The real C++20 `athena_bake --semantic-stream` and `--chunk-bytes` options, deterministic main-package and ATCH sidecar generation, reverse-order reproducibility, alternate chunk sizes, inline-mode compatibility, stale sidecar removal, and invalid-size rejection.

## References

- `tools/athena_bake.cpp`, `athena.h` sections 07C/28/30, and `docs/semantic-streaming.md`.
- Tests `000034_semantic_image` and `000036_semantic_stream` for inline and streamed golden contracts.

A browser reference is not applicable because this test validates offline binary generation rather than rendering.

## Inputs and environment

- The two-document manifests in `000034_semantic_image/input`, including the reversed declaration order.
- A pinned 1,024-byte main package and 1,886-byte sidecar for 256-byte chunks.
- The existing 2,624-byte inline semantic golden.
- A build-only work directory for repeated, alternate-size, and invalid outputs.

## Expected behavior

- Two repeated builds and the reversed manifest produce byte-identical main and sidecar files matching the golden.
- Two builds with 128-byte chunks are also byte-identical.
- Rebuilding the same output with `--semantic` produces the existing inline golden and removes a stale `.chunks` sidecar.
- Chunk sizes 0, 65,536, and 1 are rejected without a main package or sidecar. Size 1 cannot contain a 24-byte DOM node.
- The application prints `athena semantic stream bake smoke: success` and exits with code 0.

## Pass criteria

All real CLI invocations and comparisons pass on VS2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. Golden files are never modified by the test.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_stream_bake_smoke$' --output-on-failure
```

Direct example:

```sh
athena_bake --manifest tests/cases/000034_semantic_image/input/semantic.athbake \
  --output build/stream.athb --semantic-stream --chunk-bytes 256
```
