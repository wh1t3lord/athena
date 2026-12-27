# Bounded live DOM mutations

## Scope

Feature **48**, `ATHENA_FEATURE_DOM_MUTATIONS`, adds a caller-owned live semantic session over a validated baked HTML5.0–5.3 package; other profiles return `ATHENA_STATUS_PROFILE_MISMATCH`. `ATHENA_DOM_MUTATIONS_ENABLED` defaults to **1** and has an independent runtime switch. The package and its layout/paint sections remain immutable; this stage implements semantic/form/table mutations, not a full DOM, JavaScript engine, CSS recalculation, or dynamic layout builder.

Case `001184_dom_mutations` covers C99/C++11, C++20 deterministic baking, compile-disabled and no-reallocation variants, real user-edit constraint behavior, form requests, generation handles, events, table insertion, detach/reattach, and bounded reserve. The recorded oracle is **Brave Browser 159.1.101.68 / Chromium 159**, 640×480, DPR 1, with 11 CDP/network records.

## Arena and ownership

Call `athena_dom_session_config_create`, select capacities, compute the exact `athena_dom_session_layout`, and open with aligned caller memory. Zero capacities inherit source counts; string capacity receives 64 extra entries, string bytes receive 4096 extra bytes, dirty ranges default to 16, and form override scratch defaults to 32 records. The maximum node/string index is 65534; byte sizes and arena extents use checked 32-bit arithmetic.

The session contains:

- one linear node allocation with visible preorder followed by detached subtrees;
- linear attribute and string tables, stable appended string IDs, and full-byte lookup;
- stable generation slots independent of transient preorder indices;
- bounded coalesced dirty ranges and form snapshot scratch;
- the event callback and allocator descriptors supplied by the caller.

Structural rotations preserve preorder, parent/sibling links, attribute ranges, and subtree ends. `athena_dom_detach` preserves handles and subtree state outside the visible image. `athena_dom_destroy` releases the subtree and invalidates its handles; a reused slot receives a different generation. `athena_dom_session_image` exposes only visible nodes. `athena_dom_session_node` also accepts detached handles. Generations are 16-bit and skip zero; handles retained across many reuse cycles must be revalidated against the current session.

The original package must outlive the session. Borrowed semantic views and raw preorder indices are invalidated by structural edits and reserve; retain `athena_dom_handle_t` instead. The baked `id_lookup` view is empty for a mutable image, preventing stale node-index reads; use `athena_dom_find_id` or `athena_dom_session_find_id` for live IDs. No mutable global cache or hidden allocation exists.

## Fixed and bounded growth

With no allocator, fixed-capacity exhaustion returns `ATHENA_STATUS_OUT_OF_MEMORY`. With `ATHENA_REALLOCATION_ENABLED=0`, `athena_dom_session_reserve` returns `ATHENA_STATUS_NOT_COMPILED`.

Growth requires all of the following:

- compile-time reallocation and `ATHENA_FEATURE_REALLOCATION` enabled at runtime;
- `ATHENA_DOM_RUNTIME_GROWTH`;
- a matched allocate/deallocate callback pair;
- an explicit `max_memory_bytes` ceiling.

Reserve builds a complete replacement arena before publishing it. A failed allocation or layout leaves the old session intact. Handles, detached nodes, form state, strings, and dirty ranges are preserved. Released replacement memory uses the caller's deallocator; the initial caller arena remains caller-owned. Borrowed image pointers from the old arena must not be retained.

## Forms and length validation

`athena_dom_set_value` handles text controls, textarea, select value selection, and option values. It returns `UNSUPPORTED_FEATURE` for file assignment. `athena_dom_set_checked` updates radio groups; `athena_dom_set_selected` updates single-select groups. Form reset restores default values, checkedness, and selectedness; custom validity persists, matching Chromium.

`ATHENA_DOM_MUTATION_USER_EDIT` marks actual user input. `tooShort` and `tooLong` require this flag, while programmatic value changes do not synthesize user editing. UTF-16 code units are counted from validated UTF-8. `minlength`/`maxlength` attribute edits follow `setAttribute` behavior; they are not IDL property assignments. `athena_dom_set_custom_validity` sets or clears custom error state.

`athena_dom_control_state` extends the existing HTML5 constraints. `athena_dom_form_validate` emits generation-safe invalid handles in tree order with size queries and capacity errors. `athena_dom_form_encode` uses the existing submission encoder and exact textarea CRLF normalization. Live ID lookup also resolves `form=` on newly inserted controls outside the form subtree. No network transport or JavaScript execution occurs.

## Tables and dirty ranges

`athena_dom_table_insert_row` creates a `tbody` when required by `HTMLTableElement.insertRow` behavior, inserts before a row when requested, and returns a stable handle. `athena_dom_row_insert_cell` creates `td` cells with optional before-relative insertion. Generic element/text creation, insertion, attributes, text changes, detach, and destroy use the same arena invariants.

Value/attribute changes mark bounded node ranges. Structural changes conservatively invalidate the visible document so old preorder ranges cannot refer to moved nodes. `athena_dom_consume_dirty` copies and clears ranges only when the caller capacity is sufficient; failure preserves the queue.

The event callback is a synchronous C99 mutation notification on the caller's thread. It is not a JavaScript event dispatcher and does not implement bubbling or default actions. Mutating the same session or reserving its arena from a callback returns `ATHENA_STATUS_BUSY`; repeated form validation from an `invalid` callback is rejected the same way to prevent recursive dispatch.

## Reproduction

```sh
py -3 tools/dom_mutation_evidence.py --check
ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_dom_mutation"
```

Refresh the browser oracle only with the real browser:

```sh
py -3 tools/capture_brave.py \
  --browser "C:/Program Files/BraveSoftware/Brave-Browser/Application/brave.exe" \
  --html tests/cases/001184_dom_mutations/input/mutations.html \
  --output build/dom-mutations.png --work build/dom-mutations-browser \
  --metadata tests/cases/001184_dom_mutations/golden/browser-mutations.json \
  --mutation-forms --width 640 --height 480 --dpr 1
```

`Input.insertText` creates actual user edits. `Runtime.evaluate` captures DOM/form state, and `Network.requestWillBeSent` captures the real GET with CRLF. Hosted tests consume the committed capture and do not require Brave.
