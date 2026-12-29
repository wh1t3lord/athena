# CSS1 padding

## Binary and cascade model

Optional feature 61 and section 51 version 1 add twelve-byte records `{node_index, values_q4[4], flags, reserved}`. Values are stored in top/right/bottom/left order. Four low bits select percentages; upper bits and negative values are rejected. Records preserve specified values, while layout boxes contain resolved float padding.

`ATHENA_CSS1_PADDING_ENABLED` is enabled by default. Runtime feature `ATHENA_FEATURE_CSS_1_PADDING` independently accepts or rejects section 51. Compile-disabled lookup returns `ATHENA_STATUS_NOT_COMPILED`, and compile-disabled layout rejects the package. The `css1-padding` directive selects the behavior and leaves legacy packages without the section.

All four longhands and the one-to-four-component shorthand use independent per-side cascade priorities. Parsing completes into temporary stack arrays before any side changes, so `auto`, a negative component, or malformed input suppresses the entire declaration. Explicit `inherit` copies specified values and percentage flags; padding does not implicitly inherit.

## Content boxes and inline layout

Non-negative Q4 lengths resolve directly. Percentages, including vertical percentages, resolve against the containing block's content width. Specified width and height use content-box semantics with resolved padding added to the outer box. Auto width remains constrained by the containing block and its margins.

Nested fixtures distinguish the parent's 200px percentage basis from the child's 80px content width: a 10% parent padding is 20px, while the inherited child value resolves to 8px. Default children have zero padding.

For inline text, horizontal padding advances following content. Vertical padding expands the outer inline box without moving the text baseline or growing the line box. The inline fixture therefore keeps all three glyph Y coordinates equal while its outer box extends 12px above and 4px below the text line.

## Brave comparison and verification

Case `001202_css1_padding` contains 39 IDs, 20 targets, 41 records, and 22 glyphs at 640×900, DPR 1. Of 80 computed components, 72 match Brave exactly. The eight deltas are four `ex` components (Athena 8px versus Chromium 7.84375px) and four Q4 `pt` components (1.3125px versus computed 1.33333px/Range 1.328125px).

Local geometry reports 73 exact of 80 components: two `ex`, two `pt`, and three inline font-metric deltas remain. Local glyph Y reports 20 exact of 22 with the two unit deltas. All 22 DOM-order/codepoint checks and inline advance/baseline relationships pass. Athena's inline box is 36px high with an 8px text advance; Brave's padded Range box is 35px high with an 8.796875px advance.

The 13,248-byte package contains 22 runs, 22 glyphs, and 22 commands in one batch and one draw call. C99 smoke validates all targets, used percentages, inline baseline, 22 visible glyphs, malformed records, two sequential reads, and runtime switching.

```sh
py -3 tools/css1_padding_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_padding_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_padding_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The evidence runner also checks deterministic repeated bake, physical preorder, legacy length-only shorthand behavior, browser/input/package hashes, and exact generated evidence. Full platform font metrics remain subsequent work. The profile-wide inventory is aggregated in [CSS1 acceptance](css-1-acceptance.md).
