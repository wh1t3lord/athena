# Athena binary package format

## Status

Current format: **1.1.0**, serialization ABI **1**, directory version **1**.

The format stores precomputed document data in a fixed little-endian layout. A self-contained package has no serialized host pointers and requires no HTML/CSS parsing, DOM construction, per-node pointer fixups, or initial layout/paint at load time.

The pinned compatibility fixture is `tests/cases/000031_compatibility/golden/single-document-v1.athb`: **384 bytes**, FNV-1a **`0x0A6184C2`**.

## Fixed header and payload

Every package starts with `athena_binary_header_t`, exactly 64 bytes. The payload begins immediately after it at file offset 64 and is loaded into caller-provided aligned memory.

| Field | Byte offset | Size |
| --- | ---: | ---: |
| Magic `ATHB` | 0 | 4 |
| Header size | 4 | 2 |
| Format MAJOR/MINOR/PATCH | 6 | 6 |
| Serialization ABI | 12 | 2 |
| Directory version | 14 | 2 |
| Baker version | 16 | 6 |
| Standards manifest | 22 | 2 |
| HTML/CSS profiles | 24 | 4 |
| Required features | 28 | 8 |
| Optional features | 36 | 8 |
| Section count | 44 | 2 |
| Document count | 46 | 2 |
| Default document ID | 48 | 2 |
| Payload alignment | 50 | 2 |
| Payload size | 52 | 4 |
| Environment profile | 56 | 2 |
| Package flags | 58 | 2 |
| Directory byte size / reserved[0] | 60 | 2 |
| Reserved[1], zero | 62 | 2 |

`reserved[0]` is the byte size of the section directory. `reserved[1]` must remain zero. Payload offsets in section records are relative to the payload start, never to host addresses. Because `reserved[0]` is 16-bit, a MINOR 1 directory is limited to 65,535 bytes or 2,730 records (`ATHENA_PACKAGE_MAX_SECTIONS`). Larger directories return `ATHENA_STATUS_UNSUPPORTED_FORMAT` instead of being truncated; a different layout is required for them.

## Section directory

The directory starts at payload offset 0 and consists of 24-byte `athena_package_section_t` records with independent `ATHENA_PACKAGE_SECTION_VERSION`.

Each record contains:

- 16-bit ID, bit flags, version, and stride;
- 32-bit relative offset and byte size;
- 16-bit count, chunk count, alignment, and reserved field.

Validation covers directory size, duplicate IDs, record version, stride/count consistency, overflow-safe ranges, alignment, chunk metadata, and known required flags. Unknown optional sections and optional feature bits are ignored without interpretation. Unknown required sections/features are rejected before rendering.

| Section | ID | Record representation |
| --- | ---: | --- |
| DOM | 1 | Format-specific linear records |
| CSS | 2 | Format-specific linear records |
| Strings | 3 | Format-specific interned strings |
| Resources | 4 | 28-byte resource records |
| Layout | 5 | 72-byte preorder basic-layout boxes |
| Paint | 6 | 32-byte ordered rect/text/image commands |
| Source manifest | 7 | 20-byte source records |
| Source strings | 8 | Compact byte pool |
| Sources | 9 | Compact byte pool |
| Source maps | 10 | 24-byte source maps |
| Documents | 11 | 20-byte document records |
| Document references | 12 | 8-byte navigation references |
| Document sources | 13 | 8-byte mappings |
| Resource dependencies | 14 | 8-byte dependency records |
| Resource lookup | 15 | 4-byte content lookup entries |
| String table | 16 | 8-byte interned string records |
| DOM attributes | 17 | 8-byte attribute records |
| CSS selector parts | 18 | 16-byte selector-part records |
| CSS declarations | 19 | 8-byte declaration records |
| CSS lookup | 20 | 8-byte tag/ID/class lookup entries |
| DOM ID lookup | 21 | 4-byte ID/node entries |
| CSS class names | 22 | 2-byte interned string IDs |
| Chunk directory | 23 | 16-byte external chunk records |
| Layout text | 24 | 28-byte text-run records |
| Layout glyphs | 25 | 16-byte positioned codepoint records |
| Layout profile | 26 | 16-byte environment/layout version records |
| Paint batches | 27 | 12-byte maximal consecutive batch records |
| Paint clips | 28 | 24-byte nested clip records |
| Feature extensions | 54 | One 16-byte required/optional word record for IDs 64–127 |
| CSS1 border style | 55 | 8-byte per-side style records |
| CSS1 display | 56 | 4-byte block/inline/list-item/none records |
| CSS1 float/clear | 57 | 4-byte node/flags/reserved records for left/right and clear directions |
| CSS1 list-style | 58 | 8-byte node/image-ID/resource/type/position records |
| CSS1 box size | 59 | 16-byte specified width/height values and dimension kinds |
| CSS1 white-space | 60 | 4-byte node/mode/reserved records for normal/pre/nowrap |
| CSS1 cascade | 61 | 16-byte winning color rule/declaration/specificity records |
| CSS1 pseudo | 62 | 16-byte first-line/first-letter colors and pseudo-rule records |
| CSS2 selector attributes | 63 | 12-byte presence/exact/includes/dash/language records |
| CSS2 cascade origins | 64 | 16-byte winning origin/declaration/specificity records |
| CSS2 text style | 65 | 8-byte node/font-size-adjust/font-stretch/direction/unicode-bidi records |
| CSS2 text shadows | 66 | 16-byte RGBA/node/index/signed-Q4 offset and blur records |
| CSS2 positioning | 67 | 28-byte containing-block/offset/z-index/clip/overflow/visibility records |
| CSS2 stacking | 68 | 8-byte stable parent/z-order/flags records |
| CSS2 sizing | 69 | 18-byte node/four-Q4-dimension/kind records |
| CSS2 tables | 70 | 32-byte grid/span/inherited table mode/border records |
| CSS2 generated content | 71 | 20-byte declaration/rule/pseudo/run-range/marker records |
| CSS2 counters | 72 | 16-byte node/scope/value/declaration-name-range records |
| CSS2 outlines | 73 | 12-byte width/style/color/invert records |
| CSS2 cursor lookups | 74 | 4-byte node/cursor/URI-fallback records |
| CSS2 page styles | 75 | 12-byte node/name/page/packed-break/orphans/widows records |
| CSS2 pages | 76 | 28-byte page-local box/text/glyph/command ranges, dimensions, marks and name |
| CSS2 aural | 77 | 40-byte computed URI/keyword/time/angle/rate/voice records for all 20 aural properties |
| Application/user | 0x8000+ | Optional application-owned data |

Existing numeric IDs and strides never change. Extensions use new optional IDs, parallel sections, and new operations. Unknown required IDs are not a compatibility mechanism. The original four required/optional feature words and their header offsets remain fixed. Section 54 adds independent extended words: unknown required bits return `ATHENA_STATUS_NOT_COMPILED` during package loading, while optional bits remain forward-compatible at the package layer. Extended semantic opening validates both used groups against the versioned runtime extension config. See [`css-1-border-style.md`](css-1-border-style.md).

Semantic DOM/CSS tables use IDs 1–3 and 16–22 with feature bit 25; their record and validation contracts are specified in [`semantic-image.md`](semantic-image.md). External semantic chunks use directory ID 23, feature bit 26, absolute sidecar offsets, and the separate callback contract in [`semantic-streaming.md`](semantic-streaming.md). Basic layout uses IDs 5 and 24–26 with feature bit 27 and an independently versioned environment profile. Its precomputed boxes, text runs, glyph ranges, validation, and bounded behavior are specified in [`layout-image.md`](layout-image.md). Display lists use IDs 6 and 27–28 with feature bit 28. Their command order, maximal consecutive batches, nested clips, resource references, and validation are specified in [`paint-frame.md`](paint-frame.md).

## Text source normalization

HTML/CSS source bytes are normalized in place before content IDs and baking. CRLF and bare CR become LF without another allocation, matching the text whitespace model and making repeated, reverse-order, and cross-EOL builds byte-identical. Binary resources are never normalized. Source payloads, source maps, and content IDs therefore use the same canonical text bytes independently of checkout EOL policy. Case `000047_source_to_pixel` verifies an explicitly generated CRLF copy against the same golden package.

## Version rules

- **MAJOR** changes only for incompatible layout or semantic changes. Other major versions are rejected; runtime migration is not attempted.
- **MINOR** changes for compatible additions. Readers accept older minor versions only while every required record and flag is understood. Future minor versions are rejected before payload I/O.
- **PATCH** changes for fixes that do not alter layout. A newer patch does not change directory or record interpretation and is accepted.
- **Serialization ABI** identifies the byte representation, including endianness and primitive layout. Incompatible values return `ATHENA_STATUS_UNSUPPORTED_ABI`.
- **Directory version** identifies directory interpretation. Incompatible values return `ATHENA_STATUS_UNSUPPORTED_FORMAT`.

Current tests also cover wrong header size, unknown optional/required features, and the read count at each early rejection.

## Loading contract

A valid non-empty self-contained package loads with exactly two sequential read callbacks:

1. The fixed 64-byte header.
2. The complete payload into the final caller-owned aligned buffer.

The returned package exposes direct section/document/resource views. There are no temporary payload copies, pointer fixups, hidden allocations, or recursive traversals. Invalid headers stop before the payload read. Short reads return `ATHENA_STATUS_IO_ERROR` with the actual read count.

An empty valid payload may complete with only the header read. External and streamed resources have separate callback contracts and do not count against the self-contained two reads.

## Resource storage and I/O

Resource records support metadata-only, embedded, external-baked, and external-runtime modes.

- Embedded resources are returned as direct views into source payload.
- External-baked resources use a deterministic `<output>.resources` sidecar with a 16-byte `ATHR` header and absolute offsets.
- External-runtime resources use normalized logical paths and an optional manifest `size=<N>` byte range. The file is not required on the bake machine.

External reads use `athena_resource_read` on the caller's I/O thread, with identity/path/range validation and short-read detection. The library does not perform blocking file I/O on the render thread. External-baked and runtime callbacks are instrumented separately from package reads.

## Runtime source compilation

Feature bit **33** identifies the optional from-memory source compiler. It produces this same format from caller-provided HTML/CSS bytes; existing section IDs, strides, version fields, and two-read loading are unchanged. Independent caller-owned sessions support shared multi-document resources, external-baked/runtime policies, and ATCH streaming. See [`from-memory.md`](from-memory.md) for descriptors, ownership, runtime switches, and the current source-subset limits.

## Offline migration policy

Runtime migration between incompatible major formats is intentionally unsupported. Use an offline converter or rebake from original sources:

1. Reject the incompatible major during validation and preserve the original inputs.
2. Run the converter or the new `athena_bake` with explicitly selected source profiles and resource modes.
3. Generate new golden files for the new major and review their size, content ID, header versions, and structural metadata.
4. Run compatibility and rendering tests before replacing the previous golden.

A future minor can add optional records without changing existing readers. A required layout change, changed numeric ID, changed stride, or changed meaning of existing flags requires a major version. A rollback from a newer major to an older major also requires offline conversion.

The current MINOR 1 directory uses `reserved[0]` for directory bytes and keeps `reserved[1]` zero. Later minor versions must preserve that convention.

## Compatibility fixtures and checks

`tests/cases/000031_compatibility/golden/manifest.txt` records the expected size, FNV-1a content ID, source manifest, and format versions. `tools/check_manifests.py` validates these fields without modifying the golden. The semantic fixture `tests/cases/000034_semantic_image/golden/semantic-v1.athb` is independently pinned at 2,624 bytes and FNV-1a `0x9AD323B7`; its two-document structure is specified in [`semantic-image.md`](semantic-image.md). The basic layout fixture `tests/cases/000038_layout_image/golden/layout-v1.athb` is pinned at 4,928 bytes and FNV-1a `0xC45F0AC3`; the validator also checks its profile, section strides, and box/text/glyph counts. The paint fixture `tests/cases/000040_paint_frame/golden/paint-v1.athb` is pinned at 5,504 bytes and FNV-1a `0x79B5E5E0`, including command/batch/clip counts and nested-clip checks.

The suite is split by behavior:

- `000031_compatibility`: golden loading and version matrix.
- `000032_unknown_sections`: unknown optional/required sections and features on C++11/C++20.
- `000033_golden_rebuild`: two independent real CLI rebuilds must equal the committed golden.

Useful commands:

```sh
python3 tools/check_manifests.py
ctest --test-dir build/<toolchain> -C Debug \
  -R 'athena_(compatibility|unknown_sections|golden_rebuild)' --output-on-failure
```

The golden is changed only for an intentional format or source change, followed by a new compatibility review and a documented migration entry in `HISTORY.md`.
