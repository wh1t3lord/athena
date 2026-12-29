# CSS1 pseudo-elements and anchor states

## Binary and feature model

Stable feature 72, `ATHENA_FEATURE_CSS_1_PSEUDO`, is controlled by default-on `ATHENA_CSS1_PSEUDO_ENABLED` and an independent extended runtime switch. Section 54 advertises features 71 and 72 with optional word `0x0180`.

Section 62 version 1 contains sixteen-byte records with first-line/first-letter colors, node index, pseudo rule indices, and a reserved word. The C99 `athena_css1_pseudo` lookup validates element ownership, pseudo-rule flags, and duplicates. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the section.

Pseudo selectors use append-only selector flags for first-line, first-letter, link, visited, and active. Pseudo classes count as one class-level specificity component. Unknown pseudo names and multiple pseudo-elements in one part are rejected. First-line/first-letter must be the final selector part; anchor pseudo-classes may appear in contextual selectors.

Only `color` is handled for first-line/first-letter in this CSS1-core subset. Other properties on those pseudo selectors are ignored without affecting normal cascade behavior. This subset is permitted by the CSS1 core pseudo-element contract and is documented explicitly.

## Linear pseudo layout

First-line/first-letter colors use independent cascade IDs 67 and 68, so they do not compete with normal color declarations. A missing first-letter rule uses the first-line color when present; a missing first-line rule uses normal color.

Each block frame records first-line Y and its first glyph index. `append_run` selects first-line color only on that line and only for block-level formatting. The first codepoint gets its own run only when an actual first-letter rule exists. Subsequent lines and inline-only pseudo declarations retain normal colors. Ordinary text without such rules does not incur additional runs.

The paragraph fixture verifies `a` = `#040506`, the rest of `alpha` = `#010203`, and `beta`/`gamma` = `#111111`. The inline fixture has a pseudo record but no visual pseudo application.

## Anchor state model

`A[href]` is required for link/visited/active matching; a named anchor without `href` is excluded. `a:link` and `:visited` cover both explicit-type and omitted-type forms. An omitted type contributes zero tag specificity; an explicit `a` contributes one.

`anchor-state` selects unvisited, visited, or active bake behavior. `anchor-active <id>` selects one active element. Active matching is per-element: the configured element receives `ACTIVE`, other href anchors receive `LINK`, and named anchors receive no pseudo match. Active IDs are remapped with the final string table.

The visited capture uses a real local HTTP navigation to `target.html`. Brave's `getComputedStyle` returns privacy-sanitized unvisited colors after navigation, so the evidence validates actual pixels: `#0d0e0f` for ordinary visited links and `#161718` for `a.external:visited`. Active capture holds the mouse on the selected anchor and produces `#101112` only there.

## Brave comparison and verification

Case `001212_css1_pseudo` contains seven IDs, nine records per section, 18 DOM nodes, eight boxes, 11 text runs, 43 glyphs, and 11 commands in one draw call. All eight root/paragraph geometry components and all 43 glyph-Y/codepoint checks match. All three anchor pixel states match.

Each package is 5,568 bytes with 29 sections. C99 default and compile-disabled smoke tests cover all variants, pseudo records, cascade specificity, malformed records, two reads, and runtime switches. Repeated bake, invalid-state rejection, legacy behavior, physical preorder, browser/input identities, and generated evidence are deterministic. The total raster comparison reports 9,094 different pixels across the three captures.

```sh
py -3 tools/css1_pseudo_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_pseudo_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_pseudo_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The final CSS1 inventory is aggregated by case `001213_css1_acceptance` and documented in [CSS1 acceptance](css-1-acceptance.md).
