# 001212 — CSS1 pseudo-elements and anchor states

## What is tested

This case validates the CSS1-core `color` subset for `first-line` and `first-letter`, block-only application, inline exclusion, a separate first-letter run, `A[href]` versus named anchors, `:link`, `:visited`, `:active`, and deterministic per-element active state. It also validates invalid-state rejection and compile-disabled behavior.

Optional section 62 version 1 contains nine sixteen-byte `{first_line_color, first_letter_color, node_index, first_line_rule, first_letter_rule, reserved}` records. Section 61 retains the normal cascade winners. Section 54 advertises features 71 and 72 with optional word `0x0180`.

Brave Browser 159.1.101.68 supplies screenshots and Range geometry at 640×480, DPR 1. All eight root/paragraph geometry components and all 43 glyph-Y/codepoint checks match. Anchor states are checked through actual pixel colors because Brave's `getComputedStyle` returns privacy-sanitized unvisited values after history navigation.

## Inputs

- [`pseudo.html`](input/pseudo.html) — three-line block text, inline text, href anchors, a named anchor, and external/class selectors.
- [`pseudo.css`](input/pseudo.css) — first-line/first-letter colors, inline pseudo style, and link/visited/active declarations.
- [`pseudo.athbake`](input/pseudo.athbake) — unvisited link profile.
- [`visited.athbake`](input/visited.athbake) — visited profile.
- [`active.athbake`](input/active.athbake) — active profile with `anchor-active anchor` to select one element.
- [`invalid-state.athbake`](input/invalid-state.athbake) — rejected `anchor-state bogus` profile.
- [`target.html`](input/target.html) — real navigation target for visited history.
- [`browser-link.json`](golden/browser-link.json) and [`browser-link.png`](golden/browser-link.png) — unvisited evidence.
- [`browser-visited.json`](golden/browser-visited.json) and [`browser-visited.png`](golden/browser-visited.png) — real click/history evidence with `#0d0e0f` and `#161718` pixels.
- [`browser-active.json`](golden/browser-active.json) and [`browser-active.png`](golden/browser-active.png) — held-mouse active evidence.
- [`link-v1.athb`](golden/link-v1.athb), [`visited-v1.athb`](golden/visited-v1.athb), and [`active-v1.athb`](golden/active-v1.athb) — deterministic 5,568-byte packages.
- [`link-v1.rgba`](golden/link-v1.rgba), [`visited-v1.rgba`](golden/visited-v1.rgba), and [`active-v1.rgba`](golden/active-v1.rgba) — reference outputs.
- [`pseudo-v1.json`](golden/pseudo-v1.json) and [`pseudo-manifest.txt`](golden/pseudo-manifest.txt) — reproducible evidence and identities.

The normative references are CSS1 [`anchor pseudo-classes`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#anchor-pseudo) and [`typographical pseudo-elements`](https://www.w3.org/TR/2008/REC-CSS1-20080411/#pseudo-elements).

## Expected behavior

The paragraph uses a 64px containing block and three 20px lines. `alpha` is on the first line, `beta` on the second, and `gamma` on the third. The first `a` is a separate one-glyph run with `#040506`; the rest of the first line uses `#010203`; later lines use the normal `#111111`. The inline pseudo declaration has a computed record but does not alter inline rendering.

Unvisited links use `#0a0b0c`. Visited links use `#0d0e0f`, except `a.external:visited`, which uses `#161718` and has two class-level specificity components plus one tag. The active variant gives only the configured `anchor` element `#101112`; other href anchors remain unvisited. The named anchor without `href` always uses the universal color.

The `anchor-state` and `anchor-active` directives are local bake settings. Active IDs pass through the final string remap. Each anchor receives one effective state: active only for the configured element, link for other anchors in the active environment, and visited for the visited profile.

The output contains 11 commands in one batch and one draw call. C99 smoke opens all three packages and validates records, first-letter runs, cascade rules/specificity, malformed records, runtime switching, two reads, and reference pixels. Compile-disabled feature 72 returns `NOT_COMPILED` and rejects section 62.

## Pass criteria

- All eight root/paragraph geometry components and all 43 glyph-Y/codepoint checks match.
- Link, visited, and active pixel colors match their actual Brave screenshots.
- Repeated bakes are byte-identical, physical preorder is valid, and all three reference RGBA outputs reproduce exactly.
- The invalid-state manifest fails without output; legacy profile omits section 62 while preserving cascade feature 71.
- `tools/css1_pseudo_evidence.py --bake <athena_bake> --smoke <athena_css1_pseudo_smoke> --check` reports **0 changed files**.

## Run

```sh
cmake --build build/vs26 --config Debug --target athena_bake athena_css1_pseudo_smoke athena_css1_pseudo_disabled_smoke -j 4
py -3 tools/css1_pseudo_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_pseudo_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_pseudo_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
