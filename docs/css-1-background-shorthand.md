# CSS1 background shorthand

## Expansion and priorities

The `background` shorthand resets background color, image, repeat, attachment, and position before applying tokens. Color, `none`/`url(...)`, repeat, fixed/scroll, and one or two position components can appear in any order. Parentheses and quotes are handled by a bounded eight-token parser; URLs and other tokens are interned during CSS parsing and resolved through binary lookup.

Each expanded longhand keeps its own priority. `!important` on a longhand survives a non-important shorthand, while declarations after shorthand replace only their own components. Invalid shorthand is rejected atomically without partial updates. `none` restores transparent color, no image, repeat on both axes, scroll, and zero percentage positions.

Sections 42 and 43 retain their version 1 12-byte records and independent feature switches 52 and 53. The `css1-color` and `css1-background` directives select these semantics for the document; a bake without directives omits both sections and preserves legacy behavior.

## Evidence

The case contains eight computed results, all matching Brave. Full shorthand combines a hex color, embedded URL, no-repeat, fixed attachment, and right-bottom positioning. Reset, important overrides, post-shorthand center/fixed, color-only, repeat-offset, and invalid cases are also covered.

The package is 6,656 bytes with 72 commands, eight batches, four clips, and eight draw calls. Fourteen origin/center assertions compare Athena reference RGBA with Brave's `fromSurface=true` capture. C99 smoke checks both sections, coordinates, pixels, two sequential reads, and independent runtime switches.

## Verification

```sh
py -3 tools/css1_shorthand_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_shorthand_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_shorthand_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The runner checks reset semantics, per-longhand priorities, URL interning, first-tile coordinates, 14 pixel samples, deterministic repeated bakes, physical preorder, input/package/browser hashes, and independent compile/runtime switches. Additional codecs remain subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
