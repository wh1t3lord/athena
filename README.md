<div align="center">

# ATHENA

**Single-header UI infrastructure for linear data, constrained memory, and offline rendering.**

C99 API · C++11 implementation · C++20 integration · no external dependencies in core

[![CI](https://github.com/wh1t3lord/athena/actions/workflows/ci.yml/badge.svg)](https://github.com/wh1t3lord/athena/actions/workflows/ci.yml)
![C99](https://img.shields.io/badge/C-99-00599C?logo=c&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-11%20%2F%2020-00599C?logo=cplusplus&logoColor=white)
![MSVC](https://img.shields.io/badge/MSVC-2013--2026-68217A?logo=visualstudio&logoColor=white)
![WSL](https://img.shields.io/badge/WSL-GCC%20%7C%20Clang-F05032?logo=linux&logoColor=white)
[![License](https://img.shields.io/badge/license-Apache%202.0-3DA639)](LICENSE)

</div>

---

## Overview

Athena is designed as a data-oriented UI library: linear DOM, layout, and paint structures, compact indices, bounded memory pools, precomputed binary packages, and batching for multiple graphics backends.

**Infrastructure, memory/streaming, binary packages, the 44-element HTML 1.0 draft profile, RFC 1866 HTML 2.0 forms/document structure, the 70-element HTML 3.2 table/legacy presentation profile, HTML 4.01 Strict/Transitional/Frameset profiles with table sections, XHTML 1.0/1.1 XML profiles with Ruby, HTML 5.0 tokenization/tree construction with canonical Brave DOM parity, initial HTML 5.0 form data sets, advanced value sanitization, basic constraint validation, bounded pattern validation, activated form submission, caller-owned form snapshots, HTML5 control layout/paint, media source/resource streaming with real Brave comparison, and upstream html5lib token differential, semantic images, deterministic basic layout, precomputed display lists, per-session document zoom with 19 precomputed variants, portable RGBA8 rendering, a basic D3D11 offscreen path, and zero-difference Brave rect/clip/zoom comparisons are implemented.** Athena provides deterministic C99 package writing, a C++20 `athena_bake` CLI, multi-document resources, offline HTML/CSS semantic tables, bounded external chunks, validated precomputed boxes/text/glyph records, and reference/D3D11 pixel parity. A C99 from-memory compiler turns the supported HTML/CSS source subset into the same binary package, including shared multi-document resources and bounded streamed strings.

> Remaining HTML profiles, full CSS conformance, general image decoding, font shaping, broader browser comparisons, and additional graphics backends belong to later stages in [`TASKS.md`](TASKS.md). The supported grammars and rendering limits are specified in [`docs/html-1.0.md`](docs/html-1.0.md), [`docs/html-2.0.md`](docs/html-2.0.md), [`docs/html-3.2.md`](docs/html-3.2.md), [`docs/html-4.01.md`](docs/html-4.01.md), [`docs/xhtml.md`](docs/xhtml.md), [`docs/html-5.0.md`](docs/html-5.0.md), [`docs/html-5.0-forms.md`](docs/html-5.0-forms.md), [`docs/html-5.0-input-values.md`](docs/html-5.0-input-values.md), [`docs/html-5.0-constraints.md`](docs/html-5.0-constraints.md), [`docs/html-5.0-pattern.md`](docs/html-5.0-pattern.md), [`docs/html-5.0-activated-forms.md`](docs/html-5.0-activated-forms.md), [`docs/html-5.0-form-snapshots.md`](docs/html-5.0-form-snapshots.md), [`docs/html-5.0-controls.md`](docs/html-5.0-controls.md), [`docs/html-5.0-media.md`](docs/html-5.0-media.md), [`docs/html-5.0-tokenizer.md`](docs/html-5.0-tokenizer.md), [`docs/html-5.0-adoption.md`](docs/html-5.0-adoption.md), [`docs/pmr-string.md`](docs/pmr-string.md), [`docs/semantic-image.md`](docs/semantic-image.md), [`docs/layout-image.md`](docs/layout-image.md), [`docs/reference-renderer.md`](docs/reference-renderer.md), and [`docs/browser-comparison.md`](docs/browser-comparison.md).

### What works today

| Area | Current implementation |
| --- | --- |
| Single header | `athena.h`, `ATHENA_IMPLEMENTATION`, no `athena.cpp` |
| Memory and containers | Fixed/monotonic/pool resources, 16-bit vectors, aligned inline storage, spans, stable chunks, opt-in counters, offset allocation, adaptive policy, bounded CPU streaming, a GPU fence-lifecycle model, and VS2013 PMR string with SSO and contiguous 32-bit storage |
| Languages | C99 declarations, C++11 implementation, C++20 consumers |
| Unicode | UTF-8 views and validation, `char8_t`, `std::u8string` |
| Binary contract | 64-byte header, 24-byte section records, deterministic caller-memory writing, source/document/resource manifests, two-read loading, and direct views |
| Offline baker | C++20 `athena_bake`, multiple documents, shared sources, embedded/external resource modes, dependency graphs, and debug source maps |
| From-memory compiler | C99 source descriptors, deterministic multi-document packages, independent caller-owned sessions, external resource policies, and streamed large strings |
| Compatibility | Pinned golden package, version matrix, unknown-section handling, and documented offline migration |
| HTML 1.0 profile | All 44 draft elements, DTD attributes/content models, Latin-1, old-style documents, explicit navigation, intrinsic RGBA4/BMP images, and spec-derived RGBA8 evidence |
| HTML 2.0 profile | RFC 1866 document structure, FORM initial state, bounded GET/POST encoding, DTD/DOCTYPE variants, control layout, and two spec-derived RGBA8 evidence packages |
| HTML 3.2 profile | All 70 inventory elements, DTD/entities, table spans and alignment, nested grids, legacy presentation, and spec-derived RGBA8 evidence |
| HTML 4.01 profile | 77 Strict elements, Transitional and Frameset modes, required attributes, implied `TBODY`, ordered row groups, span validation, and three spec-derived RGBA8 evidence packages |
| XHTML profiles | XHTML 1.0 Strict/Transitional/Frameset and XHTML 1.1 with Ruby, strict XML well-formedness, namespaces, CDATA, direct table rows, `xml:lang`, and four spec-derived RGBA8 evidence packages |
| HTML 5.0 parser/tree | All 101 inventory elements, streaming tokenization, implied DOM, raw text/RCDATA/PLAINTEXT, foster parenting, active formatting, four RGBA8 packages, and canonical Brave DOM parity |
| HTML 5.0 initial forms | Bounded caller-output GET/POST data sets, binary form-owner lookup, initial choices/options, empty file, `dirname`, and real Brave GET comparison |
| HTML 5.0 advanced values | Date/time grammar, number validation, exact scaled-decimal range rounding, color normalization, HTML5.0 type fallback, and 41-field browser evidence |
| HTML 5.0 basic constraints | C99 validity/control bit flags, required/email/URL/number/date/time behavior, bounded form invalid iteration, and 38-state Brave parity |
| HTML 5.0 pattern constraints | Bounded allocation-free Thompson NFA, groups/alternation/quantifiers/escapes, multiple email tokens, 39-state Brave parity, and explicit unsupported constructs |
| HTML 5.0 activated forms | Versioned submitter descriptor, button/image coordinates, form overrides, Windows-1252/NCR, and nine real Brave GET/POST comparisons |
| HTML 5.0 form snapshots | Sorted caller-owned value/checked/selected overrides, binary lookup, validation, and three real Brave submissions |
| HTML 5.0 control rendering | Optional feature 43, control boxes/glyphs, absolute geometry, embedded images, 11 matching DOMRect/state records, and reference/D3D11 byte parity |
| HTML 5.0 media resources | Optional feature 44, ordered source selection, embedded/sidecar/runtime reads, four matching Brave URLs, and one documented missing-resource delta |
| HTML 5.0 tokenizer corpus | Pinned html5lib test1/test2 with 114 exact token comparisons, UTF-8 stdin, DOCTYPE/comments/references, and one explicit literal-NUL limitation |
| HTML 5.0 extended adoption agency | 20 exact WPT DOM/preorder comparisons, clone chains, foster parenting, formatting markers, repeated `a`/`nobr`, and two explicit exclusions |
| HTML 5.0 fragment contexts | 105 exact WPT document/preorder comparisons across 17 contexts, 23 Brave `innerHTML` comparisons, synthetic context removal, raw-text modes, and explicit SVG exclusion |
| HTML 5.1 temporal inputs | Optional feature 45, month/week/datetime-local sanitization, scalar min/max/fractional step constraints, and 38 exact Brave comparisons |
| HTML 5.2 delta behavior | Optional feature 46, open/closed dialog visibility, removed keygen form behavior, and exact Brave DOM/rect/GET evidence |
| HTML 5.3 delta behavior | Optional feature 47, removed object/applet, bounded IDNA domain conversion, international email validity, and exact UTF-8 Brave comparisons |
| Live DOM mutations | Feature 48, bounded caller arena, generation handles, mutable forms/constraints, dynamic tables, dirty ranges, events, and 11 Brave records |
| Semantic image | Linear preorder DOM, interned UTF-8 strings, CSS source tables, and binary lookup without runtime DOM construction |
| Shared strings | Stable interned IDs, full-byte collision handling, deduplication, bounded char buffers, huge streamed strings, explicit leases, and fixed memory ceilings |
| Semantic streaming | Bounded external chunks, fixed-slot residency, LRU, read-ahead, range reads, and generation-safe cancellation |
| Basic layout | Deterministic block/inline boxes, bounded cascade, inherited colors/font sizes, UTF-8 wrapping, and allocation-free validated lookup |
| Display list | Ordered rect/text/image commands, maximal consecutive pipeline/atlas/clip batches, nested clips, and direct glyph/resource views |
| Reference rendering | Caller-owned RGBA8 offscreen output/readback, 5×7 glyph lookup, raw 1×1 RGBA images, alpha blending, and rectangular clips |
| D3D11 rendering | Real C99/C++20 WARP pipeline, native offscreen textures, precompiled embedded shaders, and exact reference pixel parity |
| Browser comparison | Actual Brave DevTools capture, decoded RGB/RGBA comparison, versioned metadata, and zero-difference rect/clip golden |
| Visual Studio | Ready-to-open solutions for VS2013–VS2026 and offline regeneration |
| Applications | `athena_conformance`, `athena_stress`, `athena_profiler` |
| Tests | 1,243 numbered cases with dedicated README files and 1,456 tests in the local VS2026 CTest run |
| Feature registry | 1,094 feature cases with 2,205 baseline mappings, input hashes, explicit per-profile statuses, shared evidence, and a bounded C99 runner |
| Standards inventory | HTML/XHTML, 66 CSS records, 36/36 Level 3 modules, RML/RCSS |
| CI | Windows, Linux, macOS; Debug/Release; hosted and legacy workflows |

## Quick start

### 1. Add the implementation

In exactly one `.cpp` file:

```cpp
#define ATHENA_IMPLEMENTATION
#include "athena.h"
```

In every other file:

```cpp
#include "athena.h"
```

The core does not require FreeType, Boost, ANTLR, or any other package.

### Feature defaults and opt-out

All `ATHENA_..._ENABLED` feature macros default to **1**. No feature-enable definitions are needed for a normal integration. To remove a feature's physical code, define it to `0` consistently in the implementation and consumer translation units:

```cpp
#define ATHENA_STRING_ENABLED 0
#define ATHENA_BACKEND_D3D11_ENABLED 0
#define ATHENA_IMPLEMENTATION
#include "athena.h"
```

`athena_config_create()` enables every feature compiled into the implementation. Call `athena_config_set_feature(&config, ATHENA_FEATURE_..., 0)` for a runtime opt-out. Operation-specific flags for file output, streaming, and backend execution still select those actions independently.

For an explicit minimal build, `ATHENA_FEATURES_DEFAULT=0` opts out of all defaults at once; individual features can then be enabled with `=1`. Tests cover the normal default-on integration, targeted disabled features, and this explicit minimal profile. External SDKs and oracle tools are never downloaded by including the header.

### 2. Use the C99 API

```c
#include "athena.h"

#include <stdio.h>

int main(void)
{
    const athena_version_t version = athena_get_version();
    printf("Athena %u.%u.%u\n",
           (unsigned)version.major,
           (unsigned)version.minor,
           (unsigned)version.patch);
    return 0;
}
```

A C99 consumer can link against the implementation compiled as C++11.

### 3. Use C++20 and `char8_t`

```cpp
#include "athena.h"

#include <string>

int main()
{
    const std::u8string text = u8"Hello, Athena \U0001F600";
    const athena_text_view_t view = athena::make_text_view(
        text.data(), static_cast<uint32_t>(text.size()));

    return athena_text_view_is_valid_utf8(view) ? 0 : 1;
}
```

The C ABI carries only UTF-8 bytes and an explicit size. `char8_t` and STL types stay outside the ABI. For C99 and MSVC v120, non-ASCII data is passed through UTF-8 byte arrays or resources.

### PMR string

`ATHENA_STRING_ENABLED` and `ATHENA_REALLOCATION_ENABLED` are enabled by default; define either to `0` to remove that support. Inline strings up to 15 bytes need no resource; larger contiguous strings use an explicit resource and runtime growth opt-in.

```cpp
athena::system_memory_resource memory;
athena::pmr::string text(&memory);
text.enable_growth(1u);
if (text.assign("a short inline value") == ATHENA_STATUS_SUCCESS &&
    text.append(" with contiguous growth") == ATHENA_STATUS_SUCCESS)
{
    const athena_text_view_t view = text.view();
    (void)view;
}
```

`athena_status_t` reports failures without exceptions. The caller keeps the resource alive for the string and all views. See [`docs/pmr-string.md`](docs/pmr-string.md) for the API and ownership rules.

### Streaming JSON

JSON SAX, bounded DOM/value, and streaming serialization are enabled by default. `athena::json::stream_parser` accepts arbitrary input chunks and uses an explicit caller resource for DOM storage; `athena::json::serializer` supports output reads as small as one byte and exact shortest round-trip scientific doubles. See [`docs/json.md`](docs/json.md) for ownership, precise-number behavior, `write`/`finish`/`release`, duplicate keys, runtime opt-out, the conditional external Boost adapter, and the pinned Boost differential harness. Default core needs no Boost headers; explicit external integrations include `boost/json/stream_parser.hpp` before `athena.h` and `boost/json/src.hpp` once in the implementation translation unit.

### Optional offset allocator

`ATHENA_OFFSET_ALLOCATOR_ENABLED` is enabled by default and can be set to `0` consistently in the implementation and consumers to remove it. The allocator owns only its metadata, allocated once from the selected resource; the addressed byte range can belong to a CPU buffer, GPU heap, or another owner.

```cpp
athena::system_memory_resource memory;
athena::offset_allocator offsets(memory);
if (offsets.init(4096u, 64u) == ATHENA_STATUS_SUCCESS)
{
    athena::offset_allocation range;
    if (offsets.allocate(256u, range) == ATHENA_STATUS_SUCCESS)
    {
        offsets.free(range);
    }
    offsets.release();
}
```

Regular bin lookup is O(1). Fragmented sizes use a metadata-bounded fitting-bin fallback with an explicit size check, avoiding undersized allocations.

### Adaptive streaming policy

The C99 policy is caller-owned and allocation-free. It tracks occupancy through `frame` calls and returns resident, growth, stream, or rejection decisions without growing a pool behind the caller's back.

```c
athena_streaming_config_t config = athena_streaming_config_create();
athena_streaming_policy_t policy;
athena_stream_decision_t decision;
athena_streaming_policy_init(&policy, &config, ATHENA_STREAM_DOMAIN_CPU);
athena_streaming_policy_set_runtime(&policy, ATHENA_STREAM_RUNTIME_CPU);
athena_streaming_policy_frame(&policy, 48u, 16u);
athena_streaming_policy_admit(&policy, 256u,
    ATHENA_STREAM_HINT_SEQUENTIAL, &decision);
```

`ATHENA_STREAMING_POLICY_ENABLED` and the CPU/GPU streaming macros are enabled by default. Runtime streaming remains independently opt-in.

### Deterministic offline baker

Create a manifest with logical paths relative to the manifest file:

```text
html-profile html5.3
css-profile css3
source html index.html
source css styles/site.css
```

Build a release package, a debug package with source maps, or a package with independently enabled runtime sources:

```sh
athena_bake --manifest site.athbake --output site.athb
athena_bake --manifest site.athbake --output site-debug.athb --debug-source-maps
athena_bake --manifest site.athbake --output site-runtime.athb --runtime-sources
athena_bake --manifest site.athbake --output site-semantic.athb --semantic
athena_bake --manifest site.athbake --output site-stream.athb --semantic-stream --chunk-bytes 256
athena_bake --manifest site.athbake --output site-layout.athb --layout --viewport 640x480 --font-size 16
athena_bake --manifest site.athbake --output site-paint.athb --paint
athena_bake --manifest site.athbake --output site-zoom.athb --paint --zoom 25,50,75,100,125,150,200,300,400,500
```

Repeated inputs produce byte-identical files. Source paths are normalized to relative UTF-8 with `/`; absolute paths, parent traversal, duplicates, and missing inputs are rejected before output is created. The package contains a deterministic source manifest and FNV-1a content IDs. Debug maps are optional sections and do not affect release packages.

Multiple documents share global source records and string/payload pools. Use explicit scopes and directed references:

```text
default-document home
document home
source html index.html
source css shared/site.css
reference admin
document admin
source html admin.html
source css shared/site.css
reference home
```

The shared stylesheet has one global source record and one debug payload/map, referenced by both document manifests. Document and source declaration order does not affect output. `athena_package_document_find` performs binary ID lookup, `athena_package_document_sources` returns bounded direct mapping views, and `athena_package_document_navigate` resolves source/target document IDs.

Resource storage is selected independently per source. External-baked inputs are packaged into a deterministic `<output>.resources` sidecar; external-runtime inputs may be absent during baking and declare their readable size:

```text
source resource embedded font.bin
source resource external-baked packed.bin
source resource external-runtime runtime/missing.bin size=5
depends site.css packed.bin prefetch
```

Embedded resources are returned as direct views by `athena_resource_data`. External resources use `athena_resource_read` on the caller's I/O thread with validated offsets and short-read detection. `athena_resource_find` and `athena_resource_find_content` provide binary index/content lookup, while `athena_resource_dependencies` returns bounded graph edges. Cycles, missing dependencies, and conflicting modes are rejected before output.

The reusable C99 API exposes `athena_bake_measure` and `athena_bake_write` for canonical caller-memory serialization. The baker is compiled by default; enable `ATHENA_BAKE_RUNTIME_WRITE` in the bake configuration and provide sections sorted by unique ID. The writer performs no allocation; generated packages load through the two-read API.

With the default-on `ATHENA_SOURCE_COMPILE_ENABLED`, raw HTML/CSS byte arrays can be compiled directly into the same binary package. Independent caller-owned sessions support canonical multi-document output, shared sources, resource sidecars, runtime growth callbacks, and streamed large strings. See [`docs/from-memory.md`](docs/from-memory.md) for the C99 descriptors, ownership, feature switches, and exact source-subset limits.

With the default-on `ATHENA_SEMANTIC_ENABLED`, `athena_semantic_open` validates a baked semantic image once. C99 callers can then use binary string/ID/CSS lookup and constant-time subtree, selector-part, and declaration views. `athena_bake --semantic` controls generation independently of compilation; omitting it preserves the original package bytes. [`docs/shared-strings.md`](docs/shared-strings.md) documents stable IDs, collision-safe full-byte lookup, huge streamed strings, explicit leases, and fixed session memory.

With the default-on `ATHENA_HTML10_ENABLED`, the offline baker accepts the June 1993 HTML 1.0 draft through `html-profile html1.0`. The profile covers its 44 elements, DTD content and attributes, old-style documents, ISO Latin-1 decoding, explicit document navigation, and bounded RGBA4/BMP images. Case `001157_html10_draft` pins the source, binary, and actual 640×480 RGBA8 output; [`docs/html-1.0.md`](docs/html-1.0.md) specifies behavior and limits.

With the default-on `ATHENA_HTML20_ENABLED`, the offline baker accepts RFC 1866 through `html-profile html2.0`. The profile handles document structure, FORM initial state, bounded GET/POST urlencoding, exact DTD variants, Latin-1, control layout, and reference rendering. Case `001160_html20_forms` pins two packages and their actual 640×480 RGBA8 output; [`docs/html-2.0.md`](docs/html-2.0.md) specifies the C99 request API, behavior, and limits.

With the default-on `ATHENA_HTML32_ENABLED`, the offline baker accepts the W3C HTML 3.2 profile through `html-profile html3.2`. The profile covers 70 inventory elements, DTD/entities, table spans, nested table geometry, alignment, legacy fonts/colors, and inherited FORM encoding. Case `001161_html32_tables` pins the package and actual 640×480 RGBA8 output; [`docs/html-3.2.md`](docs/html-3.2.md) specifies the grid algorithm and limits.

With the default-on `ATHENA_HTML401_ENABLED`, the offline baker accepts HTML 4.01 through `html-profile html4.01`. Exact public identifiers select Strict, Transitional, or Frameset behavior. The profile covers the 77-element Strict inventory, legacy additions, required attributes, implied `TBODY`, ordered row groups, bounded spans, disabled form options, and `NOFRAMES` fallback. Case `001162_html401_profiles` pins three packages and their actual 640×480 RGBA8 output; [`docs/html-4.01.md`](docs/html-4.01.md) specifies the supported DTD behavior and limits.

With the default-on `ATHENA_XHTML_ENABLED`, the offline baker accepts `xhtml1.0` and `xhtml1.1`. Exact public/system identifiers select XHTML 1.0 Strict, Transitional, or Frameset and XHTML 1.1 with simple/complex Ruby. The iterative XML parser enforces the root namespace, case-sensitive names, required end tags, quoted/full attributes, XML entities and whitespace, CDATA, unique IDs, and Appendix B exclusions. `athena_dom_language` gives `xml:lang` priority; direct table `TR` children do not acquire implied `TBODY`. Case `001168_xhtml_profiles` pins four packages and actual 640×480 RGBA8 output; [`docs/xhtml.md`](docs/xhtml.md) specifies the behavior and limits.

With the default-on `ATHENA_HTML50_ENABLED`, the offline baker accepts `html-profile html5.0`. The streaming tokenizer and bounded tree builder cover all 101 inventory elements, implied structure, optional ends, duplicate attributes, RCDATA/RAWTEXT/PLAINTEXT, direct table sections, foster parenting, and active-formatting reconstruction. Case `001169_html50_parser` pins four packages, actual 640×480 RGBA8 output, and canonical Brave 159.1.101.68 DOM parity with zero differences. [`docs/html-5.0.md`](docs/html-5.0.md) separates this executable stage from extended tokenization, fragment parsing, media playback, full UA style, and corpus work.

The same feature exposes `athena_html50_form_encode` for initial HTML5 form data sets in caller output. It covers binary `form=` ownership, disabled fieldsets and first legends, initial choices/options, empty file state, `dirname`, hidden `_charset_`, and exact GET/POST URL encoding without allocation or network transport. Case `001170_html50_forms` compares initial controls, canonical DOM, and five real Brave GET submissions; the pinned W3C datalist exclusion is distinguished from current Chromium behavior. Advanced value sanitization is covered by `001171_html50_input_values`, including HTML5.0 type fallback, exact range rounding, and documented Chromium deltas. Basic and bounded pattern constraint validation are covered by `001172_html50_constraints` and `001173_html50_pattern`. Activated submitter/image behavior and Windows-1252 encoding are covered by `001174_html50_activated_forms`; caller-owned control snapshots are covered by `001175_html50_form_snapshots`; HTML5 control layout/paint is covered by `001176_html50_controls`; media source/resource streaming is covered by `001177_html50_media`. See [`docs/html-5.0-forms.md`](docs/html-5.0-forms.md), [`docs/html-5.0-input-values.md`](docs/html-5.0-input-values.md), [`docs/html-5.0-pattern.md`](docs/html-5.0-pattern.md), [`docs/html-5.0-activated-forms.md`](docs/html-5.0-activated-forms.md), [`docs/html-5.0-form-snapshots.md`](docs/html-5.0-form-snapshots.md), and [`docs/html-5.0-controls.md`](docs/html-5.0-controls.md).

`athena_html50_form_control_state` and `athena_html50_form_validate` add basic constraint validation with 16-bit validity/control flags and bounded caller arrays. They cover required/radio/select/textarea, barred states, email/URL, numeric/date/time constraints, tree-order invalid lists, size queries, and capacity errors. Case `001172_html50_constraints` matches 38 browser states and 16 invalid controls; [`docs/html-5.0-constraints.md`](docs/html-5.0-constraints.md) records the basic behavior and remaining temporal/mutable work. Case `001173_html50_pattern` adds a bounded Thompson NFA with 39 matching browser states, 15 invalid controls, four explicit unsupported constructs, and a deterministic 9,664-byte package; see [`docs/html-5.0-pattern.md`](docs/html-5.0-pattern.md).

`athena_html50_form_encode_submission` adds a versioned activated-submission descriptor while preserving `athena_html50_form_encode` as the no-submitter wrapper. It supports submit BUTTON/INPUT, named/nameless image coordinates, external owners, formaction/formmethod overrides, and explicit unsupported content types. Bounded UTF-8 runs drive UTF-8 and Windows-1252/`iso-8859-1` output, with numeric character references for unrepresentable codepoints. Case `001174_html50_activated_forms` matches nine real Brave GET/POST submissions with zero differences; see [`docs/html-5.0-activated-forms.md`](docs/html-5.0-activated-forms.md).

`athena_html50_form_encode_snapshot` adds sorted caller-owned value, checkedness, and selectedness overrides through binary lookup. It validates every record before output, retains no pointers, and leaves the immutable document unchanged. Case `001175_html50_form_snapshots` matches three independent Brave submissions and four C99 request records with zero differences; see [`docs/html-5.0-form-snapshots.md`](docs/html-5.0-form-snapshots.md).

Optional feature 43 adds HTML5 control layout/paint with independent compile/runtime switches through `athena_html50_controls_open`. Text/password, choices, select/textarea, buttons, and embedded images produce linear boxes, glyphs, commands, and batches. Case `001176_html50_controls` matches 11 actual DOMRect/state records and produces byte-identical reference/D3D11 output with FNV-1a `0xED077C05`; see [`docs/html-5.0-controls.md`](docs/html-5.0-controls.md).

Optional feature 44 adds 16-byte media source sessions through `athena_media_open` and bounded reads through `athena_media_read`. Ordered source fallback, direct `src`, embedded resources, external-baked sidecars, and declared-size external-runtime files use existing linear resource records and caller I/O. Case `001177_html50_media` matches four available Brave URLs with one explicit missing-resource delta; playback and decoding remain separate stages. See [`docs/html-5.0-media.md`](docs/html-5.0-media.md).

The offline `athena_bake --html5-tokenize` mode exposes the same tokenizer used by the baker for direct upstream differential testing. Case `001178_html50_tokenizer` pins html5lib revision `c5495c539ca8a79c3c5107f5f14010bcff9a35d5` and matches 114 token arrays with zero differences and one explicit literal-NUL limitation. See [`docs/html-5.0-tokenizer.md`](docs/html-5.0-tokenizer.md).

The extended adoption-agency slice rebalances linear DOM records through iterative subtree moves and exact open/active index remapping. Case `001179_html50_adoption` matches 20 supported WPT trees with zero DOM differences and validates physical preorder, parent ranges, sibling links, and subtree ends. It covers the eight-iteration outer loop, Noah's Ark clause, foster parenting, table-cell/marquee markers, repeated paragraphs, and duplicate `a`/`nobr` recovery. SVG foreign content and document fragments remain explicit exclusions. See [`docs/html-5.0-adoption.md`](docs/html-5.0-adoption.md).

Offline `athena_bake --html5-fragment <context>` produces an ordinary semantic package with all fragment children and no synthetic context wrapper. Case `001180_html50_fragments` matches **105 WPT trees across 17 contexts** and **23 Brave `innerHTML` documents** with zero DOM differences, including RCDATA/RAWTEXT/PLAINTEXT, multiline inputs, after-body recovery, and physical preorder, with one explicit SVG exclusion. Case `001185_html50_comments` adds optional feature 49 and DOM section version 2 for after-body comments while preserving version 1 packages; runtime disabling is checked through `athena_semantic_open_config`. See [`docs/html-5.0-fragments.md`](docs/html-5.0-fragments.md) and [`docs/html-5.0-comments.md`](docs/html-5.0-comments.md).

Case `001186_html50_tree` covers **933 inputs** from pinned WPT/html5lib `tests1.dat`, `tests2.dat`, `tests3.dat`, and `tests5.dat` through `tests26.dat`: **765 exact DOM comparisons, 0 pending, and 168 explicit exclusions**. Fourteen exclusions are fragment records, 153 require SVG/MathML namespaces, and one is a documented upstream/Chromium whitespace delta. Every supported package passes physical preorder and repeated deterministic-bake checks. One hundred fifty fixtures match Brave Browser 159.1.101.68 DOM with zero differences, including `nobr`, malformed markup, and nested-button recovery. Full HTML5 is not claimed. Case `001188_html50_entities` covers the complete 2231-name WHATWG inventory, and case `001189_html50_doctype` adds public/system identifiers in optional section 38. See [`docs/html-5.0-tree-construction.md`](docs/html-5.0-tree-construction.md), [`docs/html-5.0-document-nodes.md`](docs/html-5.0-document-nodes.md), [`docs/html-5.0-entities.md`](docs/html-5.0-entities.md), and [`docs/html-5.0-doctype.md`](docs/html-5.0-doctype.md).

Case `001190_css1_font` adds computed CSS1 font records in optional sections 39 version 2, 40 version 1, and 41 version 1 with direct C99 lookup. Seventy values cover longhands, shorthand expansion, Q4 font sizes, used line heights, inherited numeric factors, per-longhand cascade priorities, and layout integration; 63 match Brave exactly and seven profile deltas are documented. Compile and runtime switches are independent. See [`docs/css-1-font.md`](docs/css-1-font.md).

Case `001191_css1_color` adds optional feature 52 and section 42 version 1 with 12-byte RGBA records. Thirty-six foreground/background pairs cover all 16 named colors, hex and `rgb()` forms, clamping, inheritance, and invalid declarations; 35 match Brave and the CSS1 transparent-color rejection is an explicit delta. Nineteen center-pixel samples match the reference renderer and Brave `fromSurface=true` capture. See [`docs/css-1-color.md`](docs/css-1-color.md).

Case `001192_css1_background` adds optional feature 53 and section 43 version 1 for background images and repeats. Eleven exact Brave comparisons cover embedded URLs, none, repeat/repeat-x/repeat-y/no-repeat, and invalid suppression. Natural 1×1 rendering produces 3,154 clipped tile commands in seven draw calls, with 20 matching Athena/Brave origin and center samples. See [`docs/css-1-background.md`](docs/css-1-background.md).

Case `001193_css1_background_position` adds signed Q4 position records, percentage/length/keyword resolution, repeat offset grids, and fixed viewport attachment. Fourteen values match Brave and the `ex` font-metric delta is explicit. The case validates 2,242 tile commands in 14 draw calls and 28 pixel samples. See [`docs/css-1-background-position.md`](docs/css-1-background-position.md).

Case `001194_css1_background_shorthand` adds full shorthand expansion with independent longhand priorities and resource interning. Eight results match Brave exactly, covering reset, `!important`, post-shorthand declarations, color-only values, repeat offsets, and invalid suppression. The package contains 72 commands in eight draw calls, with 14 matching pixel samples. See [`docs/css-1-background-shorthand.md`](docs/css-1-background-shorthand.md).

Case `001195_css1_text_spacing` adds optional feature 54 and section 44 version 1 for CSS1 word and letter spacing. Signed Q4 records drive glyph advances, text-run widths, and paint commands, covering normal/zero, negative values, physical and font-relative units, inheritance, and invalid suppression. Twenty-six computed values and 39 glyph offsets match Brave exactly; the `ex` metric and Q4 `pt` deltas are explicit. Forty-two commands batch into one draw call, with 28 visible-glyph checks and deterministic reference RGBA. See [`docs/css-1-text-spacing.md`](docs/css-1-text-spacing.md).

Case `001196_css1_text_decoration` adds optional feature 55 and section 45 version 1 with underline, overline, line-through, and blink bit flags. Seventeen computed results match Brave, including duplicate/invalid suppression and non-inherited records with inline paint propagation. Sixteen colored line commands and four no-line cases pass 20 exact Brave/Athena pixel assertions; 33 commands produce 26 draw calls. A deterministic 500 ms blink-phase API has no global clock. See [`docs/css-1-text-decoration.md`](docs/css-1-text-decoration.md).

Case `001197_css1_text_transform` adds optional feature 56 and section 46 version 1 for none, capitalize, uppercase, and lowercase. One-to-one ASCII, Latin-1, Greek, and Cyrillic mappings are baked directly into glyph codepoints with no runtime DOM rewriting. Eighteen computed modes and 18 rendered strings match Brave exactly, covering 187 glyphs in 54 commands and one draw call. See [`docs/css-1-text-transform.md`](docs/css-1-text-transform.md).

Case `001198_css1_text_align` adds optional feature 57 and section 47 version 1 for left, center, right, and justify. Line-level layout excludes trailing whitespace, justifies wrapped lines, keeps the final line left, and stores justified advances in the existing Q4 run-width field. Fourteen computed modes and 87 glyph positions match Brave exactly, with 52 commands in one draw call. See [`docs/css-1-text-align.md`](docs/css-1-text-align.md).

Case `001199_css1_text_indent` adds optional feature 58 and section 48 version 1 for signed Q4 first-line indentation. Lengths and percentages inherit correctly, negative values clip safely, center alignment uses the remaining width, and trailing spaces wrap with the following word. Sixteen computed values and 97 glyph positions match Brave exactly; `ex` and Q4 `pt` deltas are documented. The package has 60 commands in one draw call. See [`docs/css-1-text-indent.md`](docs/css-1-text-indent.md).

Case `001200_css1_vertical_align` adds optional feature 59 and section 49 version 1 for every CSS1 keyword, signed lengths, and percentages resolved against the element's own line height. Nested inline offsets compose, line boxes grow in both directions, and `top`/`bottom` are tested with a tall sibling. Twenty-two computed values and 22 relative Y positions match Brave exactly; Q4 `ex`/`pt` and their line-accumulation deltas are documented. The package has 60 commands in one draw call. See [`docs/css-1-vertical-align.md`](docs/css-1-vertical-align.md).

Case `001201_css1_margins` adds optional feature 60 and section 50 version 1 for all four longhands and the shorthand. Signed Q4 values, per-side percentage/auto flags, content-box sizing, inheritance, and positive/negative/mixed sibling collapsing are baked into linear records. One hundred computed components and 101 local-geometry components match Brave exactly; Q4 and inline-font deltas are documented. The package has 29 commands in one draw call. See [`docs/css-1-margins.md`](docs/css-1-margins.md).

Case `001202_css1_padding` adds optional feature 61 and section 51 version 1 for all four longhands and the shorthand. Non-negative Q4 values, containing-width percentages, explicit inheritance, content-box sizing, and inline baseline preservation are covered. Seventy-two computed components and 73 local-geometry components match Brave exactly; Q4 and inline-font deltas are documented. The package has 22 commands in one draw call. See [`docs/css-1-padding.md`](docs/css-1-padding.md).

Case `001203_css1_border_width` adds optional feature 62 and section 52 version 1 for all four longhands and the shorthand. `thin`/`medium`/`thick`, non-negative Q4 lengths, whole-pixel border boxes, current-color rect paint, and inline baseline preservation are covered. Ninety-two computed components and 91 local-geometry components match Brave exactly; all 96 border pixel samples match. The package has 96 commands in four draw calls. See [`docs/css-1-border-width.md`](docs/css-1-border-width.md).

Case `001204_css1_border_color` adds optional feature 63 and section 53 version 1 for all four longhands and the shorthand. Per-side `currentColor` and custom RGBA values are baked without interning components, including named, hex, RGB percentage, inheritance, and transparent borders. All 80 computed colors and 80 side samples match Brave; only inline font geometry differs. The package has 83 commands in four draw calls. See [`docs/css-1-border-color.md`](docs/css-1-border-color.md).

Case `001205_css1_border_style` introduces the append-only feature-extension contract for IDs 64–127 while preserving the original config and binary-header ABI. Optional sections 54 and 55 add extended requirements and eight-byte per-side style records. All 204 computed components match Brave, 345 of 353 fragment-center samples match, and eight short inline/vertical dash samples are documented deltas. All 20 empty-side samples match. The package has 356 commands in four draw calls. See [`docs/css-1-border-style.md`](docs/css-1-border-style.md).

Case `001206_css1_border_shorthand` adds extended feature 65 for the full and four side shorthands without duplicating binary records. Width, style, and color reset correctly, arbitrary component order, twelve per-side priorities, `!important`, inheritance, and final `currentColor` are covered. All 228 style/color components and 85 nonzero used widths match Brave. The package has 607 commands in four draw calls; 388 of 604 fragment samples match, 216 raster deltas are itemized, and all 31 empty-side samples match. See [`docs/css-1-border-shorthand.md`](docs/css-1-border-shorthand.md).

Case `001207_css1_display` adds extended feature 66 and section 56 with four-byte computed display records. Block, inline, list-item, and none are covered, including hidden-descendant records without boxes, UL bullet markers, and OL decimal markers with exact owner/codepoint validation. All 25 computed display values and 43 normal glyph-Y checks match; geometry has three documented deltas. The package has 19 commands in one draw call. See [`docs/css-1-display.md`](docs/css-1-display.md).

Case `001208_css1_float_clear` adds extended feature 67 and section 57 with four-byte computed float/clear flags. The bounded sibling-float profile covers left/right/none, every CSS1 clear value, clear inheritance, default float non-inheritance, auto widths, normal block geometry, and iterative line wrapping. All 38 computed float and clear values and all 80 glyph-Y checks match Brave; geometry has four documented font-metric deltas. The package has 41 commands in one draw call. See [`docs/css-1-float.md`](docs/css-1-float.md).

Case `001209_css1_list_style` adds extended feature 68 and section 58 with eight-byte computed list records. All nine CSS1 types, image/fallback, inside/outside, shorthand, reset, invalid suppression, and inheritance are covered. All 58 type/position/image values and 232 geometry components match Brave, with 25 text marker runs, four exact BMP pixels, and 62 commands in nine draw calls. See [`docs/css-1-list-style.md`](docs/css-1-list-style.md).

Case `001210_css1_box_whitespace` adds independent extended features 69 and 70 with sections 59 and 60. Width/height cover auto, percentages, physical/relative units, and inheritance; white-space covers normal, pre, nowrap, and text-node propagation. All 23 computed white-space modes and 44 glyph-Y checks match Brave, with three documented ex-metric deltas and 32 commands in one draw call. See [`docs/css-1-box-whitespace.md`](docs/css-1-box-whitespace.md).

Case `001211_css1_cascade` adds extended feature 71 and section 61 with winning color rule/declaration and specificity records. Universal/descendant/class/ID selectors, important/order, iterative import graphs, nested media, and invalid selector/declaration recovery are covered. All 18 colors and 16 glyph positions match Brave, with 26 rules, three suppressed media rules, three negative manifests, and 16 commands in one draw call. See [`docs/css-1-cascade.md`](docs/css-1-cascade.md).

Case `001212_css1_pseudo` adds extended feature 72 and section 62 with first-line/first-letter records and link/visited/active variants. First-letter runs, block-only first-line color, named-anchor exclusion, and per-element active state are covered. All 43 glyph-Y checks and three actual Brave anchor pixel states match. See [`docs/css-1-pseudo.md`](docs/css-1-pseudo.md).

Case `001213_css1_acceptance` validates the complete pinned CSS1 inventory: 53 properties, six behavior requirements, 59 profile-specific registry evidence links, and 23 focused executable cases. Multi-profile registry cases retain independent statuses for their other CSS revisions. Eight additional per-side border longhands are attributed to CSS Backgrounds 3 rather than CSS1. See [`docs/css-1-acceptance.md`](docs/css-1-acceptance.md).

Case `001214_css2_selectors` adds extended feature 73 and section 63 with compact attribute-selector records. Presence/exact/includes/dash forms, empty quoted values, child/adjacent combinators, first-child, inherited language, hover/focus, and recovery are covered. All 44 computed colors, 192 total geometry components (96 per variant), and 44 normalized glyph-Y/codepoint checks match Brave across idle and real hover/focus captures. See [`docs/css-2-selectors.md`](docs/css-2-selectors.md).

Case `001215_css2_cascade_origins` adds extended feature 74 and section 64 with winning origin/declaration/specificity records. The full UA/user/author important order, iterative imports, nested media, and recovery are covered. Five author comparisons match Brave exactly, four origin ranks use explicit CSS2 spec goldens, and all 40 geometry components and nine normalized glyph-Y checks match. See [`docs/css-2-cascade-origins.md`](docs/css-2-cascade-origins.md).

Case `001216_css2_text` adds extended feature 75 and sections 65/66 for font-size-adjust, absolute/relative font-stretch, bounded text shadows, direction, and CSS2 unicode-bidi behavior. Sixty-five computed-style values match Brave, 20 modern revision deltas are explicit CSS2 spec goldens, and all 72 geometry components match. The bounded 3×3 blur approximation and whole-word override are not claims of Gaussian blur or the complete Unicode bidirectional algorithm. See [`docs/css-2-text.md`](docs/css-2-text.md).

Case `001217_css2_position` adds extended feature 76 and sections 67/68 for containing blocks, signed/percent offsets, z-index, clipping, overflow, and visibility. All 84 geometry components and 179 computed values match Brave; the single CSS2.0 non-inherited-visibility delta is explicit. Twelve stacking records drive stable paint order, while six clip records cover `rect()`, hidden/scroll/auto overflow, and nested intersections. See [`docs/css-2-position.md`](docs/css-2-position.md).

Case `001218_css2_sizing` adds extended feature 77 and section 69 with 18-byte min/max dimension records. Min/max conflicts, percentages, auto dimensions, inheritance, invalid suppression, and float/positioned clamps are covered. All 80 computed values, 96 geometry components, and 22 normalized glyph-Y checks match Brave. See [`docs/css-2-sizing.md`](docs/css-2-sizing.md).

Case `001219_css2_tables` adds extended feature 78 and section 70 with 32-byte table records. All ten CSS2 table display modes, iterative source-order spans, ordered row groups, separate/collapsed borders, four CSS2 caption sides, empty-cell paint suppression, and fixed/auto layout are covered. The evidence matches 229 computed values and records 23 Chromium `caption-side`/UA-spacing deltas, 106 bounded-layout geometry deltas, 20 glyph-metric deltas, and 25,716 raster pixel deltas without claiming browser-identical table layout or typography. See [`docs/css-2-tables.md`](docs/css-2-tables.md).

Case `001220_css2_content` adds extended feature 79 and sections 71/72 with 20-byte generated-content and 16-byte counter records. Before/after strings, attributes, counter scopes, quote keywords, `none`/`normal`/`inherit`, and marker placement are baked into 43 runs and 63 glyphs in one draw call. All 13 content values, 10 counter-style values, 44 owner-rectangle components, and 63 codepoints match Brave; marker-offset and fallback font-metric deltas remain explicit. See [`docs/css-2-generated-content.md`](docs/css-2-generated-content.md).

Case `001221_css2_outline_cursor` adds extended features 80/81 and sections 73/74 with 12-byte outline and 4-byte cursor records. All CSS2 outline styles, invert/currentColor, shorthand/inheritance, hidden/zero suppression, all 17 cursor keywords, and URI fallback are covered. Brave matches 43 computed outline values, all 17 cursor values, 72 rectangle components, and 16 glyph-X positions; eight CSS2 invert deltas and 16 font-metric Y deltas remain explicit. See [`docs/css-2-outline-cursor.md`](docs/css-2-outline-cursor.md).

Case `001222_css2_pages` adds extended feature 82 and sections 75/76 with 12-byte computed page styles and 28-byte page records. Named/default/left/right/first `@page` contexts, size/marks, forced breaks, left/right parity with a blank page, bounded whole-block fallback, and orphan/widow thresholds are baked into 11 pages with linear box/text/glyph/command ranges. All 84 computed page-property comparisons match Brave. Four `@page size` variants, a three-page fragmentation fixture, and a three-page margin fixture are executable; line-level fragmentation, margin at-rules, running headers, and browser-identical print output remain outside this profile. See [`docs/css-2-paged-media.md`](docs/css-2-paged-media.md).

Case `001223_css2_aural` adds extended feature 83 and section 77 with 40-byte computed records for all 20 aural properties. Keywords, angles, time/percent, URI shorthand, inheritance, and aural/speech media selection produce 580 CSS2 spec-oracle checks. Brave matches 28 of 29 `speak` values; the remaining media-context delta is explicit, and all 551 values for the other 19 properties are empty in the pinned Chromium capture. Audio playback and speech-engine conformance are outside this computed profile. See [`docs/css-2-aural.md`](docs/css-2-aural.md).

Case `001224_css2_acceptance` links all **104 CSS2.0 properties and 11 behaviors** to executable evidence. Four-side page margins and combined float/positioned stacking close the remaining behavior gaps. The float fixture matches all 24 geometry components and 24 computed values in Brave, while its independent RGBA records 395 raster deltas. The aggregate validator also checks deterministic packages, nine margin geometry results, and every linked case. See [`docs/css-2-acceptance.md`](docs/css-2-acceptance.md).

Case `001225_css21_delta` adds extended feature 84 and section 78 with 12-byte revision records. It covers inline-block layout and empty-box baselines, pre-wrap/pre-line text, six extended marker types, six system-font keywords, aural deltas, removed declarations, and percentage page margins. Brave confirms 11 computed values and 19 of 20 print-adjusted geometry components plus all nine normalized glyph-Y checks; Chromium extensions, host fonts, one width delta, and 10,099 raster deltas remain explicit. A CSS2.0 comparison and independent compile/runtime switches protect revision compatibility. Complete CSS2.1 and W3C-suite conformance remain later work. See [`docs/css-2.1-delta.md`](docs/css-2.1-delta.md).

Case `001226_css21_list_font` adds 54 ordered-list boundary markers and 12 system-font cascade cases. Roman, Greek, Latin, Armenian, and Georgian formatting includes 999→1000, 3999→4000, and 9999→10000 fallbacks with bounded `ol start`. All 54 list-style values and all 216 geometry components match Brave. System-font inheritance, longhand reset, specificity, and source order are executable; one host line-height delta and 12,322 raster deltas remain explicit. See [`docs/css-2.1-list-font.md`](docs/css-2.1-list-font.md).

Case `001227_css21_table_content` compares CSS2.0 and CSS2.1 caption/marker revisions from the same source. CSS2.1 suppresses removed `caption-side: left/right`, preserves an earlier valid `bottom`, and removes `marker-offset`; CSS2.0 retains the legacy values and 8px offset. All three computed caption sides match Brave, while bounded table geometry contributes 15 explicit component deltas and 729 raster deltas. Independent C99 default/disabled smoke, deterministic packages, and RGBA evidence protect both revisions. See [`docs/css-2.1-table-content.md`](docs/css-2.1-table-content.md).

Case `001228_css21_acceptance` links all **98 CSS2.1 properties and 11 behaviors** to executable evidence and records seven removed properties as normative N/A. A pinned WPT `css/CSS2` inventory classifies all 13,005 files; three upstream XHTML caption tests execute with exact computed sides and caption/cell ordering, while 9,302 pending and 3,700 support/reference exclusions remain explicit. Sorted geometry upsert fixes stale captions across XHTML/CSS2 measurement passes. See [`docs/css-2.1-acceptance.md`](docs/css-2.1-acceptance.md).

Case `001229_css_syntax3_tokens` adds feature 85 and section 79 for CSS Syntax Level 3. A caller-owned C99 cursor and 24-byte baked records cover all 27 token kinds, numeric and Unicode payloads, source-indexed lookup, and independent compile/runtime switches. Token-only sources preserve bad-string and bad-url inputs without requiring declaration parsing. The 4,160-byte package has 97 records and FNV-1a `0xB800E9A3`; full stylesheet grammar remains separate work. See [`docs/css-syntax-3-tokens.md`](docs/css-syntax-3-tokens.md).

Case `001230_css_values3` adds feature 86 and section 80 for CSS Values and Units Level 3. All 26 units, `initial`, `inherit`, and `unset` are covered. Canonical conversion and linear RPN evaluate nine calc expressions with bounded storage, type checks, precedence, nested parentheses, and unary signs. The 3,904-byte package contains 58 records across 38 declaration owners with FNV-1a `0x7C36CF4E`; additional math functions and full CSS Values grammar remain separate work. See [`docs/css-values-3-units-calc.md`](docs/css-values-3-units-calc.md).

Case `001231_css_namespaces3` adds feature 87 and sections 81/82 for CSS Namespaces Level 3. Default/prefixed declarations, wildcard and attribute selectors, duplicate URI updates, escaped identifiers, and custom prefixes use the shared intern pool and C99 lookup. Five declarations and seven selectors are validated in a 4,032-byte package with FNV-1a `0x0CF65D88`; complete XML namespace processing remains outside this scope. See [`docs/css-namespaces-3.md`](docs/css-namespaces-3.md).

Case `001232_css_grammar3` adds feature 88 and section 83 for bounded iterative stylesheet, rule, declaration, and component-value parsing. Twenty-two cross-source preorder records exercise qualified rules, empty blocks, malformed declarations, implicit EOF recovery, `!important`, nested values, and independent switches. Four pinned WPT inputs execute through the real baker; the inventory explicitly classifies all 483 `syntax/` files as 4 supported, 276 pending, and 203 excluded. The 4,352-byte package has FNV-1a `0x0515A180`; complete CSS grammar and full W3C/browser-identical conformance are not claimed. See [`docs/css-grammar-3.md`](docs/css-grammar-3.md).

Case `001233_css3_cascade` adds feature 89 and section 84 for CSS Cascading Level 3. Origin/importance ranks, inline specificity, appearance order, and `all` defaulting share the existing declaration/layout pipeline. Sixteen records cover three `all` keywords, direction/bidi exclusions, and custom-property preservation. Three WPT inputs execute, with 98 pending and 61 excluded files explicit. Brave confirms eight author/inline/`all` colors; four virtual-origin deltas and one Chromium `unicode-bidi` delta are documented. The 8,256-byte package has FNV-1a `0x5F5812FC`; complete Cascade 3 and browser-identical rendering are not claimed. See [`docs/css-cascade-3.md`](docs/css-cascade-3.md).

Case `001234_selectors3` adds default-on feature 90 and section 85 for Selectors Level 3. Thirty-six compact 16-byte records cover all 28 implemented selector kinds: structural pseudo-classes, `an+b`, substring attributes, negation arguments, target, and UI states. Selector-list part rebasing and empty-substring non-matching have explicit regressions. Three pinned WPT inputs execute with exact green/non-matching colors; the complete 987-file inventory has 553 pending and 431 excluded entries. Brave confirms nine text and five box colors. The 9,088-byte package has FNV-1a `0xD3A6B1A4`; complete Selectors 3, full WPT, and browser-identical rasterization are not claimed. See [`docs/selectors-3.md`](docs/selectors-3.md).

Case `001235_conditional3` adds default-on feature 91 and section 86 for Conditional Rules Level 3. Thirteen groups and 23 postfix operations cover nested `@media`, `@supports`, `not/and/or` precedence, declaration lookup, and screen/print rule re-evaluation. Three pinned WPT inputs pass with green backgrounds; the complete 530-file inventory has 134 pending and 393 excluded entries. Brave confirms all eleven text colors. The 6,528-byte package has FNV-1a `0xE09D783F`; complete Conditional 3, dynamic relayout, full WPT, and browser-identical rasterization are not claimed. See [`docs/conditional-3.md`](docs/conditional-3.md).

Case `001236_css3_cascade_acceptance` links features 89, 90, and 91 in one package. Nine cascade records, five selector records, and nine condition records verify conditional specificity, negation arguments, `all` defaulting, and dynamic rule queries. Three upstream inputs execute with all three profiles, while all three compile-disabled loaders reject the package. Brave confirms five text colors. The 4,608-byte, 28-section package has FNV-1a `0x8C7BE281`; complete CSS3, full WPT, and browser-identical rendering are not claimed. See [`docs/css3-cascade-acceptance.md`](docs/css3-cascade-acceptance.md).

Case `001237_css3_color` adds default-on feature 92 and section 87 for CSS Color Level 3. Thirty-two computed records cover integer/percentage RGB, RGBA, HSL/HSLA, hex, named colors, transparency, `currentColor`, and inheritance. Four upstream WPT inputs execute with exact colors; the complete 568-file inventory has 344 pending and 220 excluded entries. Brave confirms all 26 foreground/background values. The 7,424-byte package has FNV-1a `0x95BA9302`; complete Color 3, Color 4 gamut/spaces, full WPT, and browser-identical rasterization are not claimed. See [`docs/css-color-3.md`](docs/css-color-3.md).

Case `001238_css3_background` adds default-on feature 93 and section 88 for CSS Backgrounds Level 3. Eight layer records cover procedural linear gradients, multiple layers, solid underlays, origins, clips, auto/cover/contain/explicit sizes, and four gradient directions. An upstream content-box fixture validates solid clipping with actual blue-edge pixels; the complete 1,161-file inventory has 705 pending and 455 excluded entries. Brave confirms all six background image/origin/clip/size/color profiles. The 5,184-byte package has FNV-1a `0xA7B4D956`; complete Backgrounds 3, D3D11 gradients, full WPT, and browser-identical rasterization are not claimed. See [`docs/css-background-3.md`](docs/css-background-3.md).

Cases `001239_css3_borders` and `001240_css3_visual_acceptance` add default-on feature 94 and sections 89/90 for CSS Borders Level 3. Six radius and six shadow records cover elliptical/percentage radii, scaling, solid rounded borders, and outer/inner layers with signed offsets, blur, spread, and currentColor. Two additional upstream inputs execute with exact circle and green/no-red checks. Brave confirms eight styles and eight geometry records with a 5,409-byte raster delta. The combined acceptance package has FNV-1a `0x0A6CAC92`; complete Borders 3, D3D11 procedural effects, full WPT, and browser-identical rasterization are not claimed. See [`docs/css-borders-3.md`](docs/css-borders-3.md).

Case `001241_css3_fonts` adds default-on feature 95 and sections 91/92 for CSS Fonts Level 3. Nine computed records and ten packed features cover kerning modes, weight/style synthesis, duplicate tags, low-level `kern` precedence, and CSS-wide defaults. Twenty-seven pair runs validate actual 7px/8px advances, while synthetic bold/oblique pixels are checked separately. An upstream `@supports` fixture verifies an exact green square. Brave confirms all nine computed profiles and geometry records; one modern `small-caps` initial-value delta is explicit. The 8,640-byte package has FNV-1a `0xF66DB2B3`; complete Fonts 3, arbitrary font shaping, full WPT, and browser-identical rasterization are not claimed. See [`docs/css-fonts-3.md`](docs/css-fonts-3.md).

Case `001242_css3_text` adds default-on feature 96 and sections 93/94 for CSS Text Level 3. Seventeen computed records and nine soft-break links cover `overflow-wrap`, `word-break`, `line-break`, `tab-size`, the `word-wrap` alias, nowrap, inline constraints, and numeric/absolute/zero tab stops. Three upstream WPT inputs validate four-space tabs, nowrap overflow, and inline 6+4 wrapping with distinct forced breaks. Brave confirms all 17 computed profiles; font-advance and auto-height deltas are explicit. The 12,160-byte package has FNV-1a `0x909ABA78`; complete UAX#14, grapheme shaping, min-content sizing, full WPT, and browser-identical rasterization are not claimed. See [`docs/css-text-3.md`](docs/css-text-3.md).

Case `001243_css3_text_decor` adds default-on feature 97 and sections 95/96 for CSS Text Decoration Level 3. Twenty decoration and twenty emphasis records cover line/style/color, underline position, all standard emphasis shapes/fill/position, CSS-wide keywords, and shared 16-byte shadow records. Four upstream inputs validate independent colors, solid/dashed/wavy styles, `emphasis: none`, and offset shadows. Brave confirms all 20 computed profiles; procedural fragment and geometry differences are explicit. The 19,520-byte package has FNV-1a `0x23C2DE9D`; complete vertical/string shaping, full WPT, and browser-identical rasterization are not claimed. See [`docs/css-text-decor-3.md`](docs/css-text-decor-3.md).

Case `001244_css3_box` adds default-on feature 98 and section 97 for CSS Box Level 3. Forty-one 20-byte records preserve independent Q4 length and percentage components for all physical margin/padding properties, mixed `calc()`, containing-width resolution, auto margins, and non-negative used padding. Two WPT sources provide 8 margin and 13 padding vectors through explicit static expansion. Brave produces 156 exact computed sides, 18 reviewed deltas, and two auto-side comparisons. The 14,976-byte package has FNV-1a `0x1341D44F`; complete margin collapsing, font-specific `ex` metrics, complete fragmentation, full WPT, and browser-identical layout are not claimed. See [`docs/css-box-3.md`](docs/css-box-3.md).

Case `001245_css3_sizing` adds default-on feature 99 and section 98 for CSS Sizing Level 3. Thirty-two 30-byte records cover physical width/height/min/max, content-box and border-box sizing, mixed calc, zero content floor, and min-over-max clamping. Two upstream XHTML inputs produce zero reference-raster differences. Brave confirms all 17 `boxSizing` values and all 17 DOM rectangles. The 13,376-byte package has FNV-1a `0x19921134`; complete intrinsic/logical sizing, aspect ratio, complete fragmentation, full WPT, and browser-identical rasterization are not claimed. See [`docs/css-sizing-3.md`](docs/css-sizing-3.md).

Case `001246_css3_display` adds default-on feature 100 and section 99 for CSS Display Level 3. Sixty-one 12-byte records cover outer/inner/list-item and internal display, `none`/`contents` suppression, inherited visibility, and signed order. A static WPT contents test matches its upstream reference RGBA exactly. Brave confirms 50 exact display values, 54/54 visibility values, and 52 exact order values with reviewed context/range deltas. The 23,744-byte package has FNV-1a `0x6FB2B23F`; Flex/Grid layout, run-in/ruby layout, contextual internal blockification, `display-or-not`, full WPT, and browser-identical rasterization are not claimed. See [`docs/css-display-3.md`](docs/css-display-3.md).

Case `001247_css3_inline` adds default-on feature 101 and section 100 for CSS Inline Level 3. Thirty-six 16-byte records cover line-height, line-fit/text-box edges, inline-sizing, baseline-source, vertical-align, and bounded initial-letter runs. Two upstream inputs match reference RGBA exactly. The Brave per-pixel gate reports 90 differences out of 307,200 pixels (0.0293%), below the 0.1% ceiling. The main 14,592-byte package has FNV-1a `0xE1F5BF8F`; full initial-letter float/fragmentation, multi-line baseline selection, complete Inline 3, full WPT, and browser-identical rendering are not claimed. See [`docs/css-inline-3.md`](docs/css-inline-3.md).

Case `001248_css3_position` adds default-on feature 102 and section 101 for CSS Positioned Layout Level 3. Seventeen 28-byte records cover position modes, physical and logical inset shorthands, containing nodes, mixed calc, sticky clamps and signed z-index. An upstream relative-layout input matches its reference RGBA exactly, and the Brave 640×480 comparison has **0 differing pixels / 307,200**. The main 8,704-byte package has FNV-1a `0xEC4C8825`; dynamic scrolling, full sticky containment, full inline fragmentation, complete Position 3, full WPT and browser-identical rendering are not claimed. See [`docs/css-position-3.md`](docs/css-position-3.md).

Case `001249_css3_overflow` adds default-on feature 103 and section 102 for CSS Overflow Level 3. Twenty-one 14-byte records cover physical/flow overflow, clip-margin origins, signed margins, text-overflow and scroll/gutter flags. Axis-aware clips, U+2026 ellipsis and classic gutter reservation are implemented. An unchanged upstream clip-margin input matches reference RGBA exactly, and the Brave comparison has **0 differing pixels / 307,200**. A separate D3D11 WARP/reference fixture also matches byte-for-byte. The main 11,008-byte package has FNV-1a `0x89A12EB8`; smooth animation, overflow-dependent auto gutters, rounded clip corners, full BiDi shaping, complete Overflow 3, full WPT and browser-identical rendering are not claimed. See [`docs/css-overflow-3.md`](docs/css-overflow-3.md).

Case `001250_css3_fragmentation` adds default-on feature 104 and sections 103/104 for CSS Fragmentation Level 3. Eighteen 12-byte computed records and four 16-byte inline fragments cover break values, legacy aliases, inherited line constraints and LTR slice/clone solid decorations. The shared profile combines CSS1 spacing and CSS2 page ranges through explicit opt-ins. The upstream inline actual/reference rasters match exactly, six bounded page ranges include two blank parity pages, and the Ahem Brave fixture has **0 differing pixels / 307,200** with D3D11/reference parity. The main 12,096-byte package has FNV-1a `0x0EA34A29`; multicol/Flex/Grid/region layout, full line/page splitting, rounded fragment decorations, complete Fragmentation 3, full WPT and browser-identical rendering are not claimed. See [`docs/css-fragmentation-3.md`](docs/css-fragmentation-3.md).

Case `001251_css3_lists` adds default-on feature 105 and sections 105/106 for CSS Lists and Counter Styles Level 3. Fifty-nine predefined algorithms pass 206 exact UTF-8 oracle cases; custom descriptors use 32-byte style and 8-byte symbol records with 16-bit lookup. `counter-set`, `counter(name, style)`, string/custom markers and reversed/signed starts are baked through the same formatter used by package loading. Brave reports **0 differing pixels / 307,200** for the transparent-text list-item geometry fixture, while generated-content and marker codepoints are checked exactly and D3D11 matches reference RGBA. Multiple ranges, image symbols, `speak-as`, full implicit-counter scope behavior, general font shaping/raster parity, complete Lists 3 and full WPT are not claimed. See [`docs/css-lists-3.md`](docs/css-lists-3.md).

Case `001252_css3_content` adds default-on feature 106 and sections 107–109 for CSS Content Level 3. Three 16-byte named-string records and seven 16-byte content operations cover `string-set`, `content(text/before/first-letter)`, `string(first/last/first-except)`, and preorder sibling lookup through a bounded UTF-8 pool. Ninety-two exact codepoints validate generated ownership and ranges. Brave reports **0 differing pixels / 307,200** for the transparent-text block geometry, and D3D11 matches reference RGBA. The 7,808-byte package has FNV-1a `0xB6F84621`. Chromium's unsupported regular-pseudo `string()`/`content()` behavior is recorded separately; page-aware selection, `content(marker)`, bookmarks, complete Content 3, full WPT, and general font raster parity are not claimed. See [`docs/css-content-3.md`](docs/css-content-3.md).

Case `001253_css3_table_display` validates the additive Display3/CSS2-table profile without new feature IDs or record ABI changes. Forty-nine Display3 and 42 table records preserve all internal mappings, including column/column-group suppression, while 16 semantic/layout/paint sections match the CSS2 package byte-for-byte. A fixed caption/header/body/footer fixture confirms 14 Brave display values, eight rectangles, and **0 differing pixels / 307,200**, with D3D11/reference parity. The shared package is 17,600 bytes with FNV-1a `0x5647CC21`. Generic CSS table generation, contextual internal blockification, full intrinsic sizing, complete Display 3, and full WPT are not claimed. See [`docs/css-table-display.md`](docs/css-table-display.md).

Case `001254_css3_writing` adds default-on feature 107 and section 110 for CSS Writing Modes Level 3. Thirteen 16-byte records cover inherited writing modes, orientation, combination, glyph orientation, and extended bidi values. A linear preorder transform implements bounded `vertical-lr`/`vertical-rl` block flow, combined text, and exact glyph positions with compile/runtime switches. Brave confirms eight geometry results and **0 differing pixels / 307,200** for six colored columns; D3D11 matches reference RGBA. The 6,336-byte package has FNV-1a `0xA3A95824`. Full UAX#50, complex shaping, rotated contours, Level 4 `digits`/sideways modes, vertical table/Flex/Ruby layout, and full WPT are not claimed. See [`docs/css-writing-3.md`](docs/css-writing-3.md).

Case `001255_css3_ruby` adds default-on feature 108 and section 111 for CSS Ruby Level 1. Forty-three 20-byte records cover explicit/implicit roles, positions, merge/auto, alignment, `ruby-span`, and `ruby-overhang`. Bounded stack pairing handles 32 parts and 16 columns per container, with exact column geometry and content distribution. The 39,552-byte specification package has FNV-1a `0x2BF7606A`; the 25,856-byte implicit-base package has `0xEA5C7113`. Brave confirms four computed styles, four rectangles, and **0 differing pixels / 307,200** in its supported over-annotation profile; D3D11 matches reference RGBA. Chromium capability deltas are explicit. Nested pairing, general line breaking/reflow, vertical inter-character shaping, adjacent-text overhang shaping, complete Ruby 1, and full WPT are not claimed. See [`docs/css-ruby-1.md`](docs/css-ruby-1.md).

Case `001261_css3_logical_size` adds default-on feature 109 and section 112 for the six CSS Logical Level 1 dimension properties. Twenty-six 12-byte records preserve Q4 lengths, percentages, mixed `calc()`, inheritance, writing modes, and min/max constraints. Physical/logical cascade uses declaration indices and normal priorities, while matched loading performs no remapping. The 6,144-byte package has 35 sections and FNV-1a `0x68413255`; reference RGBA is `0xBF9617C5`. Brave confirms five computed/rectangle results and **0 differing pixels / 307,200**; D3D11 matches reference RGBA. Logical margins, padding, insets, borders, float/clear, complete Logical 1, and full WPT are not claimed. See [`docs/css-logical-1.md`](docs/css-logical-1.md).

Case `001262_css3_logical_edges` adds section 113 for all 19 logical margin, padding, and inset properties. Sixty-six 14-byte records cover longhands, shorthand sources, auto/percent values, inheritance, horizontal/vertical writing, and LTR/RTL. Q4 values, percentages, auto flags, and float arrays participate in the same vertical transform, with corrected sibling flow. The 9,664-byte core package has 37 sections and FNV-1a `0x101E08E0`; the 4,416-byte pixel package has 37 sections and `0x7E63C9A5`. Brave confirms three computed/rectangle results and **0 differing pixels / 307,200**; D3D11 matches reference RGBA `0xD6599D61`. Logical borders, radii, float/clear, complete Logical 1, and full WPT are not claimed. See [`docs/css-logical-1.md`](docs/css-logical-1.md).

Case `001263_css3_logical_borders` adds section 114 for all 24 logical border width/style/color properties and shorthands. The 101 sorted 16-byte core records cover horizontal/vertical writing, RTL, currentColor, calc, inheritance, initial/unset, and physical/logical cascade. The 11,008-byte core package has 36 sections and FNV-1a `0xBB365DE0`; the 4,544-byte pixel package has 36 sections, `0xFAC592C3`, and 36 records. Brave confirms all 15 core rectangles and 120 physical width/style values. The pixel comparison has 90 antialiased diagonal-join differences / 307,200 (0.029297%), within the 0.1% ceiling; D3D11 zero-radius tessellation matches reference RGBA `0x07661D2B` exactly. Logical float/clear, text-align, caption-side, complete Logical 1, and full WPT are not claimed. See [`docs/css-logical-1.md`](docs/css-logical-1.md).

Case `001264_css3_logical_radius` adds section 115 for all four logical corner radii. Sixteen 16-byte records preserve Q4 lengths, percentages, elliptical flags, writing mode, direction, inheritance, and cascade. Vertical percentages use actual physical axes, and physical/logical declarations follow source order and importance. The 6,272-byte core package has 36 sections and FNV-1a `0x78547988`; the 3,968-byte pixel package has 36 sections and `0x54870349`. Brave confirms seven core rectangles, three pixel rectangles, and twelve corner values. The nonzero-radius comparison has 141 antialiased contour differences / 307,200 (0.045898%), within the 0.1% ceiling; D3D11 explicitly rejects nonzero radii and cleans up the target. Mixed length+percentage calc and nonzero-radius D3D are not claimed. See [`docs/css-logical-1.md`](docs/css-logical-1.md).

Case `001265_css3_logical_keywords` adds section 116 for all eight logical float, clear, text-align, and caption-side keywords. Twenty-eight 12-byte records preserve containing-block writing mode/direction, physical mappings, and declaration order. The 14,976-byte core package has 38 sections and FNV-1a `0xBA895A96`; the 7,552-byte pixel package has 37 sections and `0x5C716418`. Brave confirms 24 computed values and five float positions. Logical float bounds, clear, and empty inline-block baseline/alignment produce **0 differing pixels / 307,200** and D3D11 matches reference RGBA `0x253474C5`. Four caption values have a documented Chromium delta: this Brave version computes inline and physical side keywords as `top`, while Athena supports the specified left/right mapping. General multiline inline-block and vertical table layout are not claimed. See [`docs/css-logical-1.md`](docs/css-logical-1.md).

Case `001266_css3_flexbox` adds default-on feature 110 and section 117 for the CSS Flexible Box Level 1 container profile. Thirty-four sorted 12-byte records cover both display modes, four directions, three wrap values, six justification values, five item-alignment values, seven content-alignment values, `normal`, CSS-wide keywords, and cascade. The 37,056-byte core package has 33 sections and FNV-1a `0x95BEBB32`; the 25,024-byte pixel package has 33 sections, `0x9B0D346C`, 15 records, and 45 rectangles. Brave confirms 34 core and 15 pixel computed profiles with **0 differing pixels / 307,200**; D3D11 matches reference RGBA `0x272DD595`. The bounded layout stage uses definite containers and existing item main sizes, with iterative wrapping, reverse directions, cross alignment, and pixel-snapped solid rectangles. Intrinsic automatic sizing and complete Flexbox are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001267_css3_flex_items` adds section 118 with 37 sorted 18-byte records for order, align-self, grow/shrink/basis, and flex/flex-flow shorthands. Q8 factors and Q4 basis values feed stable order layout/paint, clamped hypothetical line formation, and total-violation min/max freezing. The 17,728-byte core package has 33 sections and FNV-1a `0x241554B2`; the 25,728-byte pixel package has 33 sections, `0x76C16717`, 40 item records, and 39 visible commands. Brave confirms 37 item and five flex-flow computed profiles, exact 60/120/120 freeze geometry, and **0 differing pixels / 307,200**; D3D11 matches reference RGBA `0xA39F41A5`. Intrinsic automatic sizing, general margin/border/padding interactions, and complete Flexbox are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001268_css3_flex_intrinsic` adds text-free intrinsic auto items and containers without changing the binary schema. Empty/nested auto dimensions, inline/absolute shrink-to-fit, row/column wrapping, content-box and border-box basis, border, padding, margins, and min/max clamps use the existing linear records. The 22,400-byte package has 34 sections, 11 containers, 24 items, and FNV-1a `0x1DE087FE`; reference RGBA is `0x9139CE75`. Brave confirms all 23 named DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Intrinsic text shaping, general writing-mode/RTL, and complete Flexbox are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001269_css3_flex_writing` adds horizontal RTL, vertical-lr/vertical-rl row/column layout, logical/physical auto dimensions, bounded Ahem intrinsic sizing, and baseline alignment. Existing Q4 text advances are accepted only when feature 110 is present in the required or optional versioned bitmap. The 45,696-byte package has 35 sections, 13 containers, 33 items, nine text runs, 20 glyphs, and FNV-1a `0x406FE355`; reference RGBA is `0x6C285765`. Brave confirms all 46 named DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. General shaping, complete intrinsic min/max sizing, and complete Flexbox are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001270_css3_flex_min_size` adds automatic minimum main sizes with default `auto` record absence, Ahem min-content, specified/max clamps, explicit minima, zero basis, nested column content, and final-size whole-word reflow. The 34,880-byte package has 34 sections, nine containers, ten items, ten text runs, 40 glyphs, and FNV-1a `0xB91D61CD`; reference RGBA is `0xE0B16FB5`. Brave confirms 19 DOMRects, all 40 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Complete intrinsic sizing is not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001271_css3_flex_margins` adds main/cross auto margins, equal auto-slot distribution, negative free space, row-reverse, and intrinsic percentage/calc basis. Resolved normal-flow auto margins are zeroed before flex sizing and distributed exactly once from remaining free space. The 12,544-byte package has 33 sections, 11 containers, 12 items, and FNV-1a `0x441AFCDF`; reference RGBA is `0x2A7F77C5`. Brave confirms 23 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Vertical auto margins and complete intrinsic sizing are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001272_css3_flex_vertical_margins` adds vertical-lr/vertical-rl main/cross auto margins, vertical columns, RTL, and row-reverse. Physical margin bits are mapped to logical axes before equal auto-slot distribution. The 10,112-byte package has 34 sections, eight containers/items, and FNV-1a `0xEB3C9D7F`; reference RGBA is `0xD41B8BC5`. Brave confirms 16 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Anonymous items and complete intrinsic sizing are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001273_css3_flex_anonymous` adds direct-text anonymous flex items through a bounded scratch vector with binary node lookup. Text before/after elements, wrap cross sizing, baseline, and column placement are validated without adding anonymous DOM nodes or section 118 records. The 29,120-byte package has 34 sections, four containers, four element records, six anonymous items, seven text runs, 15 glyphs, and FNV-1a `0x57B08503`; reference RGBA is `0xB65008C5`. Brave confirms eight DOMRects, all 15 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. General inline-sequence wrapping and complete intrinsic sizing are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001274_css3_flex_baselines` adds `first baseline` and `last baseline` through bit `0x10` in existing records. Overrides, inherited automatic alignment, multiple text lines, empty-box fallback, last-baseline descent, and DOM-subtree relocation are included. The 32,896-byte package has 36 sections, five containers, ten items, 13 glyphs, and FNV-1a `0xA0178CC7`; reference RGBA is `0x470D24C5`. Brave confirms 15 DOMRects, all 13 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. General inline-sequence wrapping and complete intrinsic sizing are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001275_css3_flex_static_position` adds horizontal static-position rectangles for absolute children, excluding out-of-flow boxes from flex lines and section 118. Center/end/start, single-item space-around, specified insets, reverse start, and a fixed child with a normal sibling are covered. The 8,448-byte package has 33 sections, seven containers, one flex item, and FNV-1a `0x58B0A501`; reference RGBA is `0x586A24E5`. Brave confirms 15 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Vertical static positioning and complete intrinsic sizing are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001276_css3_flex_scroll_min` adds scroll-container automatic minima for hidden, scroll, auto, and either axis-specific overflow in row and column flex containers. Visible and clip retain the 80px content minimum; seven scroll-container items have zero main size. The 34,432-byte package has 37 sections, nine containers/items, 11 text runs, 39 glyphs, 13 commands, 11 batches, four draw calls, and FNV-1a `0x3FB16F4D`; reference RGBA is `0xBB21DBC5`. Brave confirms 18 DOMRects, all 39 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Ordered background/overflow clip reuse is covered. Complete intrinsic sizing and full Flexbox are not claimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001277_css3_flex_content_basis` adds min/max-content flex basis through append-only kinds 5/6 in existing 18-byte records. Breakable text measures 32px min-content and 80px max-content before soft wrapping; specified width, shrink, explicit min/max clamps, and final reflow are covered. The 34,304-byte package has 37 sections, eight containers/items, 24 text runs, 40 glyphs, 32 commands, 16 batches/draw calls, and FNV-1a `0xC69B9368`; reference RGBA is `0xFDB0AAC5`. Brave confirms 16 DOMRects, all 40 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Nested intrinsic profiles remain subsequent work. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001278_css3_flex_column_content` adds column intrinsic block sizing for min/max-content. Soft-wrapped runs share a measured Y range instead of counting whitespace as another line; specified height and explicit min/max clamps are covered. The 32,064-byte package has 37 sections, six containers/items, 18 text runs, 30 glyphs, 24 commands, 12 batches/draw calls, and FNV-1a `0x26349C5B`; reference RGBA is `0xA1156A85`. Brave confirms 12 DOMRects, all 30 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Deep inline sequences and general vertical writing remain subsequent work. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001279_css3_flex_nested_content` adds nested intrinsic contributions with child padding/border, specified siblings, nested max clamps, and column sums. Direct children are resized and reflowed after flex sizing, and text commands inherit ancestor clips. The 35,520-byte package has 38 sections, six containers/items, 19 text runs, 31 glyphs, 34 commands, 22 batches/draw calls, and FNV-1a `0x307A431A`; reference RGBA is `0x3DB29285`. Brave confirms 21 DOMRects, all 31 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Deep inline sequences and general vertical writing remain subsequent work. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001280_css3_flex_inline_sequence` adds mixed direct-text/inline-block intrinsic measurement and layout, trailing-space contribution, baseline alignment, and visible overflow beyond the parent edge. Mixed widths are 32/128, padded widths 38/134, and sibling widths 64/160. The 35,904-byte package has 38 sections, six containers/items, 24 text runs, 52 glyphs, 40 commands, 32 batches/draw calls, and FNV-1a `0xF9C11252`; reference RGBA is `0xBD79BF85`. Brave confirms 20 DOMRects, 40 non-whitespace glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Deep nested inline sequences are covered by `001283`; general vertical writing remains subsequent work. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001281_css3_flex_vertical_intrinsic` adds vertical-lr/rl row and column intrinsic sizing with post-transform glyph correction. Vertical rows produce 32px min-content and 80px max-content heights; vertical columns stretch to 32px width. The 32,512-byte package has 38 sections, six containers/items, 18 text runs, 30 glyphs, 24 commands, 12 batches/draw calls, and FNV-1a `0x27857940`; reference RGBA is `0x1D57BDC5`. Brave confirms 12 DOMRects, all 30 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Nested vertical intrinsic is covered by `001283` and vertical static positioning by `001282`. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001282_css3_flex_vertical_static` adds vertical static-position rectangles after the Writing Modes transform. Center/end alignment, physical insets, and fixed positioning with a normal sibling are covered. The 7,808-byte package has 35 sections, five containers, one flex item, six commands/batches/draw calls, and FNV-1a `0xD0156817`; reference RGBA is `0xB564B3A5`. Brave confirms 11 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Nested vertical intrinsic and deep inline sequences are covered by `001283`. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001283_css3_flex_deep_inline` adds iterative bottom-up nested inline measurement and preorder placement, box-model contributions, single-count trailing whitespace, shrink-to-fit wrapping, and nested vertical intrinsic sizing. The 34,176-byte package has 39 sections, four containers/items, 16 text runs, 28 glyphs, 32 commands, 26 batches/draw calls, and FNV-1a `0x13DCA029`; reference RGBA is `0xB06B3545`. Brave confirms 16 DOMRects, all 20 non-whitespace glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. This is the bounded deep-inline/nested-vertical acceptance case; general writing-mode inline layout and complete Flexbox/WPT remain unclaimed. See [`docs/css-flexbox-1.md`](docs/css-flexbox-1.md).

Case `001284_css3_grid_explicit` introduces feature 111 and append-only sections 119–121 with 12-byte grid container/track/item records. Explicit fixed and percentage tracks, definite numeric lines, row-flow automatic placement, occupied-cell avoidance, and default stretch are covered. The 7,104-byte package has 34 sections, three containers, twelve tracks, eight items, eight commands/batches/draw calls, and FNV-1a `0xA136812A`; reference RGBA is `0xC53E191D`. Brave confirms 11 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Compile/runtime disable and malformed-record paths are tested. Flexible/intrinsic/implicit tracks, alignment, and complete Grid/WPT remain subsequent work. Numeric spanning is covered by `001285`. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001285_css3_grid_spanning` adds numeric `grid-column`/`grid-row`, start/end longhands, shorthand/longhand cascade, `span N`, negative lines, and occupied-range automatic placement without changing the binary item layout. The 6,464-byte package has 34 sections, two containers, twelve tracks, six items, six commands/batches/draw calls, and FNV-1a `0xAFB22D4B`; reference RGBA is `0x5E8AD4B5`. Brave confirms eight DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Out-of-range span rejection and deterministic bakes are covered. Intrinsic `auto` tracks, `order`, and complete Grid/WPT remain subsequent work. Named lines and areas are covered by `001286` and fixed implicit tracks by `001287`. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001286_css3_grid_named` resolves bracket line names and named `grid-template-areas` rectangles into existing linear item records. It covers axis shorthands/longhands, single-name `grid-area`, empty cells, spans, and automatic placement after named items. The 7,552-byte package has 34 sections, two containers, twelve tracks, eight items, eight commands/batches/draw calls, and FNV-1a `0x94DBC5BD`; reference RGBA is `0x72447361`. Brave confirms ten DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Fixed implicit tracks are covered by `001287`; intrinsic `auto` tracks, order-modified placement, and complete Grid/WPT remain subsequent work. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001287_css3_grid_implicit` adds positive out-of-range placement, fixed `grid-auto-columns/rows`, automatic implicit rows, and independent fully-automatic cursors. Expanded records remain contiguous with all columns before all rows and use `ATHENA_CSS3_GRID_TRACK_IMPLICIT` without changing strides. The 9,472-byte package has 35 sections, three containers, 22 tracks, twelve items, twelve commands/batches/draw calls, and FNV-1a `0xE26DB7C5`; reference RGBA is `0x5E931AFD`. Brave confirms 15 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Intrinsic `auto` tracks and complete Grid/WPT remain subsequent work. Stable order-modified placement and painting are covered by `001288`. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001288_css3_grid_order` adds stable order-modified placement and painting through existing Display 3 records and `stack_z_`. Automatic/definite items and definite overlap are covered without changing DOM preorder or binary item layout. The 8,192-byte package has 34 sections, three containers, fourteen tracks, ten items, ten commands/batches/draw calls, and FNV-1a `0x97C35A9A`; reference RGBA is `0x91208305`. Brave confirms 13 DOMRects and **0 differing pixels / 307,200**, including order-dependent overlap painting; D3D11 matches reference. `repeat`, `minmax`, intrinsic `auto` tracks, and complete Grid/WPT remain subsequent work. Fractional tracks and gaps are covered by `001289`. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001289_css3_grid_fraction` resolves `fr` tracks and gutters during baking. Fixed lengths and percentages consume space first, then positive Q8 flex factors distribute the remainder. FLEX records retain kind 5 and resolved Q4 sizes. The 7,808-byte package has 34 sections, three containers, fourteen tracks, ten items, ten commands/batches/draw calls, and FNV-1a `0x09F80566`; reference RGBA is `0xA649C67D`. Brave confirms 13 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Intrinsic `auto` tracks and complete Grid/WPT remain subsequent work. Repeat and minmax are covered by `001290`. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001290_css3_grid_repeat_minmax` expands fixed-count `repeat(...)` and resolves `minmax(...)` during baking. `REPEAT` and `MINMAX` flags preserve the source profile while tracks store resolved Q4 sizes. Non-flex minima clamp before free-space distribution and flex minima apply afterward. The 9,216-byte package has 34 sections, three containers, fifteen tracks, thirteen items, thirteen commands/batches/draw calls, and FNV-1a `0x58CD0595`; reference RGBA is `0x378D67D3`. Brave confirms 16 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Intrinsic tracks are covered by `001291`; alignment and complete Grid/WPT remain subsequent work. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001291_css3_grid_intrinsic` adds `auto`, `min-content`, and `max-content` tracks, implicit intrinsic tracks, single-span text contributions, fractional automatic minima, and text reflow after column resolution. New append-only track kinds 6 and 7 retain resolved Q4 sizes in existing 12-byte records. The 30,848-byte package has 37 sections, three containers, fourteen tracks, seven items, seven clips, nineteen glyphs, eighteen commands, twelve batches/draw calls, and FNV-1a `0x153E87A7`; reference RGBA is `0x9417FFC5`. Brave confirms ten DOMRects, 19 glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Spanned/nested intrinsic distribution and complete Grid/WPT remain subsequent work. Content/item/self alignment and automatic-track stretch are covered by `001292`. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001292_css3_grid_alignment` adds computed `justify-content`, `align-content`, `justify-items`, `align-items`, `justify-self`, and `align-self`, with start/end/center, flex aliases, space distribution, and automatic-track stretch. Optional sections 122/123 use compact 10-byte container and 8-byte item records and are emitted only for alignment-aware packages. The 33,216-byte package has 39 sections, five containers, 21 tracks, eleven items, thirteen commands/batches/draw calls, and FNV-1a `0x7B32B1BB`; reference RGBA is `0x52710745`. Brave confirms 16 DOMRects, three glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Automatic margins are covered by `001293`; baseline/writing-mode-aware alignment and complete Grid/WPT remain subsequent work. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001293_css3_grid_auto_margins` resolves single and paired automatic margins in existing linear layout boxes. It covers inline/block axes, self-alignment precedence, stretch suppression, spanning, and negative free space. The 10,112-byte package has 36 sections, four containers, fourteen tracks, ten items, nine commands/batches/draw calls, and FNV-1a `0x134E0F13`; reference RGBA is `0x6310CDC5`. Brave confirms 14 DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. First/last baseline sets are covered by `001294`; writing-mode-aware alignment remains subsequent work. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001294_css3_grid_baselines` adds first/last baseline sets, shared baselines, baseline-driven track growth, last-group end alignment, and subsequent AUTO stretching. New alignment values 15/16 use existing compact records. The 29,696-byte package has 39 sections, two containers, eight tracks, six items, eight glyphs, fourteen commands, twelve batches/draw calls, and FNV-1a `0x7E5D1F54`; reference RGBA is `0x1B3A0CE5`. Brave confirms eight DOMRects, eight glyph positions, and **0 differing pixels / 307,200**; D3D11 matches reference. Writing-mode-aware logical alignment is covered by `001295`; inline-axis baseline and vertical text intrinsic measurement are covered by `001298`. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001295_css3_grid_writing_modes` adds RTL inline direction, vertical-lr/rl axis mapping, and logical self start/end for explicit-size items. Grid subtrees no longer receive a second generic writing-mode transform after Grid resolves their axes. The 7,424-byte package has 37 sections, three containers, eleven tracks, six items, six commands/batches/draw calls, and FNV-1a `0xFEA7B2ED`; reference RGBA is `0x194525A5`. Brave confirms nine DOMRects and **0 differing pixels / 307,200**; D3D11 matches reference. Nested acceptance is covered by `001296`. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001296_css3_grid_acceptance` combines nested Grid layout, explicit nested track contributions, min-content/AUTO tracks, fractional minmax, spanning, auto margins, and order-modified overlap. The integrated case caught and fixed explicit-height replacement by intrinsic text height. The 28,544-byte package has 39 sections, two containers, eight tracks, five items, six glyphs, eight commands, six batches/draw calls, and FNV-1a `0x241D37DE`; reference RGBA is `0xFCA13005`. Brave confirms six DOMRects, six glyph positions, computed track lists, and **0 differing pixels / 307,200**; D3D11 matches reference. Upstream explicit-grid acceptance is covered by `001297`; complete Grid/WPT remains subsequent work. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001297_css3_grid_upstream` executes pinned WPT `explicit-grid-size-001.html` and adds area-derived explicit tracks, default implicit tracks, mixed template/area dimensions, auto-height flow, and the `pink` named color. Its inventory records two supported inputs and zero pending or excluded inputs with source provenance. The 48,128-byte package has 37 sections, eleven containers, 34 tracks, 27 items, 38 commands/batches, 36 visible draw calls, and FNV-1a `0x3C847B4A`; reference RGBA is `0x2D42C585`. All 27 upstream offset/size checks and eleven track lists match Brave, with **0 differing pixels / 307,200** and D3D11/reference parity. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001298_css3_grid_vertical_baseline` adds column auto-flow, vertical intrinsic tracks, compatible first/last baseline groups, automatic inline container extent, and vertical-lr/rl glyph layout. The 31,936-byte package has 41 sections, one container, seven tracks, six items, twelve text runs, 60 glyphs, nineteen commands, thirteen batches, eleven visible draw calls, and FNV-1a `0xC2506FA8`; reference RGBA is `0xEA490625`. Brave confirms seven DOMRects, 60 glyph positions, and **0 differing pixels / 307,200** for transparent-glyph backgrounds and the border. D3D11/reference parity is byte-exact. See [`docs/css-grid-1.md`](docs/css-grid-1.md).

Case `001299_css3_transform_translate` introduces feature 112 and optional section 124 for baked 2D matrices and used origins. It covers length/percentage translations, composition, nested transforms, inheritance, `none`, `initial`, and `unset`, with independent compile/runtime switches. The 30,656-byte package has 35 sections, ten 40-byte records, eleven commands/batches/draw calls, one glyph, and FNV-1a `0x7C8FC5F7`; reference RGBA is `0xF1AAC345`. Brave confirms ten DOMRects, matrices, origins, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. Scale, rotation, skew, animations, and transitions remain subsequent work. See [`docs/css-transforms-1.md`](docs/css-transforms-1.md).

Case `001300_css3_transform_scale` adds `scale()`, `scaleX()`, and `scaleY()`, anisotropic and zero factors, composition order, nested origins, and inheritance. Local matrices are computed in preorder and applied in reverse preorder, preserving child origins and visible-overflow behavior. The 31,040-byte package has 35 sections, eleven 40-byte records, eleven commands/batches/draw calls, one glyph, and FNV-1a `0x285CA12B`; reference RGBA is `0x5C3C5FA5`. Brave confirms eleven DOMRects, matrices, origins, and **0 differing pixels / 307,200**. D3D11/reference parity is byte-exact. General matrices are covered by `001301`; animations and transitions remain subsequent work. See [`docs/css-transforms-1.md`](docs/css-transforms-1.md).

Case `001301_css3_transform_matrix` adds `matrix()`, 90-degree `rotate()`, `skewX()/skewY()`, general composition, and nested world transforms through optional section 125. Each 48-byte world record stores a source rectangle and its final matrix; the existing 40-byte local records retain computed matrices and origins. The 29,888-byte package has 36 sections, eight local/world records, nine commands/batches/draw calls, one glyph, and FNV-1a `0x86DF48FA`; reference RGBA is `0x940B4F6D`. Brave confirms eight DOMRects, local/world matrices, origins, one glyph rectangle, and **0 differing pixels / 307,200** for solid affine backgrounds and transparent-glyph geometry. D3D11/reference parity is byte-exact. Arbitrary-angle antialiasing and visible transformed glyph rasterization remain subsequent work. See [`docs/css-transforms-1.md`](docs/css-transforms-1.md).

Case `001302_css3_animations` introduces feature 113 and sections 126–136 for baked animation timelines, keyframes, and exact-time layout/paint variants. It supports longhands/shorthand, delay, direction, finite/infinite iterations, fill/play state, linear/Bézier/steps timing, per-keyframe timing, and caller-owned playback for solid `background-color`. The 21,696-byte package has 41 sections, 12 timelines, 24 keyframes, six variants, and FNV-1a `0xC743FBCE`; every frame has twelve commands/batches/draw calls. Brave confirms all 72 computed colors and **0 differing pixels / 1,843,200** across six frames. D3D11/reference parity is byte-exact. One animation per element and explicit endpoints are required; multiple animations, implicit endpoints, and transform animation remain subsequent work. Transitions are covered by `001303`. See [`docs/css-animations-1.md`](docs/css-animations-1.md).

Case `001303_css3_transitions` introduces feature 114 and sections 137–147 for solid `background-color` transition records, start/cancel/restart events, and exact-time layout/paint variants. Longhands/shorthand, duration, signed delay, easing, immediate cancellation, and restarted interpolation are supported independently of Animations1. The 7,936-byte package has 41 sections, one transition, three events, seven variants, and FNV-1a `0xA275856C`; every frame has two commands/batches/draw calls. Brave confirms **0 differing pixels / 2,150,400** across seven frames. D3D11/reference parity is byte-exact. One target/property is supported; multiple properties, transform transitions, and reversing-adjustment remain subsequent work. See [`docs/css-transitions-1.md`](docs/css-transitions-1.md).

Case `001304_dirty_paint` introduces feature 115 for bounded damage calculation and incremental reference/D3D11 repainting. Up to 32 compact `uint16_t` regions merge changed command/text/glyph/clip bounds; structural changes and capacity overflow conservatively select full redraw. The case produces one 80×80 region and two draw calls, preserves the static sibling, and matches the full frame and Brave with **0 differing pixels / 307,200**. No-op, null-previous full redraw, overlap rejection, and independent C++20 snapshot computation pass. Complex command coverage and complete damage tracking remain subsequent work. See [`docs/dirty-paint.md`](docs/dirty-paint.md).

Case `001305_media_queries` introduces feature 116 and optional section 148 for compact media-expression records. It supports `not/only/and/or`, nested groups, width/height bounds, orientation, aspect ratio, resolution, print, and unknown media types. C99 lookup and environment evaluation require no parsing or DOM mutation. Sections 149–157 add 12 exact viewport variants with offline conditional re-evaluation, layout, and painting. The responsive package is 39,744 bytes with 41 sections, 33 Conditional records, 17 media records, 12 variant descriptors, 84 directory records, and FNV-1a `0xE72DB257`; base RGBA is `0x7592C1C5`. All **224 group/environment evaluations** match Brave `matchMedia`; the base has **0 differing pixels / 307,200**, and all 12 responsive frames total **0 differing pixels / 12,073,916**, with D3D11/reference parity. Dynamic runtime relayout and all value units remain subsequent work. See [`docs/media-queries-3.md`](docs/media-queries-3.md).

Case `001306_css3_variables` introduces feature 117 and optional sections 158–159 for bounded custom-property cascade and whole-value `var()` substitution. It supports inherited and inline custom values, `!important`, nested/missing fallbacks, dependency cycles, and invalid-at-computed-value-time handling for `color`, `background-color`, `width`, and `height`. The 12,160-byte package has 33 sections, 29 computed custom records, 17 resolved uses, and FNV-1a `0xA88FFB12`; RGBA is `0x50A86A05`. All 15 computed browser color/geometry records and **0 differing pixels / 307,200** match Brave, with D3D11/reference parity. Four distinct custom properties per element and eight followed references bound this stage; token-stream interpolation, arbitrary properties, animation, and complete CSS Variables 1 remain subsequent work. See [`docs/css-variables-1.md`](docs/css-variables-1.md).

Case `001307_css3_containment` introduces feature 118 and optional section 160 for computed and effective containment. It supports `none/strict/content/layout/style/paint/size/inline-size`, external-float block formatting, intrinsic size containment, absolute containing blocks, and padding-box clips. The 12,352-byte package has 31 sections, nine records, and FNV-1a `0x5083DE29`; RGBA is `0x447C603D`. All nine computed values and eighteen parent/child DOMRects match Brave; reference and D3D11 produce **0 differing pixels / 307,200** with 20 commands, 16 batches, 14 clips, and 15 draw calls. Counter/style scoping, general inline containment, and complete Contain 1/3 remain subsequent work. See [`docs/css-containment.md`](docs/css-containment.md).

Case `001308_css3_will_change` introduces feature 119 and optional sections 161–162 for computed Will Change hints. It supports `auto`, known property flags, up to four custom identifiers per element, `initial`, `inherit`, and required stacking-context flags for `transform` and `opacity`. The package has 31 sections, ten summary records, ten 4-byte property-name records, and FNV-1a `0xFF12A14A`; RGBA is `0xD45E9A05`. All computed strings match Brave, with **0 differing pixels / 307,200** and nine draw calls in reference and D3D11. `var()` substitution, compositor layer construction, and complete Will Change 1 remain subsequent work. See [`docs/css-will-change.md`](docs/css-will-change.md).

Case `001309_css3_multicol` introduces feature 120 and optional sections 163–164 for definite-height multi-column layout. It supports `column-count`, `column-width`, `column-gap`, `column-fill:auto`, `column-span:all`, and `columns` shorthand for non-fragmented block children. The 9,664-byte package has 31 sections, three containers, fifteen assigned items, and FNV-1a `0x454253ED`; RGBA is `0x47D79F95`. All fifteen DOMRects match Brave, with **0 differing pixels / 307,200** and 18 commands/batches/draw calls in reference and D3D11. Balanced fill, child fragmentation, column rules, overflow columns, and complete Multi-column Layout 1 remain subsequent work. See [`docs/css-multicol.md`](docs/css-multicol.md).

Case `001310_css3_multicol_balance` adds balanced auto-height layout to feature 120. For two columns and at most 16 non-fragmented direct children, Athena selects a contiguous source-order partition minimizing the maximum column height, then bakes coordinates and item assignments before painting. The 6,784-byte package has 33 sections, two containers, seven items, and FNV-1a `0xEC1C3836`; RGBA is `0xF37E2315`. All container and child DOMRects match Brave, with **0 differing pixels / 307,200** and nine commands/batches/draw calls in reference and D3D11. General N-column balancing, fragmentation, column rules, and complete Multi-column Layout 1 remain subsequent work. See [`docs/css-multicol.md`](docs/css-multicol.md).

Case `001311_css3_multicol_rules` introduces feature 121 and optional section 165 for solid column-rule painting. It supports shorthand and longhand width/style/color declarations, gap clamping, definite height, and balanced auto height. The 7,040-byte package has 34 sections, two containers, seven items, two 28-byte rule records, and FNV-1a `0x42304BA6`; RGBA is `0xED9B6285`. Reference and D3D11 match Brave with **0 differing pixels / 307,200** and 11 commands/batches/draw calls. Non-solid styles, spanner rule segmentation, and complete Multi-column Layout 1 remain subsequent work. See [`docs/css-multicol.md`](docs/css-multicol.md).

Case `001312_css3_regions` introduces feature 122 and optional section 166 for historical Regions declarations. It supports `flow-into`, `flow-from`, and `region-overflow: auto|break` with canonical names and C99 lookups. The 3,904-byte package has 30 sections, three records, and FNV-1a `0xBFC2ED50`; RGBA is `0xB4422A85`. Brave reports all three historical properties unsupported, and reference/D3D11 match its no-reflow pixels with **0 differing pixels / 307,200**. Region chains, content reflow, and complete historical Regions 3 remain pending. See [`docs/css-regions.md`](docs/css-regions.md).

Case `001313_css3_shapes` introduces feature 123 and optional section 167 for bounded Shapes records and horizontal atomic-inline exclusions. It supports inset `shape-outside`, Q4 `shape-margin`, Q8 `shape-image-threshold`, and an independent historical `shape` record. The 5,952-byte package has 30 sections, five 22-byte records, and FNV-1a `0x6C5FA134`; RGBA is `0x67A995B5`. Brave confirms x=60/240/390 for ordinary, inset-plus-margin, and inset-only floats; reference and D3D11 match with **0 differing pixels / 307,200** and six commands/batches/draw calls. Text line shapes, image-alpha threshold rasterization, other shape functions, exclusion positioning, and complete Shapes 1 remain pending. See [`docs/css-shapes.md`](docs/css-shapes.md).

Default-on `ATHENA_HTML51_ENABLED` adds optional feature 45 for `html-profile html5.1`. Month, week, and datetime-local inputs receive bounded sanitization and exact scalar min/max/step constraints through the existing C99 form APIs. Case `001181_html51_temporal` matches 38 Brave values, validity records, and GET fields with zero unexpected differences; compile and runtime switches are independent. See [`docs/html-5.1-temporal.md`](docs/html-5.1-temporal.md).

Default-on `ATHENA_HTML52_ENABLED` adds optional feature 46 for `html-profile html5.2`. Open dialogs become block boxes, closed dialogs produce no layout text, and removed keygen controls are omitted from form validation/encoding. Case `001182_html52_delta` matches canonical DOM, Brave dialog display/rectangles, and one exact GET field. See [`docs/html-5.2-delta.md`](docs/html-5.2-delta.md).

Default-on `ATHENA_HTML53_ENABLED` adds optional feature 47 through the opt-in `html53-delta` manifest directive, preserving byte-identical legacy packages. Deprecated object and removed applet are omitted from form data, while valid Unicode domains use bounded stack punycode. Case `001183_html53_delta` matches 11 email values/validity records and exact UTF-8 GET encoding; non-ASCII local parts and malformed addresses are rejected. See [`docs/html-5.3-delta.md`](docs/html-5.3-delta.md).

Default-on `ATHENA_DOM_MUTATIONS_ENABLED` adds feature 48 with an independent runtime switch. A bounded caller-owned live session supports generation-safe handles, dynamic tables, mutable form state, dirty length/custom validity, dirty ranges, synchronous mutation callbacks, and bounded reserve under an explicit memory ceiling. Case `001184_dom_mutations` compares 11 real Brave CDP/network records, including actual user editing and exact CRLF GET. The package remains immutable; dynamic CSS/layout rebuilding is tracked by dirty ranges and belongs to later rendering work. See [`docs/dom-mutations.md`](docs/dom-mutations.md).

With the default-on `ATHENA_LAYOUT_ENABLED` plus semantic/package loading, `athena_layout_open` validates a matched basic layout image without runtime layout or allocation. The baker computes bounded block/inline geometry, cascade results, and positioned UTF-8 codepoint records. The environment includes viewport and base font size; mismatches return `ATHENA_STATUS_PROFILE_MISMATCH`. See [`docs/layout-image.md`](docs/layout-image.md) for record layouts, the supported property subset, and text-model limits.

With the default-on `ATHENA_PAINT_ENABLED`, `athena_paint_open` validates a precomputed display list and its batches. Rect/text/image commands preserve paint order and reference layout boxes, text runs, resources, and nearest clips. Consecutive commands batch by pipeline, atlas resource, clip, and blend. See [`docs/paint-frame.md`](docs/paint-frame.md) for the frame ABI, resource rules, and validation APIs.

With the default-on `ATHENA_BACKEND_REFERENCE_ENABLED`, `athena_render_draw` executes the prepared batches into caller-owned RGBA8 memory. On Windows, the default-on `ATHENA_BACKEND_D3D11_ENABLED` adds an actual D3D11 device/pipeline with embedded offline shader bytes and Athena-owned offscreen textures. Runtime backend and WARP/direct-target flags are selected independently. [`docs/reference-renderer.md`](docs/reference-renderer.md) documents ownership, resource limits, shader reproduction, and exact CPU/GPU parity tests.

Case `000047_source_to_pixel` additionally compares the full source → bake → two-read → render path with a real Brave DevTools screenshot. Both decoded images have FNV-1a `0x1840DDC5` and zero channel differences at 640×480/DPR 1. [`docs/browser-comparison.md`](docs/browser-comparison.md) documents the bounded fixture, reproducible capture, comparison tool, and provenance validation.

## Build performance

Run focused verification through the sequential runner:

```bat
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\Verify-LocalMatrix.ps1
```

It builds and tests **VS2026**, then validates manifests. After **100 completed `TASKS.md` items**, run the complete matrix with VS2013, sanitizers, and hosted CI:

```bat
powershell.exe -NoProfile -ExecutionPolicy Bypass -File tools\Verify-LocalMatrix.ps1 -Full -HostedCI
```

The full path runs all Visual Studio solutions, six WSL compiler/sanitizer configurations, VS2022 Debug/Release, applications, manifest validation, and the hosted workflow on the published SHA. Steps run sequentially to avoid I/O contention on `/mnt/d` (9p). Release always requires the full path regardless of the current task counter.

Default-on features share one full implementation library; minimal, disabled, and fixed-reallocation variants remain separate. Native builds are incremental by default with `/m:4`. Set `ATHENA_NATIVE_REBUILD=1` for an explicit full rebuild. WSL builds use `-j8`; override it with `ATHENA_WSL_JOBS=<positive integer>` when tuning a different machine.

[`docs/build-performance.md`](docs/build-performance.md) records the local GCC clean-first measurement: **71.25 s** at `-j4` before these changes and **57.67 s** at `-j8` after unification. A shared-PCH experiment was removed because its 4.9/16/26 MB PCH files increased I/O on 9p and took **107.30 s** instead of **75.52 s** without PCH.

## Ready-to-use Visual Studio solutions

Open the required `athena.sln` directly. No CMake configuration is needed.

| IDE | Toolset | Solution | Projects |
| --- | --- | --- | --- |
| VS2013 | v120 | [`ide/vs/vs13/athena.sln`](ide/vs/vs13/athena.sln) | 272 core |
| VS2017 | v141 | [`ide/vs/vs17/athena.sln`](ide/vs/vs17/athena.sln) | 272 core |
| VS2019 | v142 | [`ide/vs/vs19/athena.sln`](ide/vs/vs19/athena.sln) | 339 core + tools/apps |
| VS2022 | v143 | [`ide/vs/vs22/athena.sln`](ide/vs/vs22/athena.sln) | 339 core + tools/apps |
| VS2026 | v145 | [`ide/vs/vs26/athena.sln`](ide/vs/vs26/athena.sln) | 339 core + tools/apps |

All projects use relative paths. Build output is written only to `build/ide/<version>`.

### Offline workflow

```bat
rem Generate build-tree solutions for every IDE
ide\vs\generate_all.bat

rem Regenerate committed .sln/.vcxproj files
ide\vs\generate_committed.bat

rem Rebuild and run applications for every toolchain
ide\vs\verify_all.bat
```

For a custom VS2013 installation path:

```bat
set ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0
```

See [`ide/vs/README.md`](ide/vs/README.md) for per-IDE commands.

## CMake builds

Independent build options are available:

```text
ATHENA_BUILD_TESTS         ON/OFF, default ON
ATHENA_BUILD_APPLICATIONS  ON/OFF, default ON
ATHENA_BUILD_TOOLS         ON/OFF, default ON; C++20 offline tools
ATHENA_ENABLE_SANITIZERS   ON/OFF, default OFF; GCC/Clang ASan+UBSan
```

<details>
<summary><strong>VS2022 / VS2019 / VS2026</strong></summary>

```bat
cmake -S . -B build/vs22 -G "Visual Studio 17 2022" -A x64
cmake --build build/vs22 --config Debug --parallel 2
ctest --test-dir build/vs22 -C Debug --output-on-failure
```

For VS2019 and VS2026, use `Visual Studio 16 2019` and `Visual Studio 18 2026`.

</details>

<details>
<summary><strong>VS2017</strong></summary>

```bat
cmake -S . -B build/vs17 -G "Visual Studio 15 2017" -A x64
cmake --build build/vs17 --config Debug --parallel 2
ctest --test-dir build/vs17 -C Debug --output-on-failure
```

VS2013 and VS2017 validate the C++11 core. C++20 applications are created only on supporting toolchains.

</details>

<details>
<summary><strong>WSL GCC / Clang</strong></summary>

```sh
# GCC
cmake -S /mnt/d/prj/cpp/athena \
      -B /mnt/d/prj/cpp/athena/build/wsl-gcc \
      -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build /mnt/d/prj/cpp/athena/build/wsl-gcc --parallel 2
ctest --test-dir /mnt/d/prj/cpp/athena/build/wsl-gcc --output-on-failure

# Clang: use build/wsl-clang, clang, and clang++ instead.
```

</details>

## Applications

### `athena_conformance`

```sh
athena_conformance --root . --list
athena_conformance --root . --case 000005
athena_conformance --root . --smoke
```

Provides an ordered manifest, README validation, case selection, cyclic Left/Right navigation, and held-key repeat with a 350 ms delay and a 90 ms interval. Cases `000047`–`000058` open real Win32 visual comparisons with Athena/Brave/diff views, Tab switching, and PPM export. The zoom fixture supports Ctrl+plus/minus/0, Ctrl+wheel, and the measured 19-step ladder with precomputed variants. `--smoke` validates both the original comparison and native zoom controls before closing the windows. See [`docs/conformance-application.md`](docs/conformance-application.md) and [`docs/document-zoom.md`](docs/document-zoom.md).

### `athena_stress`

```sh
athena_stress --smoke
athena_stress --frames 32 --tasks 64 --mode simulation-render
athena_stress --frames 32 --tasks 64 --mode tasks
```

Render-thread, simulation/render, and task-system modes are compared using the same checksum, operation count, and frame count.

### `athena_profiler`

```sh
athena_profiler --smoke
athena_profiler --frames 16 --nodes 100000
```

Displays heavy-document counters and an integrated CPU/GPU overlay in the same output. At the infrastructure stage, samples are explicitly labeled `simulated`; hardware timestamps and Tracy transport arrive with the profiling/backend stage.

## Tests and specifications

Every test has a stable number and dedicated documentation:

```text
tests/cases/NNNNNN_slug/README.md
```

Each README describes:

- the tested behavior and normative references;
- inputs and environment;
- expected behavior;
- pass criteria;
- run commands and developer notes.

| Manifest | Purpose |
| --- | --- |
| [`tests/manifest.txt`](tests/manifest.txt) | Ordered test registry |
| [`tests/standards/html.txt`](tests/standards/html.txt) | HTML 1.0–5.3 and XHTML profiles |
| [`tests/standards/css.txt`](tests/standards/css.txt) | CSS1/2/2.1, Level 3, and related families |
| [`tests/standards/rml.txt`](tests/standards/rml.txt) | RML/RCSS inventory |
| [`tests/standards/references.txt`](tests/standards/references.txt) | Pinned specifications, WPT, and browser references |
| [`tests/standards/inventory.json`](tests/standards/inventory.json) | Normative source inventory with exact revisions and source anchors |
| [`tests/standards/feature-cases.txt`](tests/standards/feature-cases.txt) | Stable case IDs, directories, features, and statuses |
| [`tests/standards/coverage.txt`](tests/standards/coverage.txt) | Complete baseline registry plus focused per-feature evidence with explicit status |

Validate every baseline mapping, input hash, case manifest, generated file, and committed solution:

```sh
python3 tools/spec_inventory.py --output tests/standards/inventory.json --offline
python3 tools/generate_feature_registry.py --check
athena_feature_registry_smoke --all tests standards/feature-cases.txt
python3 tools/check_manifests.py
```

The registry distinguishes full feature scope from behavioral evidence: `IMPLEMENTING` is an open requirement, `N/A` requires a normative reason, and `PASS` requires executable or measured evidence. See [the feature registry contract](docs/feature-registry.md).

## Rendering backend roadmap

The memory roadmap includes bounded CPU/GPU streaming, adaptive residency with hysteresis and capped headroom, and large-resource streaming bypass to prevent steady-state growth.

The basic D3D11 offscreen/WARP path is implemented and compared byte-for-byte with the reference backend. The extended rendering roadmap includes D3D9/10/12, Vulkan, NRI, BGFX, Sokol, OpenGL 2/3 compatibility profiles, wgpu-native, and the remaining D3D11 direct-target/streaming integrations. OpenGL integration will embed generated glad compatibility profiles without extensions, with compile-time support for user-provided glad headers and runtime loader callbacks. All backends consume the same batched frame packet and support direct and offscreen targets.

The backend architecture uses mapped heaps partitioned by Athena's offset allocator: one region for vertex/index/root arguments, typed GPU addresses where supported, and offset-based fallback paths elsewhere. Native paths use shared C++/Slang declarations, bindless texture/sampler indices, root-argument pointers, and work-based global barriers. Pipeline keys exclude resource-binding and vertex layouts; viewport, scissor, and depth/stencil state remain independent. API-required native objects and layouts stay inside each adapter rather than leaking into the public allocation model.

## CI/CD

### Hosted matrix

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) contains a dedicated manifests job, eight build jobs, and two sanitizer jobs:

| OS | Compiler | Configurations |
| --- | --- | --- |
| Windows | MSVC | Debug, Release |
| Ubuntu | GCC | Debug, Release |
| Ubuntu | Clang | Debug, Release |
| macOS | AppleClang | Debug, Release |

Every platform job performs configure, build, CTest, and an applications-only build. Build jobs are serialized within each OS through a run-scoped concurrency group with a bounded multi-entry queue; different operating systems still run concurrently, and no job is cancelled by the queue policy. This limits simultaneous requests for scarce hosted runners without removing any matrix configuration. GCC and Clang sanitizer jobs additionally run the complete CTest suite with AddressSanitizer, UndefinedBehaviorSanitizer, and leak detection.

### Legacy toolchains

[`.github/workflows/legacy-windows.yml`](.github/workflows/legacy-windows.yml) runs manually on a self-hosted runner:

- VS2013, VS2017, VS2019, VS2022, VS2026;
- WSL GCC and Clang;
- verified offline generators and native solutions.

## Repository layout

```text
athena.h                 Single-header library
apps/                    Three C++20 applications
ide/vs/                  Committed solutions and native generators
tests/cases/             Numbered tests + README files
tests/standards/         Pinned standards inventory
tests/support/           Shared implementation translation units
tools/check_manifests.py Metadata, solutions, and golden validator
docs/binary-format.md    Binary layout, compatibility, and offline migration
docs/from-memory.md     Runtime source descriptors, ownership, and streaming
docs/html-1.0.md         Historical DTD, encoding, navigation, and rendering profile
docs/html-2.0.md         RFC 1866 document structure, FORM encoding, and rendering
docs/html-3.2.md         HTML 3.2 table grid, legacy presentation, and rendering
docs/html-4.01.md        HTML 4.01 profiles, table sections, and rendering
docs/xhtml.md           XHTML 1.0/1.1 XML profiles, Ruby, and rendering
docs/html-5.0.md        HTML 5.0 tokenization, tree construction, and Brave DOM evidence
docs/html-5.0-forms.md  HTML 5.0 initial forms and real Brave GET evidence
docs/html-5.0-input-values.md HTML 5.0 advanced values and Chromium deltas
docs/html-5.0-constraints.md HTML 5.0 basic constraint validation and state parity
docs/html-5.0-pattern.md   HTML 5.0 bounded Thompson NFA and pattern parity
docs/html-5.0-activated-forms.md HTML 5.0 activated submission and Windows-1252 evidence
docs/html-5.0-form-snapshots.md HTML 5.0 caller-owned control snapshots and Brave evidence
docs/html-5.0-controls.md HTML 5.0 control layout/paint and reference/D3D11 parity
docs/html-5.0-media.md HTML 5.0 media source selection and bounded resource I/O
docs/html-5.0-tokenizer.md HTML 5.0 upstream token differential and exact input contract
docs/html-5.0-adoption.md HTML 5.0 extended adoption agency and linear DOM rebalancing
docs/html-5.0-fragments.md HTML 5.0 fragment contexts and synthetic context removal
docs/html-5.0-comments.md HTML 5.0 optional feature 49 and DOM v2 comment nodes
docs/html-5.0-tree-construction.md Pinned WPT/html5lib tree corpus with explicit supported/pending/excluded inventory
docs/html-5.0-document-nodes.md Feature 50 and DOM v3 for simple DOCTYPE, processing instructions, and full-document comments
docs/html-5.1-temporal.md HTML 5.1 temporal values, constraints, and Brave evidence
docs/html-5.2-delta.md   HTML 5.2 dialog visibility and removed keygen behavior
docs/html-5.3-delta.md   HTML 5.3 object removal, IDNA domains, and email validity
docs/dom-mutations.md    Bounded live forms/tables, generation handles, and arena ownership
docs/pmr-string.md       VS2013 PMR string, ownership, SSO, and checked operations
docs/semantic-image.md   Semantic records, grammar, limits, and lookup APIs
docs/shared-strings.md   Stable IDs, collision handling, huge strings, and fixed memory
docs/semantic-streaming.md Chunk format, bounded residency, ranges, and cancellation
docs/layout-image.md    Precomputed block/inline boxes, text, glyphs, and profiles
docs/paint-frame.md      Ordered display lists, batches, clips, and resource views
docs/reference-renderer.md Reference RGBA8 and D3D11 offscreen rendering
docs/document-zoom.md   Per-session zoom and precomputed viewport variants
docs/browser-comparison.md Brave DevTools capture and zero-tolerance pixel comparison
docs/feature-registry.md Normative inventory, stable IDs, generator, and evidence policy
docs/conformance-application.md Interactive visual and registry views with Win32 controls
tools/shaders/          Versioned HLSL source
.github/workflows/       Hosted and legacy CI
AGENTS.md                Development rules (Russian)
TASKS.md                 Roadmap and statuses (Russian)
HISTORY.md               Changes and verification (Russian)
```

## Development

- [`AGENTS.md`](AGENTS.md) — memory policy, ABI, no-exceptions, no-global-state, binary invariants, and the commit checklist.
- [`TASKS.md`](TASKS.md) — roadmap for memory, binary packages, HTML/CSS/RML, SVG, Lottie, video, and backends.
- [`HISTORY.md`](HISTORY.md) — completed work and verification results.
- [`docs/binary-format.md`](docs/binary-format.md) — binary layout, version compatibility, and offline migration policy.
- [`docs/from-memory.md`](docs/from-memory.md) — runtime source compilation, caller ownership, resource policies, and bounded streaming.
- [`docs/html-1.0.md`](docs/html-1.0.md) — the 44-element historical profile, DTD behavior, Latin-1, navigation, and rendering evidence.
- [`docs/html-2.0.md`](docs/html-2.0.md) — RFC 1866 document structure, initial FORM encoding, control rendering, and two-package evidence.
- [`docs/html-3.2.md`](docs/html-3.2.md) — the 70-element profile, table spans, nested grid geometry, legacy presentation, and evidence.
- [`docs/html-4.01.md`](docs/html-4.01.md) — Strict/Transitional/Frameset profiles, table sections, forms, and three-package evidence.
- [`docs/xhtml.md`](docs/xhtml.md) — XHTML 1.0/1.1, strict XML parsing, namespaces, Ruby, and four-package evidence.
- [`docs/html-5.0.md`](docs/html-5.0.md) — HTML 5.0 tokenization/tree construction, foster/formatting behavior, and canonical Brave DOM evidence.
- [`docs/html-5.0-forms.md`](docs/html-5.0-forms.md) — initial form ownership, values, bounded GET/POST encoding, and real Brave submission evidence.
- [`docs/html-5.0-input-values.md`](docs/html-5.0-input-values.md) — advanced value grammar, HTML5.0 type fallback, exact range arithmetic, and documented Chromium deltas.
- [`docs/html-5.0-constraints.md`](docs/html-5.0-constraints.md) — basic constraint flags, form invalid iteration, and 38-state browser parity.
- [`docs/html-5.0-pattern.md`](docs/html-5.0-pattern.md) — bounded pattern grammar, Thompson NFA, 39-state browser parity, and explicit unsupported constructs.
- [`docs/html-5.0-activated-forms.md`](docs/html-5.0-activated-forms.md) — activated submitter/image behavior, form overrides, Windows-1252, and real GET/POST evidence.
- [`docs/html-5.0-form-snapshots.md`](docs/html-5.0-form-snapshots.md) — sorted caller-owned value/checked/selected overrides and Brave snapshot evidence.
- [`docs/html-5.0-controls.md`](docs/html-5.0-controls.md) — optional feature 43 control layout/paint, DOMRect/state, and reference/D3D11 parity.
- [`docs/html-5.0-media.md`](docs/html-5.0-media.md) — optional feature 44 source selection, media sessions, bounded resource I/O, and Brave URL evidence.
- [`docs/html-5.0-tokenizer.md`](docs/html-5.0-tokenizer.md) — pinned html5lib token differential, UTF-8 stdin, 114 comparisons, and explicit limits.
- [`docs/html-5.0-adoption.md`](docs/html-5.0-adoption.md) — supported WPT adoption cases, linear subtree moves, and explicit advanced limits.
- [`docs/html-5.0-fragments.md`](docs/html-5.0-fragments.md) — fragment contexts, synthetic context removal, and exact document/preorder evidence.
- [`docs/html-5.1-temporal.md`](docs/html-5.1-temporal.md) — feature 45 temporal values, scalar constraints, and exact Brave evidence.
- [`docs/html-5.2-delta.md`](docs/html-5.2-delta.md) — feature 46 dialog visibility, removed keygen behavior, and Brave DOM/rect/GET evidence.
- [`docs/html-5.3-delta.md`](docs/html-5.3-delta.md) — feature 47 object removal, bounded IDNA domains, and exact international-email evidence.
- [`docs/pmr-string.md`](docs/pmr-string.md) — VS2013 PMR string, SSO, contiguous resources, checked operations, and C++20 parity.
- [`docs/semantic-image.md`](docs/semantic-image.md) — linear DOM/CSS records, bounded grammar, and direct lookup APIs.
- [`docs/shared-strings.md`](docs/shared-strings.md) — stable IDs, collision-safe lookup, huge streamed strings, and bounded memory.
- [`docs/semantic-streaming.md`](docs/semantic-streaming.md) — external chunks, bounded residency, ranges, and cancellation.
- [`docs/layout-image.md`](docs/layout-image.md) — deterministic basic layout records, bounded cascade/text behavior, and validation APIs.
- [`docs/paint-frame.md`](docs/paint-frame.md) — ordered display lists, maximal consecutive batches, nested clips, and direct resource/glyph views.
- [`docs/reference-renderer.md`](docs/reference-renderer.md) — caller-owned RGBA8 targets, primitive limits, D3D11/WARP parity, and offline shader generation.
- [`docs/browser-comparison.md`](docs/browser-comparison.md) — actual Brave capture, RGB/RGBA decoding, zero-tolerance comparison, and provenance metadata.
- [`docs/conformance-application.md`](docs/conformance-application.md) — interactive Athena/Brave/diff views, Win32 controls, and automated window smoke.
- [`docs/document-zoom.md`](docs/document-zoom.md) — independent zoom sessions, effective CSS viewports, precomputed variants, bounded BMP input, controls, and real Brave comparisons.

Applicable compiler checks and application runs are required before every `git acp`.

## License

[Apache License 2.0](LICENSE).
