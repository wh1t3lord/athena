# HTML 5.0 media source and resource behavior

## Scope and switches

Stage 4.6.2.4 implements a bounded metadata/resource slice of [W3C HTML 5.0 media elements](https://www.w3.org/TR/2014/REC-html5-20141028/#media-elements). `ATHENA_MEDIA_ENABLED` defaults to `1`; defining it as `0` physically removes media open/read/play implementation and makes those calls return `ATHENA_STATUS_NOT_COMPILED`. `ATHENA_FEATURE_HTML_5_0_MEDIA` has stable ID 44. The baker enables its optional package bit with `html5-media` for HTML profile 7; `athena_config_set_feature` independently controls the runtime bit.

The existing 64-byte binary header, section layouts, source records, resource records, and ABI are unchanged. Feature 44 is an append-only optional feature bit. Packages without it remain readable and return `ATHENA_STATUS_PROFILE_MISMATCH` from `athena_media_open`.

This stage does not claim media playback, AV1/container decoding, a complete `HTMLMediaElement` state machine, canvas integration, navigation, scripting, or browser network-state parity. `athena_media_play` returns `ATHENA_STATUS_UNSUPPORTED_FEATURE`; dav1d and actual playback belong to their planned stages.

## C99 API and ownership

`athena_media_open(image, config, media_node, session)` validates the semantic image, configuration, HTML5 profile, optional package feature, and media element. It fills a 16-byte version-1 `athena_media_session_t`:

- 16-bit node and resource indices;
- 8-bit kind, state, and flags;
- 32-bit position within the selected resource;
- versioned structure size/version for explicit compatibility checks.

Kinds are `VIDEO` and `AUDIO`. Initial states are `READY` for embedded resources and `EXTERNAL` for external-baked/runtime resources. All current sessions carry `METADATA_ONLY`. End-of-data changes the state to `ENDED`; `athena_media_cancel` changes it to `CANCELLED` and resets the position.

`athena_media_read(package, session, destination, bytes, callback, user_data, done)` reads at most the requested count. Embedded resources use direct views and `memcpy`. External resources invoke the caller's existing `athena_resource_read_callback_t` on the caller's I/O thread. No hidden thread, allocation, cache, or network operation is introduced. A short callback read returns `ATHENA_STATUS_IO_ERROR` without advancing the session. A read after `ENDED` succeeds with zero bytes; a read after cancellation is invalid.

The caller owns all package/session/output memory and the callback context. Resource paths are borrowed normalized UTF-8 views. The package must outlive media operations.

## Source selection

The implementation visits only direct `SOURCE` children in document order. It trims HTML whitespace around the `type` value, compares the part before `;` ASCII-case-insensitively, and accepts the bounded metadata allowlist `video/av1`, `audio/av1`, `video/mp4`, and `audio/mp4`. An absent/empty type is eligible. This allowlist is an Athena metadata filter, not a general browser `canPlayType` claim.

A candidate with an empty `src`, unsupported type, or unknown package resource is skipped. The first matching resource wins. Child sources take precedence over the element's own `src`; the latter is considered only when no `SOURCE` child exists. If no resource can be selected, open returns `UNSUPPORTED_FEATURE`. A new session initializes the resource sentinel to `ATHENA_INVALID_ID16`, preventing accidental selection of resource zero for direct-source and empty-candidate paths.

The executable fixture uses `video/mp4` candidates and `application/x-athena-unsupported` for fallback. Actual Brave comparison covers four available URLs. A fifth element with only a missing resource retains `missing.av1` as Chromium `currentSrc`; Athena reports `UNSUPPORTED_FEATURE`. That error-handling difference is recorded rather than converted into a fabricated loading state.

## Resource modes and bounded I/O

- **Embedded:** bytes reside in the package sources section. The selected state is `READY`; reads require no callback.
- **External-baked:** `<output>.resources` starts with a 16-byte `ATHR` header. `data_offset` is absolute within this sidecar, including the header. The callback receives that absolute offset.
- **External-runtime:** the manifest supplies a normalized logical path and optional `size=<N>`. Bytes are not embedded and content ID zero is valid. Reads are limited to the declared range; omitted size means a zero-length declared range in the existing resource contract.
- **Dependencies:** existing source-to-target records retain `USES`, `PREFETCH`, or both. `athena_resource_dependencies` queries the outgoing range of the source resource.

Package loading itself remains one header read plus one aligned payload read. External resource reads are separate explicit operations and do not count as package reads. No source parsing, DOM building, pointer fixup, or media graph construction occurs during package loading.

## Reproducible evidence

Case [`001177_html50_media`](../tests/cases/001177_html50_media/README.md) pins a 3,456-byte package, FNV-1a `0xA7E58B95`, with 25 sections, one document, five sources, and two sequential reads. Its 27-byte sidecar contains one external-baked fixture. Repeated, reordered-manifest, and CRLF builds are byte-identical.

**Brave Browser 159.1.101.68 (Chromium 159)**, 640×480, DPR 1, supplies actual `currentSrc`, `networkState`, `readyState`, `error.code`, and canonical DOM metadata. Four available selected URLs match, canonical DOM has zero differences, and the missing-resource case is one explicit delta. The `.av1` files contain short metadata signatures; zero decode or playback parity is inferred from their browser error states.

C99, C++11, C++20, disabled, and deterministic-bake targets exercise the implementation. `tools/html50_media_evidence.py --check` reproduces the package/browser evidence and manifest; `tools/check_manifests.py` verifies identities, input hashes, DOM parity, documented scope, and native runner registration.
