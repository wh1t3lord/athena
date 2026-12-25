# 000060 — Zoom keyboard, wheel, and held-key controls

## What is tested

The C++20 control test checks the exact session ladder and the production 350 ms/90 ms repeat model. The real Win32 application additionally receives Ctrl+NumpadPlus, Ctrl+wheel in both directions, Ctrl+0, Tab, Left/Right, and held zoom messages through its window procedure.

## Expected behavior

The measured Brave **159.1.101.67** ladder is:

`25, 33⅓, 50, 66⅔, 75, 80, 90, 100, 110, 125, 133⅓, 140, 150, 175, 200, 250, 300, 400, 500` percent.

The stored integer percents are `25,33,50,67,75,80,90,100,110,125,133,140,150,175,200,250,300,400,500`; 33/67/133 use rational thirds and 140 uses 7/5. Plus/minus saturate at the endpoints, Ctrl+0 selects 100%, and one wheel notch moves one step. Held input acts immediately, waits 350 ms, then repeats every 90 ms. Every changed percent reloads a matched precomputed frame and real Brave PNG, not a stretched bitmap.

## Pass criteria

The control smoke verifies the complete ladder and repeat timing. The native smoke starts at `000051`/100%, performs plus, held-plus, wheel up/down, reset, case navigation, and Tab, then closes with zero pixel differences and 100% selected. `tools/capture_brave.py` validates the actual `cssVisualViewport.zoom` after native input rather than trusting requested percentages.

## Run

```sh
athena_zoom_controls_smoke
athena_conformance --root . --case 000051
athena_conformance --root . --smoke
python3 tools/capture_brave.py --browser PATH \
  --html tests/cases/000048_zoom_025/input/index.html \
  --output build/brave-125.png --metadata build/brave-125.json \
  --work build/brave-control-125 --width 640 --height 480 --dpr 1 \
  --zoom 125 --headful --native-zoom --trace-zoom
```

## References

- [Pinned Brave identity](../../standards/references.txt)
- [Document zoom contract](../../../docs/document-zoom.md)
- [Chromium page zoom implementation](https://chromium.googlesource.com/chromium/src/+/main/components/zoom/page_zoom.cc)

The pinned local browser exposes the intermediate 133⅓% and 140% steps recorded above; tests follow the measured browser behavior.
