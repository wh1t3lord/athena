# Standards and test manifests

These files pin the normative inventory and map every extracted feature to a stable numbered case. A `PLANNED` module record defines scope only and does not claim support. `IMPLEMENTING` registry records are open behavioral requirements, not conformance passes.

## Files

- `html.txt` — HTML/XHTML profiles and normative publications.
- `css.txt` — CSS1/2/2.1, all Level 3 directories from the pinned `w3c/csswg-drafts` commit, historical Level 3 drafts, and separately agreed Level 1/2 families.
- `rml.txt` — the RML/RCSS documentation inventory.
- `references.txt` — immutable source commits, the browser reference, and test corpus versions.
- `inventory.json` — reviewed properties, elements, grammar metadata, exact revisions, and source anchors.
- `feature-cases.txt` — stable registry key, case ID, directory, family, feature, and status for 1,094 generated cases.
- `coverage.txt` — 2,205 baseline mappings plus focused executable/browser evidence mappings.
- `../feature_registry.cmake` — generated per-case CTest invocations.

## Record format

The main field separator is `|`.

HTML/CSS module record:

```text
id|family|level|publication URL|source path|implementation status
```

`source path` is relative to the commit listed in `references.txt`. Historical publications use `historical` instead of a source path.

Generated registry record:

```text
key|case ID|directory|family|feature|status
```

Every generated case also contains `case.txt` with schema version, stable identity, expected behavior, profile IDs, normative reference, relative inputs, and FNV-1a input hashes. IDs are append-only and begin at `000062`; `001156_feature_registry` is the bounded C99 runner.

## Implementation statuses

- `PLANNED` — behavior is in scope, but implementation has not started.
- `IMPLEMENTING` — implementation has started; conformance is not confirmed.
- `PASS` — all required applicable tests pass.
- `FAIL` — one or more required tests fail.
- `N/A:<reason>` — behavior is outside the UI scope; a reason is required.
- `BLOCKED:<reason>` — external blockage with evidence and a reason.

A record in this manifest must never be interpreted as a support claim. Coverage is evaluated per profile and behavior: an HTML 1.0 `PASS` does not complete a multi-profile element case. Shared evidence uses the optional `evidence_case` field plus a validated relative evidence path; it must contain executable or measured results rather than metadata alone.

## Test rules

1. Every distinct behavior receives a stable test ID and a `tests/cases/NNNNNN_slug/` directory.
2. The case README contains specification anchors, references, inputs, environment, expected behavior, and pass criteria.
3. A behavior is not duplicated for every backend; backend variants are listed in the same case.
4. Modern behavior is compared against a pinned Chromium-based browser.
5. Historical profiles use spec-derived goldens. Chromium is not treated as an HTML1/CSS1 emulator.
6. JavaScript and Web APIs outside the UI scope receive an explicit `N/A:<reason>`; rendering and DOM behavior through the C99 API is tested.
7. Superseded historical drafts remain in the inventory, but tests from the current successor are not duplicated.
8. Updating a specification commit or browser requires a `HISTORY.md` entry describing reference changes and comparison results.

## CSS scope

All Level 3 directories were collected from the root listing of the pinned `w3c/csswg-drafts` commit. Additional Level 1/2 records are marked `separate` or `related`: they cover Flexbox, Grid, Transforms, Animations, Transitions, RCSS, SVG, and common CSS3-era behavior. Level 4+ modules require a separate future profile and are not mixed into the CSS Level 3 profile.

## Regeneration and validation

`tools/spec_inventory.py` extracts properties and elements from pinned sources. `tools/behavior_inventory.py` adds token, selector, media, descriptor, DOM, and RML behavior records. `tools/generate_feature_registry.py` creates all numbered artifacts without renumbering existing cases.

```sh
python3 tools/spec_inventory.py --output tests/standards/inventory.json
python3 tools/spec_inventory.py --output tests/standards/inventory.json --offline
python3 tools/generate_feature_registry.py --check
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

Source caches are stored only in `build/spec-sources`; `.url` sidecars preserve exact provenance. Registry metadata validation is not a full behavioral conformance claim. See [the feature registry contract](../../docs/feature-registry.md).
