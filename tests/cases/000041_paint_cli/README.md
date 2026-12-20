# 000041 — Offline display-list baker CLI

## What is tested

- Real `athena_bake --paint` generation from the fixture in `000040_paint_frame`.
- Two repeated builds and a reversed source/resource/dependency order, compared byte-for-byte with the committed golden.
- `--paint --viewport 320x240 --font-size 20`, including profile dimensions, inherited explicit body font size, command count, and adjusted body width.
- Independent feature selection: `--layout` does not expose a paint frame, while `--paint` implies semantic and layout generation.
- Rejection of missing image resources, malformed `url(...)`, unsupported overflow values, and combined paint/semantic-stream output without partial files.

## Expected behavior

All canonical builds equal the 5,504-byte golden with FNV-1a `0x79B5E5E0`. The environment variant opens through two reads and contains 15 commands, 7 batches, and 2 clips. Its root font size is 20; body retains its explicit 16 px declaration, and its width is 304 pixels. The layout-only package returns `ATHENA_STATUS_UNSUPPORTED_FEATURE` from `athena_paint_open`.

## Pass criteria

The integration executable returns zero and prints `athena paint bake smoke: success`. Valid packages open with their expected profile. Every invalid invocation fails without leaving an output file.

## Run

```sh
athena_paint_bake_smoke \
  path/to/athena_bake \
  tests/cases/000040_paint_frame/input \
  tests/cases/000040_paint_frame/golden/paint-v1.athb \
  tests/cases/000041_paint_cli/input \
  build/paint-bake-work
```

Direct examples:

```sh
athena_bake --manifest tests/cases/000040_paint_frame/input/paint.athbake --output paint.athb --paint
athena_bake --manifest tests/cases/000040_paint_frame/input/paint.athbake --output profile.athb --paint --viewport 320x240 --font-size 20
athena_bake --manifest tests/cases/000040_paint_frame/input/paint.athbake --output layout-only.athb --layout
```
