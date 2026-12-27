# HTML 5.0 control layout and paint

## Optional feature and runtime gate

HTML5 control rendering uses append-only optional feature ID 43, `ATHENA_FEATURE_HTML_5_0_CONTROLS`, and the independent `ATHENA_HTML50_CONTROLS_ENABLED` compile-time macro. Features default to enabled; define the macro to zero to remove them. Existing HTML5 packages do not change behavior because they do not carry this optional bit.

The offline manifest enables the profile explicitly:

```text
html-profile html5.0
css-profile css3
html5-controls
```

`athena_html50_controls_open` validates both the package bit and the caller's runtime configuration before opening the layout image. Runtime disable returns `UNSUPPORTED_FEATURE`; physical removal returns `NOT_COMPILED`; an ordinary package without feature 43 returns `PROFILE_MISMATCH`.

```c
athena_config_t config = athena_config_create();
athena_layout_image_t layout;
athena_status_t status = athena_html50_controls_open(&package, &config, &layout);
```

The implementation adds no DOM nodes and performs no allocation or pointer fixup while loading. Layout boxes, text runs, glyphs, images, commands, and batches remain linear precomputed records.

## Basic visual profile

The supported HTML5 controls are:

- Text-like INPUT values, including password as one `*` per Unicode scalar.
- Checked/unchecked checkbox/radio backgrounds, without drawing their value as an internal label.
- Single SELECT with the last selected enabled option and collapsed presentation whitespace.
- TEXTAREA with preserved line breaks and independent line Y coordinates.
- Submit/reset/button labels and embedded BMP image-submit controls. Hidden inputs create no box.

Absolute `left`/`top` offsets are supported in the bounded basic CSS profile. Text branches inherit `preserve_space` from their control parent. Ordinary text nodes retain their own text flags; control-generated runs use `ATHENA_LAYOUT_TEXT_CONTROL` and retain the source INPUT/SELECT node index.

Colors use `0xRRGGBBAA`: text controls are light gray, checked choices dark gray, and unchecked choices light gray. Text uses the deterministic 5×7 reference font. This is an Athena basic visual profile, not a browser UA stylesheet or typography claim.

## Geometry and RGBA evidence

Case [`001176_html50_controls`](../tests/cases/001176_html50_controls/README.md) contains ten visible control boxes and one hidden control. **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1 supplies actual `getBoundingClientRect` rectangles and checked/selected/value state. All 11 browser controls match the baked geometry and state with zero unexpected differences. Canonical DOM also has zero differences.

The layout produces 19 commands and 13 batches/draw calls. Text checks cover `Hello`, six password asterisks, selected `B`, textarea lines at Y 50 and 66, `Go`, and `Press`. Reference and D3D11 outputs are byte-identical, with 1,228,800 RGBA bytes and FNV-1a **`0xED077C05`**.

The package is **7,360 bytes**, FNV-1a **`0x6605AB34`**, with 25 sections, one document, three sources, and two sequential reads. C99, C++11, C++20, disabled, D3D11, and deterministic-bake consumers pass. `tools/html50_controls_evidence.py --smoke <consumer>` renders a fresh RGBA golden and compares every byte; `--check` reproduces the committed evidence without changes.

General browser typography, full UA widgets, interaction/editing, and full CSS positioning are outside this stage. The reference is [W3C HTML 5.0 form controls](https://www.w3.org/TR/2014/REC-html5-20141028/#forms).
