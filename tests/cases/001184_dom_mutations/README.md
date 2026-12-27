# 001184 — Bounded live DOM mutations

## What is tested

This case exercises feature **48** through a caller-owned live DOM arena:

- dirty values, checkedness, selectedness, radio/select groups, custom validity, and reset;
- user-edit versus programmatic `minlength`/`maxlength` validation;
- exact form encoding, textarea CRLF, invalid-handle iteration, and capacity errors;
- table rows/cells with implicit `tbody`, attributes, text, insertion, detach/reattach, and destroy;
- stable generation handles, semantic ID lookup, bounded dirty ranges, synchronous events, and reentrancy rejection;
- fixed-capacity failure, bounded reserve with preserved state, and independent compile/runtime switches.

The real **Brave Browser 159.1.101.68** oracle contains 11 records from `Input.insertText`, `Runtime.evaluate`, and `Network.requestWillBeSent`. It confirms user `tooShort`/`tooLong`, ignored programmatic length changes, custom error after reset, exact CRLF GET, and table detach/reattach behavior.

## Inputs

- [`mutations.html`](input/mutations.html) — constrained form controls and an empty table.
- [`mutations.athbake`](input/mutations.athbake) — deterministic HTML5.3/CSS3 recipe.
- [`site.css`](input/site.css) — deterministic fixture styling.
- [`mutations-v1.athb`](golden/mutations-v1.athb) — 4096-byte, two-read baked package.
- [`browser-mutations.json`](golden/browser-mutations.json) — actual CDP/network oracle.
- [`mutations-v1.json`](golden/mutations-v1.json) — behavior, memory, browser, and scope evidence.

Feature 48 is runtime-only and is not added to legacy package feature bitmaps. Existing binary sections, IDs, strides, and goldens remain unchanged.

## Expected behavior

The initial body is `text=initial&check=yes&choice=a&single=a&area=initial`. The changed body is `text=changed&choice=b&single=b&area=line1%0D%0Aline2`. Reset restores default form state and preserves custom validity. Table helpers preserve physical preorder and semantic lookup; detached handles remain valid until destroy, and stale generations are rejected.

A fixed session reports `OUT_OF_MEMORY` on exhaustion. With reallocation compiled out, reserve reports `NOT_COMPILED`. With DOM mutations compiled out, the session API reports `NOT_COMPILED`. Runtime disabling preserves state and rejects mutations with `UNSUPPORTED_FEATURE`.

Dynamic CSS/layout rebuilding, JavaScript execution, and JavaScript event bubbling are outside this case's scope; dirty ranges describe the required subsequent work.

## Pass criteria

- `athena_dom_mutation_smoke` passes form, table, event, handle, dirty-range, and bounded-reserve assertions.
- `athena_dom_mutation_disabled_smoke` and `athena_dom_mutation_fixed_smoke` verify compile policies.
- `athena_dom_mutation_bake_smoke` produces identical repeated, reordered, and CRLF packages.
- `athena_dom_mutation_corpus` verifies 11 actual Brave records and returns **0 changed files**.
- Existing immutable packages and tests retain their behavior.

## Run

```sh
py -3 tools/dom_mutation_evidence.py --check

cmake --build build/dev-zoom --config Debug \
  --target athena_dom_mutation_smoke athena_dom_mutation_disabled_smoke \
  athena_dom_mutation_fixed_smoke athena_dom_mutation_bake_smoke --parallel 2

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_dom_mutation"

py -3 tools/check_manifests.py
```

See [`docs/dom-mutations.md`](../../../docs/dom-mutations.md) for the C99 ownership, generation, event, and bounded-growth contracts, plus the real Brave refresh command.
