# 000039 — Offline layout baker CLI

## What is tested

- Real `athena_bake --layout` generation from the versioned fixture in `000038_layout_image`.
- Two repeated builds and a reversed source-order manifest, all compared byte-for-byte with the committed golden.
- `--viewport 320x240` and `--font-size 20`, each implying layout generation. The resulting package is loaded with two reads and validated through `athena_layout_open`.
- Rejection of unsupported dimensions, malformed UTF-8, malformed viewport/font-size arguments, combined semantic-stream/layout output, and multiple document roots in the basic layout profile.
- Failure behavior: a nonzero exit code and no partial package output.

## Expected behavior

All three canonical builds equal the 4,928-byte golden with FNV-1a `0xC45F0AC3`. The viewport variant reports 320×240 with a 320-pixel root and 160-pixel body. The font variant reports base size 20 on the root while body retains its explicit 16 px declaration. The source fixture exercises explicit `display:block`, `inline`, and `none`, fixed px and auto dimensions, percent body width, and inherited font size/color.

The basic layout profile requires one document with inline semantic sections. These restrictions keep profile matching and two-read loading deterministic; streamed layout and multiple layout roots are separate future extensions.

## Pass criteria

The integration executable returns zero and prints `athena layout bake smoke: success`. Every valid package opens successfully with two reads; every invalid invocation fails without leaving an output file.

## Run

```sh
athena_layout_bake_smoke \
  path/to/athena_bake \
  tests/cases/000038_layout_image/input \
  tests/cases/000038_layout_image/golden/layout-v1.athb \
  tests/cases/000039_layout_cli/input \
  tests/cases/000034_semantic_image/input/semantic.athbake \
  build/layout-bake-work
```

Direct examples:

```sh
athena_bake --manifest tests/cases/000038_layout_image/input/layout.athbake --output layout.athb --layout
athena_bake --manifest tests/cases/000038_layout_image/input/layout.athbake --output viewport.athb --viewport 320x240
athena_bake --manifest tests/cases/000038_layout_image/input/layout.athbake --output font.athb --font-size 20
```
