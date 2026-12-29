# CSS1 background-position and attachment

## Shared record layout

Section 43 version 1 retains the 12-byte layout introduced for images and repeats: node and image string IDs, signed Q4 X/Y positions, flags, and a zeroed reserved field. Percentage-axis bits, repeat-axis bits, and `ATHENA_CSS1_BACKGROUND_ATTACHMENT_FIXED` are independent flags. No C99 structure or package stride changes are required.

`athena_css1_background` validates image strings, ownership, flags, and duplicates. Feature 53 and the `css1-background` document directive retain independent compile/runtime behavior and legacy packages.

## Position and attachment behavior

Percentages use the remaining dimension after subtracting the natural 1×1 image. One value sets X and centers Y; a second value sets Y. `left`, `right`, `top`, `bottom`, and `center` normalize to percentages in either order. Signed lengths support `px`, `pt`, `pc`, `mm`, `cm`, `in`, `em`, and `ex`; `em` and `ex` use the element's font size with the bounded half-em `ex` fallback. Invalid declarations preserve the previous position.

No-repeat emits one natural image at the computed position. Repeat offsets shift the grid until it covers the positioning area, including negative origins and partial tiles clipped to the element. `scroll` uses the element padding box; `fixed` uses the viewport and clips to the element. The paint validator repeats the same origin and grid calculations before accepting tile commands.

The case contains 15 records, 2242 commands, 14 batches, 14 clips, and 14 draw calls. Fourteen position/attachment values match Brave; the `ex` case is an explicit font-metric delta (`8.94531px` versus the 10px fallback). Twenty-eight pixel assertions compare Athena and Brave, with fractional positions sampled by nearest pixel center. The package is 78,208 bytes; reference RGBA is reproduced by the C99 smoke.

## Verification

```sh
py -3 tools/css1_position_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css1_position_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R '^athena_css1_position_(smoke|disabled_smoke|corpus)$' --output-on-failure
```

The runner checks records, position/attachment strings, first-tile coordinates, clipping, 28 pixel samples, deterministic repeated bakes, physical preorder, input/package/browser hashes, two sequential reads, and independent compile/runtime switches. A bake without the directive must omit section 43. The shorthand and profile-wide inventory are covered by their focused cases and [CSS1 acceptance](css-1-acceptance.md).
