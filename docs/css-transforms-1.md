# CSS Transforms Level 1 implementation notes

## Scope

Athena implements a bounded 2D profile of [CSS Transforms Level 1](https://www.w3.org/TR/css-transforms-1/). Supported functions are `translate()`, `translateX()`, `translateY()`, `scale()`, `scaleX()`, `scaleY()`, `matrix()`, `rotate()`, `skewX()`, and `skewY()`. Length, percentage, and `calc()` arguments use the shared bounded CSS value evaluator where the grammar permits them. Multiple functions compose from left to right. Executable raster evidence covers solid affine backgrounds and transparent-glyph geometry; arbitrary-angle antialiasing and visible transformed glyph rasterization are subsequent work.

## Binary and API model

Feature 112 and optional section 124 are append-only. `ATHENA_TRANSFORMS1_ENABLED` defaults to 1 and removes the implementation when set to 0. The existing feature-extension bitmap provides an independent runtime switch without changing the C ABI.

Each `athena_transform_2d_t` record is exactly 40 bytes: preorder node, source declaration, six float matrix components, two used float origin components, bit flags, and zero reserved fields. The matrix is stored in CSS order `(a,b,c,d,e,f)`. Translation records have `(1,0,0,1,tx,ty)`. Records for `none`, `initial`, and `unset` retain identity matrices; origin-only records also retain identity. Used origins resolve percentages and lengths against the element's border box.

C99 indexed and node lookup APIs validate section version, stride, ordering, flags, finite bounded values, identity invariants, and declaration IDs. Runtime disabling returns `UNSUPPORTED_FEATURE`; compile-disabled APIs return `NOT_COMPILED`. Unknown old packages do not contain section 124 and retain their existing behavior.

Optional section 125 stores 48-byte `athena_transform_2d_world_t` records: preorder node, six world-matrix floats, four source-rectangle floats, and zero reserved fields. `athena_transform_2d_world_at()` and `athena_transform_2d_world()` expose the same indexed and preorder-node lookup contract as section 124. World sections are emitted only for general matrices or transformed ancestors, so translation/scale packages preserve their previous bytes.

## Translation pipeline

The baker parses functions linearly without an AST. Argument splitting tracks nested parentheses with a bounded depth, and the shared CSS value evaluator resolves lengths, percentages, and `calc()`. Percentages use the element's own border-box width or height. Inherited matrices and origins are looked up in the already computed parent record.

Translation is applied after normal flow, Flexbox, Grid, and Writing Modes. The existing linear page-shift moves the complete subtree's boxes, text runs, glyphs, and list-image requests. It does not reflow siblings. The display list then consumes final coordinates, preserving reference and D3D11 parity and the two-read matched-load contract.

## Executable evidence

Case `001299_css3_transform_translate` covers length and percentage translations, multiple functions, nested transforms, inherited transforms and origins, `none`, `initial`, and `unset`. Its **30,656-byte** package has 35 sections, ten records, eleven commands/batches/draw calls, one glyph, and FNV-1a `0x7C8FC5F7`; reference RGBA is `0xF1AAC345`.

Brave confirms **10 DOMRects**, **10 matrices**, **10 origins**, **1/1 glyph position**, and **0 differing pixels / 307,200** for the translated backgrounds. Repeated/reversed/CRLF bakes are deterministic. Two negative manifests, runtime disabling, compile disabling, and malformed-record rejection are covered. D3D11/reference parity is byte-exact.

Run:

```bat
py -3 tools/transform2d_translate_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_transform_translate_smoke.exe --disabled-smoke build/vs26/Debug/athena_transform_translate_disabled_smoke.exe --d3d-smoke build/vs26/Debug/athena_transform_translate_d3d11_smoke.exe --check
```

## Scale and nested origins

Stage 5.13.2.1 adds `scale()`, `scaleX()`, and `scaleY()` with isotropic, anisotropic, and zero factors. Scale records use flag `ATHENA_TRANSFORM_2D_SCALE` (`0x40`) without changing the 40-byte record. Matrices compose as `M = M × F`: translation after scale uses current matrix columns, while scale after translation leaves translation components unchanged.

All local records are computed before any matrix is applied. The baker then applies transforms in reverse preorder, resolving each child's matrix and origin before applying the parent's matrix to the complete subtree. Axis-aligned boxes transform two opposite corners and retain positive dimensions. Padding and text/glyph coordinates use the same matrix. Visible-overflow parent clips are detached consistently in both the baker and the paint validator so transformed children can extend beyond their parent; explicit overflow clips remain in effect.

Case `001300_css3_transform_scale` has a **31,040-byte** package with 35 sections, eleven records, eleven commands/batches/draw calls, one glyph, and FNV-1a `0x285CA12B`; reference RGBA is `0x5C3C5FA5`. Brave confirms **11 DOMRects**, **11 matrices**, **11 origins**, **1/1 glyph position**, and **0 differing pixels / 307,200** for scaled backgrounds. D3D11/reference parity is byte-exact. Repeated/reversed/CRLF bakes and two negative manifests pass. General matrices are covered by `001301`; visible scaled glyph rasterization remains subsequent work.

Run:

```bat
py -3 tools/transform2d_scale_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_transform_scale_smoke.exe --d3d-smoke build/vs26/Debug/athena_transform_scale_d3d11_smoke.exe --check
```

## General matrices and world transforms

Stage 5.13.2.2 adds `matrix()`, `rotate()`, `skewX()`, and `skewY()` using `ATHENA_TRANSFORM_2D_GENERAL` (`0x80`). Function composition remains `M = M × F`; local records preserve computed CSS matrices and used origins, while world records compose transformed ancestors. Local records are calculated in preorder and used in reverse preorder without recursive traversal. A transformed glyph's full em rectangle is transformed once through its world matrix.

The reference backend maps solid rectangles through the affine world matrix. D3D11 uses the embedded affine shader with destination-color sampling from a copied render target, so skew coverage composes with the already painted destination exactly like the reference backend. The two paths produce identical RGBA and batch statistics. This scope does not claim arbitrary-angle antialiasing or visible transformed glyph contours.

Case `001301_css3_transform_matrix` has a **29,888-byte** package with 36 sections, eight local records, eight world records, nine commands/batches/draw calls, one glyph, and FNV-1a `0x86DF48FA`; reference RGBA is `0x940B4F6D`. Brave confirms **8 DOMRects**, **8 local matrices**, **8 world matrices**, **8 origins**, **1/1 glyph rectangle**, and **0 differing pixels / 307,200** for solid affine backgrounds and transparent-glyph geometry. Repeated/reversed/CRLF bakes, two negative manifests, runtime/compile disabling, malformed-record rejection, and D3D11/reference parity pass.

Run:

```bat
py -3 tools/transform2d_matrix_evidence.py --bake build/vs26/Debug/athena_bake.exe --smoke build/vs26/Debug/athena_transform_matrix_smoke.exe --d3d-smoke build/vs26/Debug/athena_transform_matrix_d3d11_smoke.exe --check
```
