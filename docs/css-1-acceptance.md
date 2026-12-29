# CSS1 acceptance and evidence registry

## Scope

Case `001213_css1_acceptance` closes the declared CSS1 implementation inventory: 53 properties from the pinned 11 April 2008 publication and six behavior-only requirements. Twenty-three focused cases, `001190` through `001212`, supply the executable C99, compile-disabled, package, layout, paint, and Brave/spec evidence. The aggregate validates those artifacts and their registry links instead of repeating the behavioral runs.

`profile_acceptance=1` records completion of this documented inventory. `complete_css1=0` preserves the existing slice-level contract: Athena does not claim unrestricted browser conformance or browser-identical font/raster output. Documented metric, fixed-point, and raster deltas remain in each focused JSON.

## Profile-specific statuses

The generator has one lookup for all 53 properties and six behaviors. It writes `evidence_case` and `evidence` into the affected registry `case.txt` files and adds `SPEC_GOLDEN` references to their CSS1 coverage rows.

- Fifty-three property mappings and six behavior mappings have CSS1 `PASS`, for 59 linked registry rows.
- Behavior cases `000062`–`000067` have overall `PASS` because CSS1 is their only linked profile.
- A property case shared with CSS2 or CSS3 keeps overall `IMPLEMENTING` until those other revisions receive their own evidence. CSS1 `PASS` does not complete those profiles.
- The 23 focused cases have zero unexpected supported/browser differences, deterministic repeated bakes, valid physical preorder, and independent compile/runtime feature tests.

Running `py -3 tools/generate_feature_registry.py --check` must report zero changed files. Running `py -3 tools/css1_acceptance_evidence.py --check` validates the complete graph and the reproducible aggregate in `tests/cases/001213_css1_acceptance/golden`. The standalone aggregate checks generator reproducibility itself; `check_manifests.py` delegates that scan to its existing feature-registry validator so the 4,380 generated files are not read twice.

## Later-profile border longhands

The pinned CSS1 inventory has 53 properties and does not include individual `border-{side}-color` or `border-{side}-style` longhands. Cases `001204` and `001205` exercise those eight additional forms as compatibility coverage. Their focused mappings use CSS Backgrounds 3 at the pinned `csswg-drafts` revision, with the corresponding `#border-color` or `#border-style` reference. They are excluded from the CSS1 property count and do not imply CSS3 profile completion.

## Evidence integrity

All `tests/cases/**/golden/*.rgba` files are marked `binary` in `.gitattributes`. This prevents CRLF conversion from changing byte counts or pixel values on Windows checkouts. `check_manifests.py` requires that rule and also rejects unbraced uppercase `CHECK` macro bodies in C sources, which otherwise produce `-Wdangling-else` failures with GCC and Clang.

## Verification

```sh
py -3 tools/css1_acceptance_evidence.py --check
py -3 tools/check_manifests.py
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_' --output-on-failure
```

The ordinary compiler gate remains focused VS2013/VS2026. The full compiler/sanitizer and hosted CI cadence is defined in `TASKS.md` and is separate from this aggregate inventory check.
