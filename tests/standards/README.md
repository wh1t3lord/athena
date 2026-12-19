# Standards and test manifests

These files contain the inventory for future conformance work. A `PLANNED` record defines scope only and does not claim that the feature is supported.

## Files

- `html.txt` — HTML/XHTML profiles and normative publications.
- `css.txt` — CSS1/2/2.1, all Level 3 directories from the pinned `w3c/csswg-drafts` commit, historical Level 3 drafts, and separately agreed Level 1/2 families.
- `rml.txt` — the RML/RCSS documentation inventory.
- `references.txt` — immutable source commits, the browser reference, and test corpus versions.

## Record format

The main field separator is `|`.

HTML/CSS module record:

```text
id|family|level|publication URL|source path|implementation status
```

`source path` is relative to the commit listed in `references.txt`. Historical publications use `historical` instead of a source path.

## Implementation statuses

- `PLANNED` — behavior is in scope, but implementation has not started.
- `IMPLEMENTING` — implementation has started; conformance is not confirmed.
- `PASS` — all required applicable tests pass.
- `FAIL` — one or more required tests fail.
- `N/A:<reason>` — behavior is outside the UI scope; a reason is required.
- `BLOCKED:<reason>` — external blockage with evidence and a reason.

A record in this manifest must never be interpreted as a support claim.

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
