# 001177 — HTML 5.0 media source and resource behavior

## What is tested

This case exercises optional feature ID 44 through `athena_media_open`, `athena_media_read`, `athena_media_cancel`, and `athena_media_play`. It covers ordered `SOURCE` fallback, an unknown MIME type, direct `src`, embedded bytes, an external-baked sidecar, and a declared-size external-runtime resource. The session is 16 bytes with version 1 and uses a 16-bit resource index plus a 32-bit byte position.

The binary package contains one HTML document, one CSS source, and three resource sources. Loading requires exactly two sequential package reads. Resource dependencies preserve `USES|PREFETCH`; runtime and physical feature removal, ordinary-package rejection, invalid nodes, end/cancel transitions, and failed-read position preservation are checked.

The normative reference is [W3C HTML 5.0 media elements](https://www.w3.org/TR/2014/REC-html5-20141028/#media-elements). The browser oracle is **Brave Browser 159.1.101.68 (Chromium 159)** at 640×480 and DPR 1. Four available selected URLs match Athena. Canonical DOM has zero differences. The fifth element has only a missing resource: Athena returns `UNSUPPORTED_FEATURE`, while Chromium retains `missing.av1` as `currentSrc` with `networkState=3` and `readyState=0`. This is one recorded error-handling delta and zero unexpected differences.

## Inputs

- [`media.html`](input/media.html) contains three video elements with child sources, direct video/audio sources, and an unavailable-only candidate list.
- [`media.athbake`](input/media.athbake) selects HTML 5.0/CSS3, feature 44, resource modes, `size=8` for runtime audio, and a prefetch dependency.
- [`movie.av1`](input/movie.av1) is the 8-byte embedded metadata fixture `AV1MOVIE`.
- [`fallback.av1`](input/fallback.av1) is the 11-byte external-baked fixture `AV1FALLBACK`.
- [`audio.av1`](input/audio.av1) is the 8-byte external-runtime fixture `AV1AUDIO`.
- [`browser-media.json`](golden/browser-media.json) records actual Brave URLs and media state.
- [`dom-summary.json`](golden/dom-summary.json) records one canonical DOM comparison with zero differences.

The files with an `.av1` suffix are metadata fixtures, not decodable AV1 streams. The case tests source/resource behavior, not codec playback. The package is **3,456 bytes**, FNV-1a **`0x7417E263`**, with 25 sections, one document, five sources, and two sequential reads. The sidecar is 27 bytes: a 16-byte `ATHR` header followed by `AV1FALLBACK`.

## Expected behavior

| Element | Selected resource | Kind | Initial Athena state |
| --- | --- | --- | --- |
| `video` | `movie.av1` | video | `READY` |
| `video_fallback` | `fallback.av1` | video | `EXTERNAL` |
| `video_src` | `movie.av1` | video | `READY` |
| `audio` | `audio.av1` | audio | `EXTERNAL` |
| `empty` | none | video | `UNSUPPORTED_FEATURE` |

Embedded reads use direct source views and no callback. External-baked reads use absolute offsets into `media-v1.athb.resources`; external-runtime reads use the logical path and declared byte range. Reads clamp to the remaining resource size, set `ENDED` at the declared end, and leave the position unchanged after a short read. Cancellation resets the position and rejects subsequent reads. `athena_media_play` returns `UNSUPPORTED_FEATURE` until the separate decoder stage.

A newly initialized session uses `ATHENA_INVALID_ID16` internally, so resource zero is selected only by a real match. An ordinary HTML5 package without feature 44 returns `PROFILE_MISMATCH`; runtime disable returns `UNSUPPORTED_FEATURE`; physical removal returns `NOT_COMPILED`.

## Pass criteria

- C99, C++11, and C++20 consumers check all selections, reads, dependency flags, state transitions, invalid inputs, and two-read loading.
- The disabled consumer loads the same package through the two-read API and verifies physical feature removal with matching definitions in both translation units.
- Repeated, reversed-manifest, and CRLF builds are byte-identical, including the resource sidecar.
- `tools/html50_media_evidence.py --smoke <consumer>` reruns the consumer and regenerates the JSON/manifest. `--check` must report zero changed files.
- `tools/html50_dom.py` reports one document with zero differences. Four browser URLs match and the sole missing-resource delta remains explicit.
- Registry and manifest guards pass.

## Run

From the repository root with a configured `build/dev-zoom`:

```sh
cmake --build build/dev-zoom --config Debug \
  --target athena_bake athena_html50_media_smoke \
  athena_html50_media_cpp11_smoke athena_html50_media_cpp20_smoke \
  athena_html50_media_disabled_smoke athena_html50_media_bake_smoke

build/dev-zoom/Debug/athena_bake.exe \
  --manifest tests/cases/001177_html50_media/input/media.athbake \
  --output build/html50-media-work/media.athb \
  --paint --viewport 640x480 --font-size 16

ctest --test-dir build/dev-zoom -C Debug --output-on-failure \
  -R "athena_html50_media_(smoke|cpp11_smoke|cpp20_smoke|disabled_smoke|bake_smoke)$"

py -3 tools/html50_media_evidence.py \
  --smoke build/dev-zoom/Debug/athena_html50_media_smoke.exe
py -3 tools/html50_media_evidence.py --check
py -3 tools/html50_dom.py \
  --pair tests/cases/001177_html50_media/golden/browser-media.json:tests/cases/001177_html50_media/golden/media-v1.athb
py -3 tools/generate_feature_registry.py --check
py -3 tools/check_manifests.py
```

Use equivalent paths without `.exe` on non-Windows hosts. Refresh browser metadata with `tools/capture_brave.py --dom --media`, then regenerate the DOM summary and evidence. Playback, AV1 decoding, browser network-state mapping, canvas, and navigation remain separate stages.
