# 001189 — HTML 5.0 public and system DOCTYPE identifiers

## What is tested

This case verifies PUBLIC-only, SYSTEM-only, and PUBLIC+SYSTEM declarations in real baked packages and through the C99 API. It also recovers WPT `tests6#47` in the full-document tree corpus. All three packages match Brave Browser 159.1.101.68 DOM with zero differences at 640×480, DPR 1.

`ATHENA_PACKAGE_SECTION_DOM_DOCTYPE` is optional section **38**, version 1. Each **8-byte record** stores a DOCTYPE node index, public string ID, system string ID, and reserved flags. Existing **24-byte DOM nodes**, DOM section version 3, C99 structures, and old packages keep their layouts. Packages without identifiers do not contain section 38.

## Inputs

- [`public.html`](input/public.html) and [`public.athbake`](input/public.athbake) — the exact WPT `tests6#47` PUBLIC declaration.
- [`system.html`](input/system.html) and [`system.athbake`](input/system.athbake) — SYSTEM with `about:legacy-compat`.
- [`both.html`](input/both.html) and [`both.athbake`](input/both.athbake) — PUBLIC and SYSTEM identifiers with quoted URL data.
- [`site.css`](input/site.css) — empty shared stylesheet.
- [`browser-public.json`](golden/browser-public.json), [`browser-system.json`](golden/browser-system.json), and [`browser-both.json`](golden/browser-both.json) — independent Brave DOM captures.
- [`public-v1.athb`](golden/public-v1.athb), [`system-v1.athb`](golden/system-v1.athb), and [`both-v1.athb`](golden/both-v1.athb) — deterministic semantic packages used by the C99 test.

## Expected behavior

The shared stack-only DOCTYPE parser used by the offline tokenizer and the baker accepts quoted identifiers. `athena_semantic_doctype` returns borrowed UTF-8 views without allocating or parsing the package. Missing identifiers produce empty views. Invalid node indices and non-DOCTYPE nodes return `ATHENA_STATUS_INVALID_ARGUMENT`.

Package loading uses two sequential reads. Runtime disabling of feature 50 returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`; re-enabling succeeds. The existing simple-DOCTYPE package has no section 38 and returns empty identifiers.

## Pass criteria

- All three packages are deterministic across repeated bakes, satisfy physical preorder, and contain exactly one section-38 record.
- All three browser comparisons report one document and zero differences.
- `athena_doctype_smoke` validates public/system strings, two reads, invalid nodes, runtime switches, and simple-package compatibility.
- `tools/html50_doctype_evidence.py --bake <athena_bake> --check` reports **3 packages, 3 Brave documents, 0 differences, and 0 changed files**.
- Input, package, and browser-metadata hashes pass.

## Run

From the repository root with a configured `build/vs26`:

```sh
cmake --build build/vs26 --config Debug --target athena_bake -j 4
py -3 tools/html50_doctype_evidence.py --bake build/vs26/Debug/athena_bake.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_doctype_(smoke|corpus)$' --output-on-failure
```

The evidence runner uses committed inputs and browser captures; no network or browser is required during testing.
