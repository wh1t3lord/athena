# CSS1 background-image and repeat

## Versioned representation

Optional section `ATHENA_PACKAGE_SECTION_CSS_1_BACKGROUND` (**43**, version 1) stores **12-byte records**: 16-bit node index, 16-bit image string ID, signed Q4 X/Y position fields, 16-bit flags, and a zeroed reserved field. Position fields default to zero for this stage. Repeat X/Y, attachment-fixed, and percentage-position bits are defined without changing existing C99 structures.

`athena_css1_background` validates record ownership, image strings, flags, and duplicates. Feature **53**, `ATHENA_CSS1_BACKGROUND_ENABLED`, and the runtime feature bitmap are independent. The feature is available by default; the `css1-background` directive selects the new document behavior and preserves packages without that directive.

## Image and repeat behavior

`background-image` accepts `none` and `url(...)`, with embedded resource lookup through the existing dependency graph. Images are not implicitly inherited. Default `repeat` sets both axis bits, `repeat-x` and `repeat-y` select one, and `no-repeat` clears both. Invalid repeat declarations are ignored, preserving the default. A later `none` removes the image.

No-repeat emits a natural 1×1 image command instead of stretching to the element box. Repeats emit bounded 1×1 tile commands with border-box clips: 1024 tiles for a 64×16 box, 64 for repeat-x, and 16 for repeat-y. HTML `<img>` commands keep the previous stretch behavior and validator. The paint validator accepts only CSS1 background tiles that match the record and box coordinates.

The case contains 11 records, 3,154 image commands, seven batches, seven clips, and seven draw calls. All repeat/image values match Brave. Twenty origin/center assertions compare Athena's reference RGBA with Brave's `fromSurface=true` capture. The package is 105,344 bytes with FNV-1a `0x828476BD`; reference RGBA FNV-1a is `0xFB4422C5`.

## Verification

```sh
py -3 tools/css1_background_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_background_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_background_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The runner checks records, repeat values, tile geometry, clipping, 20 pixel samples, deterministic repeated bakes, physical preorder, input/package/browser hashes, two sequential reads, and independent compile/runtime switches. A bake without the directive must omit section 43. Additional codecs remain subsequent work. Position, attachment, shorthand, and the profile-wide inventory are covered by their focused cases and [CSS1 acceptance](css-1-acceptance.md).
