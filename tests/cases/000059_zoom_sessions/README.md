# 000059 — Independent zoom sessions and bounded switching

## What is tested

Two independent 8-byte zoom states select different variants from one two-read package. The test walks all 19 measured levels, verifies exact rational viewport calculations, performs 2,048 lookups, and alternates 96 renders between 25%, 100%, and 500% on one preallocated pixel buffer. It also checks the independent runtime enable switch and endpoint saturation.

## Expected behavior

One session never changes another session's percent, frame, or target. Disabling a session selects the 100% frame while preserving its stored percent; re-enabling restores variant selection. Variant views remain inside package storage. No runtime cache, parser, relayout, or additional package reads occur.

## Pass criteria

`sizeof(athena_zoom_config_t)==8`; all 19 forward/backward steps match the measured ladder. Viewports include 33%→1920×1440, 67%→960×720, 133%→480×360, 140%→457×342, 150%→426×320, and 500%→128×96. Repeated render hashes remain `0x9982A5C5`, `0x1840DDC5`, and `0x621C31C5`; both loader counters remain 2.

## Run

```sh
athena_zoom_session_smoke tests/cases/000048_zoom_025/golden/zoom-variants-v1.athb
```

The browser evidence for these fixed outputs is in `000048`, `000051`, and `000058`, captured with Brave **159.1.101.67**, 640×480/DPR 1, and zero tolerance. See [the zoom contract](../../../docs/document-zoom.md).

## References

- [Shared package and input](../000048_zoom_025/README.md)
- [Measured controls](../000060_zoom_controls/README.md)
- [Athena memory rules](../../../AGENTS.md)
