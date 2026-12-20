# 000035 — Offline semantic baker integration

## What is tested

The real C++20 `athena_bake --semantic` path: two-document HTML/CSS parsing, shared-source interning, deterministic semantic sections, reverse-order reproducibility, and rejection of malformed or unsupported input without partial output.

## References

- `tools/athena_bake.cpp`, the offline semantic builder, and `athena.h` section 07B.
- Test `000034_semantic_image` for the generated golden and runtime API assertions.
- `docs/semantic-image.md` for the bounded grammar and feature scope.

A browser rendering reference is not applicable yet. This stage does not claim complete HTML tree construction, CSS cascade, computed styles, layout, or painting.

## Inputs and environment

- `000034_semantic_image/input/semantic.athbake` and `reverse.athbake` describe the same two documents and shared stylesheet in different declaration orders.
- Local `mismatched.html` has mismatched closing tags; `duplicate.html` repeats an ID attribute with different ASCII case.
- `unsupported.css` uses a pseudo-class outside this stage's selector grammar; `unterminated.css` has an unterminated function value; `mismatched.css` mixes closing bracket types.
- Outputs are written only into a build-tree work directory.

## Expected behavior

- Two rebuilds from the original manifest and one from the reversed manifest all produce exactly the committed 2,624-byte golden with FNV-1a `0x9AD323B7`.
- The generated package has 16 sections: the six source/document sections plus ten semantic sections, with feature bit 25 required.
- Mismatched HTML, duplicate folded attribute names, unsupported selector syntax, unterminated CSS values, and mismatched brackets return a nonzero exit code.
- A failed invocation leaves no package output.
- The application prints `athena semantic bake smoke: success` and exits with code 0.

## Pass criteria

All real CLI invocations and comparisons pass on VS2019/2022/2026 and WSL GCC/Clang, including ASan/UBSan. The committed golden is not modified by the test.

## Run

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_semantic_bake_smoke$' --output-on-failure
```

Direct example:

```sh
athena_bake --manifest tests/cases/000034_semantic_image/input/semantic.athbake \
  --output build/semantic.athb --semantic
```
