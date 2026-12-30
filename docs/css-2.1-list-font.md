# CSS2.1 list markers and system fonts

## Bounded marker model

`ATHENA_CSS21_ENABLED` and feature 84 use the existing section 78 revision records. The marker formatter uses fixed stack arrays and numeric lookup tables, with no strings, recursion, or marker-specific allocations.

Case `001226_css21_list_font` covers 54 exact codepoint sequences:

- `decimal-leading-zero` at 8/9/10 and 98/99/100/101;
- lower Greek at 16/17 and 23/24/25, including the final-sigma gap and alphabet repetition;
- Armenian and Georgian at 8/9, 98/99/100, 999/1000, and 9998/9999/10000;
- lower Roman at 3998/3999/4000 and upper Roman at 98/99/100;
- lower/upper Latin at 24/25/26/27 and 701/702/703;
- lower Alpha aliases at 24/25/26/27;
- an invalid `ol start` value, which falls back to the first item.

Positive `ol start` values are bounded to 1–65535 and sibling increments saturate at 65535. Negative and reversed starts are outside this profile. Roman values above 3999 and Armenian/Georgian values above 9999 use decimal fallback. Other alphabetic wrapping uses the bounded base-24/base-26 implementation rather than claiming the complete CSS Counter Styles registry.

## System-font cascade

The six system-font keywords retain interned IDs. Parent system-font state is tracked independently from declarations that subsequently override it, so `font: inherit` restores the inherited keyword even after a universal `font-family` declaration. Explicit `font-family` and non-system font shorthand clear the keyword. System shorthand competes through the normal priority order instead of unconditionally replacing a stronger rule.

The fixture checks inheritance, explicit reset, ID-versus-class specificity, source order, shorthand-versus-longhand order, and invalid shorthand suppression. Host font selection is compared relationally in Brave; no universal OS metrics are baked. The captured `font: caption` line height is 18px in Brave and 16px in the bounded fallback.

## Evidence

The deterministic 28,160-byte, 26-section package has FNV-1a `0xEB343336` and contains 85 IDs, 127 DOM nodes, 28 rules, 87 boxes, 65 runs, 195 glyphs, 65 commands, one batch, and 88 delta records. C99 smoke covers all 54 markers, all 12 cascade cases, two sequential reads, and actual RGBA rendering. Compile-disabled smoke rejects section 78.

Brave 159.1.101.68 at 640×900 and DPR 1 matches all 54 computed list-style values and all **216/216 list rectangle components**. Twelve system-font cascade relationships pass, with one documented line-height delta. Independent RGBA has FNV-1a `0xE2B81785`; **12,322 pixels** differ from the browser surface, so the evidence does not claim pixel identity or complete font-metric conformance.

```sh
py -3 tools/css21_list_font_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css21_list_font_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css21_list_font_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
