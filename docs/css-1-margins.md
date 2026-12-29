# CSS1 margins

## Binary and cascade model

Optional feature 60 and section 50 version 1 add twelve-byte records `{node_index, values_q4[4], flags, reserved}`. Values are stored in top/right/bottom/left order. Four low flag bits select percentages and four high bits select `auto`; a side cannot have both. The record preserves specified percentages and `auto`, while layout boxes contain resolved float margins.

`ATHENA_CSS1_MARGIN_ENABLED` is enabled by default. Runtime feature `ATHENA_FEATURE_CSS_1_MARGIN` independently accepts or rejects section 50. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. The `css1-margin` directive selects the new behavior and leaves legacy packages without section 50.

All four longhands and the one-to-four-component shorthand share per-side cascade priorities. A shorthand parses into temporary stack arrays before changing any side, so invalid declarations have no partial effect. Explicit `inherit` copies specified values and flags; margins do not implicitly inherit.

## Used geometry

Signed Q4 lengths resolve directly. Percentages, including vertical percentages, resolve against the containing block's content width. Specified width uses content-box semantics, so padding is added to the outer box width without changing the percentage basis.

For a block with specified width, positive remaining space is distributed between horizontal `auto` margins. Two `auto` margins share it equally; one receives the remainder. The fixture verifies 60/60 for an 80px block in a 200px container and 110px for a single auto left margin with a 10px right margin.

Sibling vertical margins use the three required combinations: maximum of two positive values, the more negative of two negative values, and the sum for mixed signs. Parent/child margin collapsing is outside this slice. Inline vertical margins do not move glyphs or grow the line box; horizontal margins still affect following text. The negative-left fixture places one reference glyph completely outside the viewport and validates that clipping explicitly.

## Brave comparison and verification

Case `001201_css1_margins` contains 50 IDs, 27 targets, 52 records, and 29 glyphs in isolated containers at 640×900, DPR 1. Of 108 computed margin components, 100 match Brave exactly. The eight deltas are four `ex` components (Athena 8px versus Chromium 7.84375px) and four Q4 `pt` components (1.3125px versus computed 1.33333px/Range 1.328125px).

Local geometry comparison reports 101 exact of 108 components. The other seven are two `ex`, two `pt`, and three inline font-metric components. Local glyph Y reports 27 exact of 29, with the two unit deltas. All 29 DOM-order/codepoint checks and the inline advance relationships pass. Athena uses an 8px built-in advance and a 20px inline box; Brave uses 8.796875px advance and a 19px Range rectangle.

The 16,640-byte package contains 29 runs, 29 glyphs, and 29 commands in one batch and one draw call. C99 smoke validates every target, used auto/percentage margins, 28 visible glyphs, one fully clipped glyph, malformed records, two sequential reads, and runtime switching.

```sh
py -3 tools/css1_margin_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_margin_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_margin_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner also checks deterministic repeated bake, physical preorder, legacy length-only shorthand behavior, browser/input/package hashes, and exact generated evidence. Parent/child collapsing remains subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
