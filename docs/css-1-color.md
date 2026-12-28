# CSS1 color and background-color

## Versioned representation

Optional section `ATHENA_PACKAGE_SECTION_CSS_1_COLOR` (**42**, version 1) stores **12-byte records**: 16-bit node index, zeroed 16-bit reserved field, 32-bit foreground RGBA, and 32-bit background RGBA. The current fixture contains 38 records, including hidden elements whose computed values precede display filtering.

`athena_css1_color` validates section version, stride, flags, ownership, and duplicates before returning a record. Feature **52**, `ATHENA_CSS1_COLOR_ENABLED`, and the runtime feature bitmap provide independent compile-time and runtime control. The feature is compiled and runtime-enabled by default; the manifest directive `css1-color` selects these versioned semantics for a document, preserving existing package bytes. A bake without that directive must omit section 42. Existing semantic-image structures and other CSS profiles are unchanged.

## Supported behavior

The CSS1 parser supports all 16 named colors, `#rgb`, `#rrggbb`, and comma-separated `rgb()` with integer or percentage channels. Named keywords and the `rgb()` function are ASCII case-insensitive. Integer channels clamp to 0–255; percentages clamp to 0–100% and convert to RGBA8 with nearest-integer rounding. Whitespace around channels and commas is supported.

Foreground inherits by default and explicit `inherit` uses an immutable parent value. Background starts transparent and is not implicitly inherited; explicit `inherit` uses the parent background. `transparent` is accepted for `background-color` and rejected for CSS1 `color`, preserving any earlier valid declaration. Invalid hex, RGB arity, tokens, and channels do not override valid declarations. Existing profiles retain their previous parsing behavior.

The current case has 36 computed pairs: 35 match Brave exactly. The only delta is `color-transparent`, where CSS1 preserves red (`0xFF0000FF`) and Chromium computes transparent black.

## Rendering evidence

Case `001191_css1_color` includes 19 empty colored blocks. Evidence decodes both Athena's reference RGBA and Brave's real `fromSurface=true` PNG, then compares each corresponding block's center pixel with the expected RGBA8 value. This isolates color correctness from font rasterization and UA layout differences. The package is 14,400 bytes with FNV-1a `0x7CA9FE04`; reference RGBA FNV-1a is `0x15157745`. Browser PNG SHA-256 is validated from the committed capture.

## Verification

```sh
py -3 tools/css1_color_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_color_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_color_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The runner checks computed records, Brave styles, 19 pixel samples, deterministic repeated bakes, physical preorder, input/package/browser hashes, two sequential reads, and independent compile/runtime switches. Complete CSS1 and browser-identical glyph rasterization are not claimed.
