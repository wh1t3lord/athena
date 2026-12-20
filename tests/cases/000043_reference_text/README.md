# 000043 — Reference text primitives

## What is tested

The C++11 consumer loads `golden/text-v1.athb` and checks every text command and positioned glyph produced from `A a . ? Ω`. It validates the custom 5×7 lookup, 2× pixel scaling, 8 px baked advance, space handling, RGBA8 text color, and the common fallback mask for unsupported ASCII and non-ASCII codepoints.

The bitmap expectations are declared independently in the test. A full output hash supplements the per-glyph pixel checks.

## Expected behavior

- Environment: 640×480 RGBA8, opaque white clear, 16 px base font, zero pixel tolerance.
- Nine one-glyph text commands share one text batch and produce one draw call. Space codepoint 32 advances the baked position but emits no geometry.
- Glyphs begin at `(8 + 8 * index, 24)` and have color `0x204080FF`.
- `A`, lowercase `a`, and `.` match their exact lookup rows. `?` and U+03A9 use the same outlined fallback glyph.
- Full RGBA8 FNV-1a is `0x262F6B85`.

## References

- [CSS Fonts Level 3](https://www.w3.org/TR/css-fonts-3/#font-size-prop): the bounded 16 px sizing input.
- [HTML 5.3](https://www.w3.org/TR/2021/NOTE-html53-20210128/): source text-content semantics.
- [Athena reference renderer](../../../docs/reference-renderer.md): deliberately limited built-in glyph model.

This is an **IMPLEMENTING** renderer primitive case. It does not assert system-font selection, font shaping, BiDi, hinting, or Brave font rasterization parity; those belong to the text and comparison stages.

## Pass criteria

The executable returns zero after checking all nine codepoints, every expected glyph mask pixel, the empty-space behavior through batch statistics, and the complete image hash. The pinned package has 2,176 bytes and FNV-1a `0x19CD3F91`.

## Run

```sh
athena_reference_text_cpp11_smoke tests/cases/000043_reference_text/golden/text-v1.athb
athena_reference_text_cpp20_smoke tests/cases/000043_reference_text/golden/text-v1.athb
```

Rebuild the package with `athena_bake --manifest tests/cases/000043_reference_text/input/text.athbake --output tests/cases/000043_reference_text/golden/text-v1.athb --paint`.
