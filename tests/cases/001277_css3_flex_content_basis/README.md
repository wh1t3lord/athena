# 001277 — CSS Flexible Box Level 1 min/max-content basis

## What is tested

This case covers `flex-basis: min-content` and `flex-basis: max-content` for horizontal flex items with breakable Ahem text. It also checks specified-width independence, shrink resolution, explicit min/max clamps, unwrapped max-content measurement, and final-size soft-wrap reflow. The normative references are [CSS Flexible Box Layout Level 1](https://www.w3.org/TR/css-flexbox-1/#flex-basis-property) and [CSS Sizing Level 3](https://www.w3.org/TR/css-sizing-3/#intrinsic-sizes).

Every item contains `AB CD`. Its longest word is 32px and its unwrapped line is 80px. These two values distinguish the intrinsic sizing modes from the previously covered `content`, automatic, length, percentage, and calc bases.

## Inputs

- [`content.html`](input/content.html), [`content.css`](input/content.css), and [`content.athbake`](input/content.athbake) — eight containers/items with embedded Ahem resources.
- [`invalid-profile.athbake`](input/invalid-profile.athbake) and [`duplicate.athbake`](input/duplicate.athbake) — rejected manifests.
- [`content-v1.athb`](golden/content-v1.athb), [`content-v1.rgba`](golden/content-v1.rgba), [`content-v1.json`](golden/content-v1.json), and [`content-manifest.txt`](golden/content-manifest.txt) — deterministic executable evidence.
- [`browser-content.json`](golden/browser-content.json) and [`browser-content.png`](golden/browser-content.png) — Brave 159.1.101.68 capture at 640×480, DPR 1, with computed styles and per-character metrics.

## Expected behavior

The package has **34,304 bytes**, 37 sections, eight containers/items, eight ordered clips, 24 text runs, and 40 glyphs. It contains 32 commands and 16 batches/draw calls. Package FNV-1a is `0xC69B9368`, RGBA FNV-1a is `0xFDB0AAC5`, and loading performs two sequential reads. Existing 18-byte item records use append-only basis kinds 5 and 6 with zero length/percentage fields.

Min-content produces **32px**, max-content produces **80px**, and a specified `width:10px` does not replace either intrinsic basis. Min-content remains 32px with shrink enabled; max-content shrinks to the 40px container. An explicit minimum raises min-content to **48px**, and an explicit maximum clamps max-content to **24px**.

Max-content is measured before soft wrapping, so the 80px items place all five characters on one line. The other fixtures preserve the expected two-line positions, including a zero-width trailing space at the first line end.

Brave confirms all **16 named DOMRects**, **40/40 glyph positions**, computed basis keywords, and **0 differing pixels / 307,200**. D3D11/reference RGBA and statistics match exactly. Repeated/reversed/CRLF bakes are deterministic, embedded Ahem resources remain unchanged, and both invalid manifests are rejected.

## Pass criteria

- All 16 rectangles, 40 glyphs, basis kinds, zero numeric fields, and ordered clips match.
- Min/max-content, specified-width independence, shrink, and both clamp directions produce the exact expected sizes.
- Package and RGBA identities reproduce byte-for-byte, Brave pixels are exact, and D3D11 matches the reference backend.

## Run

```bat
cmake --build build/vs26 --config Debug --target athena_bake athena_css3_flex_content_basis_smoke athena_css3_flex_content_basis_d3d11_smoke --parallel 8
py -3 tools/flexbox1_content_basis_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_css3_flex_content_basis_smoke.exe --d3d-smoke build/vs26/Debug/athena_css3_flex_content_basis_d3d11_smoke.exe --check
ctest --test-dir build/vs26 -C Debug -R "^athena_css3_flex_content_basis" --output-on-failure
```

Column intrinsic basis, nested intrinsic contributions, general inline-sequence wrapping, full Flexbox Level 1, and full WPT remain subsequent work. See [`docs/css-flexbox-1.md`](../../../docs/css-flexbox-1.md).
