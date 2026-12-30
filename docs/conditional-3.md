# CSS Conditional Rules Level 3

The normative reference is [CSS Conditional Rules Level 3](https://raw.githubusercontent.com/w3c/csswg-drafts/fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a/css-conditional-3/Overview.bs), revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.

## Feature and binary model

Feature 91 and `ATHENA_CONDITIONAL3_ENABLED` default to enabled. `athena_feature_extension_t` controls runtime availability independently. Compile-off returns `ATHENA_STATUS_NOT_COMPILED`; runtime-off returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`.

Section 86 stores 18-byte condition records. Each group has source/parent IDs, a contiguous postfix operation range, a contiguous rule range, and local/effective match bit flags. Declaration and media-type leaves and the `not`/`and`/`or` operators occupy the same linear section. Existing rule and section IDs remain unchanged.

The baker evaluates nested groups with a 16-level parent stack and boolean operations with a 32-entry stack. It writes the resulting rule suppression and all group/operation match bits. A self-contained package therefore opens precomputed DOM/layout/paint data through the existing two-read loader without reparsing conditions.

## Supports grammar and declaration lookup

`@supports` uses an iterative shunting-yard parser. Declaration leaves are emitted in postfix order; `not` has the highest precedence, followed by `and`, then `or`. Parentheses can nest declarations and complete boolean groups. Invalid arity, unbalanced parentheses, incomplete operators, excessive depth, and empty declarations are rejected.

`athena_css3_supports` provides the shared C99/baker lookup for `background-color`, `color`, `display`, `height`, `margin`, `position`, and `width`. Color, display, length, and positioning values have separate validators, including CSS-wide keywords. Unknown properties and invalid values return false. This is the documented bounded support profile, not a claim that every CSS property or media feature is recognized.

The media profile evaluates simple media-type lists, including `all`, with `screen` as the baked environment. More advanced media queries and `not all` remain outside the executed scope.

## Re-evaluation and invalidation

`athena_css3_condition_at` returns one validated group or operation. Binary validation checks record kinds, source/parent links, postfix arity and intermediate results, rule ranges, depth, and baked match bits.

`athena_css3_condition_evaluate` recomputes postfix operations for a supplied media type and combines the result with all ancestors. `athena_css3_condition_rule_active` finds the innermost owning group, performs the same re-evaluation, and returns true for unconditional rules. The C99 smoke checks screen and print transitions, including a print rule suppressed in the baked screen layout.

These APIs determine condition and rule activity for a new environment. They do not rebuild layout or claim dynamic relayout.

## Verified evidence

Case `001235_conditional3` contains 36 records: thirteen groups and 23 operations across all seven kind values. The nested media/supports/media chain has depth three. Eleven text runs and glyphs render through eleven commands, one batch, and one draw call. The 6,528-byte package has 25 sections and FNV-1a `0xE09D783F`; reference RGBA has FNV-1a `0xDD15C3FD`.

Three upstream WPT fixtures execute with exact green backgrounds and 2/4/4 condition records. The complete `css/css-conditional` inventory classifies **530 files = 3 supported / 134 pending / 393 excluded**, FNV-1a `0x7898CBC4`. Container queries, selector/font conditions, references, support files, and metadata carry explicit exclusion reasons.

Brave 159.1.101.68 confirms all eleven computed text colors at 640×480 and DPR 1. The full-raster comparison has 2,146 channel-byte differences; browser-identical rendering is not claimed. Complete Conditional Rules 3, dynamic relayout, and full WPT execution are also not claimed.

## Validation

```bat
py -3 tools/conditional3_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_conditional3_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_conditional3_(smoke|disabled_smoke|corpus)$" --output-on-failure
```

The generator checks deterministic repeated baking, invalid manifest and invalid condition rejection, physical preorder, exact group/operation/rule links, text colors, three upstream fixtures, the complete classified inventory, Brave metadata, RGBA identity, and independent compile/runtime switches.
