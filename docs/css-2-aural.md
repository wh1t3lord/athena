# CSS2 aural computed profile

## Feature and binary model

Stable feature 83, `ATHENA_FEATURE_CSS_2_AURAL`, is enabled by default through `ATHENA_CSS2_AURAL_ENABLED=1`. The extended runtime switch is independent. The `css2-aural` manifest directive requires `css-profile css2`; section 54 advertises optional word `8`.

Section 77 version 1 stores 40-byte records for every element. Interned IDs cover voice family, `play-during`, and cue URIs. Unsigned Q4 values cover time, percentage, frequency, and volume; signed Q1 values cover azimuth and elevation. Bit flags preserve percent/keyword/behind/mix/repeat/silent modes, while packed nibbles select pitch, speech-rate, azimuth, and elevation keywords. Other fields store pitch-range, richness, stress, and the four `speak*` lookups.

C99 `athena_css2_aural` validates element ownership, monotonically increasing unique nodes, all IDs, value ranges, keyword/flag agreement, reserved bytes, and duplicates. Compile-disabled lookup returns `NOT_COMPILED`; compile-disabled semantic/layout opening rejects section 77. Existing config/header ABI and all previous section IDs and strides remain unchanged.

## Cascade and media behavior

The baker supports all 20 CSS2 aural properties:

- `azimuth`, `cue`, `cue-after`, `cue-before`, `elevation`;
- `pause`, `pause-after`, `pause-before`, `pitch`, `pitch-range`;
- `play-during`, `richness`, `speak`, `speak-header`, `speak-numeral`, `speak-punctuation`;
- `speech-rate`, `stress`, `voice-family`, and `volume`.

All are inherited by default and support explicit `inherit`. `cue` and `pause` expand into their longhands using ordinary declaration priorities. URI atoms are interned before canonical string remapping, so shorthand URIs remain separate stable IDs without source pointers or runtime parsing.

Angles accept `deg`, `grad`, and `rad`; time accepts `ms`, `s`, and percentage; pitch accepts `Hz` and `kHz`; volume accepts numbers and percentages. Invalid negative/range/unit declarations do not displace a valid lower-priority value. Numeric storage is bounded to the public Q4/Q1/`uint8_t` fields.

The aural profile treats `@media aural` and `@media speech` as active and `@media screen` as suppressed. `@media all` remains active. Existing packages without `css2-aural` keep the previous screen behavior.

## Evidence and limits

Case `001223_css2_aural` contains 29 identified targets and 32 element records. Its 76 DOM nodes, 33 rules, 31 boxes, 28 text runs/glyphs, and 28 commands exercise every property, all keyword families, shorthand, inheritance, media selection, and invalid suppression. The evidence validates **580 computed property checks** against hand-written CSS2 expectations. The 14,016-byte package has 25 sections and FNV-1a `0x7420D11C`.

Brave 159.1.101.68 at 640×640 and DPR 1 returns nonempty values only for `speak`. **28/29** values match; `media-aural` differs because Athena evaluates aural media while the browser captures screen media. The other **551 comparisons** across 19 properties are empty in this Chromium revision and are recorded as unsupported browser values, not as successful browser conformance.

Repeated bake, legacy manifests, malformed directives, canonical preorder, two sequential reads, malformed and duplicate records, and independent compile/runtime switches are checked. The profile does not play audio, resolve speech voices, or compare a speech engine. Its PASS covers bounded CSS2 computed behavior, not complete CSS2 or browser-identical speech output.

```sh
py -3 tools/css2_aural_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css2_aural_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css2_aural_(smoke|disabled_smoke|corpus)$' --output-on-failure
```
