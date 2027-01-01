# Offline Visual Studio solutions

This directory contains **ready-to-open `.sln` and `.vcxproj` files**, plus generators used to update them. Opening a solution in the IDE requires neither CMake configuration nor dependency downloads.

## Open a solution

| Directory | IDE/toolchain | Solution | Projects |
| --- | --- | --- | --- |
| `vs13` | Visual Studio 2013, v120 | [athena.sln](vs13/athena.sln) | 377 core |
| `vs17` | Visual Studio 2017, v141 | [athena.sln](vs17/athena.sln) | 377 core |
| `vs19` | Visual Studio 2019, v142 | [athena.sln](vs19/athena.sln) | 444 core + tools/applications |
| `vs22` | Visual Studio 2022, v143 | [athena.sln](vs22/athena.sln) | 444 core + tools/applications |
| `vs26` | Visual Studio 2026, v145 | [athena.sln](vs26/athena.sln) | 444 core + tools/applications |

All projects use relative source and include paths. Object files, libraries, executables, and logs are written only to `build/ide/<version>`, never next to the sources.

Feature macros default to enabled. `athena_implementation_minimal_cpp11` demonstrates the explicit `ATHENA_FEATURES_DEFAULT=0` profile, while `athena_implementation_disabled_cpp11` contains only targeted `=0` opt-outs. Disabled consumer projects carry matching definitions and link that disabled implementation.

JSON projects cover SAX, bounded DOM/value, serialization, C++11/C++20 consumers, disabled features, and fixed-resource reservation.

## Project structure

VS2013 and VS2017 include:

- `athena_implementation_cpp11` — static library;
- `athena_c99_smoke` — C99 consumer;
- `athena_cpp11_smoke` — C++11 consumer;
- `athena_fixed_memory_smoke` — fixed and pool resource tests;
- `athena_implementation_realloc_cpp11` — static library with reallocation enabled;
- `athena_monotonic_memory_smoke` — monotonic upstream growth tests;
- `athena_fixed_vector_smoke` — fixed external vector storage tests;
- `athena_growth_vector_smoke` — vector relocation and generation handle tests;
- `athena_inplace_span_smoke` — inline storage, views, and fixed chunk tests;
- `athena_chunked_vector_smoke` — chunk-local indexing and growth/ownership tests;
- `athena_container_counters_smoke` — per-container invalidation and high-water statistics;
- `athena_memory_stress_smoke` — deterministic pool/vector stress and independent resources;
- `athena_implementation_offset_cpp11` — static library with the offset allocator enabled;
- `athena_offset_allocator_smoke` — offset allocation, coalescing, generations, and PR regressions;
- `athena_offset_allocator_model_smoke` — deterministic fragmentation and model validation;
- `athena_implementation_streaming_cpp11` — static library with CPU/GPU streaming policy enabled;
- `athena_streaming_policy_smoke` — C99 adaptive policy, hysteresis, and admission tests;
- `athena_cpu_stream_smoke` — bounded slots, chunk ranges, cancellation, and scratch tests;
- `athena_gpu_stream_smoke` — staging ring, partial uploads, fences, and backpressure tests;
- `athena_implementation_package_cpp11` — static library with the binary package loader enabled;
- `athena_package_directory_smoke` — section directory and malformed-input tests;
- `athena_package_loader_smoke` — instrumented two-read loading and early-failure tests;
- `athena_implementation_bake_cpp11` — static library with the deterministic writer and package loader enabled;
- `athena_bake_writer_smoke` — canonical serialization and writer-loader round-trip tests;
- `athena_document_manifest_smoke` — binary document lookup, source subviews, and navigation IDs;
- `athena_resource_graph_smoke` — resource lookup, dependencies, embedded data, and external reads;
- `athena_compatibility_smoke` — pinned golden loading and version matrix;
- `athena_unknown_sections_cpp11_smoke` — unknown-section compatibility on C++11;
- `athena_semantic_smoke` — C99 semantic loading and structural validation;
- `athena_semantic_cpp11_smoke` — C++11 DOM/CSS traversal and lookup;
- `athena_stream_smoke` — C99 bounded semantic streaming;
- `athena_stream_cpp11_smoke` — C++11 residency, ranges, and cancellation;
- `athena_layout_smoke` — C99 precomputed layout validation and malformed ranges;
- `athena_layout_cpp11_smoke` — C++11 boxes, cascade, wrapping, UTF-8, and profile checks;
- `athena_paint_smoke` — C99 display-list, batch, clip, and malformed-record tests;
- `athena_paint_cpp11_smoke` — C++11 ordered commands, image resources, and glyph views;
- `athena_reference_offscreen_smoke` — C99 caller-owned RGBA8 rendering, readback, and lifetime;
- `athena_reference_text_cpp11_smoke` — C++11 glyph lookup, positions, masks, and fallback codepoints;
- `athena_reference_image_cpp11_smoke` — C++11 embedded image, tint, and alpha tests;
- `athena_reference_clips_smoke` — C99 parent, nested, and zero-area clipping;
- `athena_reference_clips_cpp11_smoke` — C++11 clipping and output-hash checks;
- `athena_d3d11_offscreen_smoke` — C99 real WARP pipeline, native offscreen output, and CPU parity;
- `athena_source_to_pixel_smoke` — C99 source/baked-frame geometry and exact Brave-comparison fixture output.
- `athena_feature_registry_smoke` — standalone C99 metadata, hash, path, and full-registry validation without library dependencies.
- `athena_html10_smoke` — C99 HTML 1.0 DOM, layout, paint, resource, and RGBA8 checks.
- `athena_html10_cpp11_smoke` — C++11 consumer for the same historical package.
- `athena_shared_strings_smoke` — C99 collision, stable ID, and full-byte lookup checks.
- `athena_shared_strings_cpp11_smoke` — C++11 shared-string consumer.
- `athena_from_memory_smoke` — C99 runtime compilation, offline binary parity, two reads, and exact RGBA output.
- `athena_from_memory_cpp11_smoke` — C++11 consumer for the same from-memory scenario.
- `athena_from_memory_disabled_smoke` — physical feature removal and `NOT_COMPILED` behavior.
- `athena_implementation_from_memory_fixed_cpp11` and `athena_from_memory_fixed_smoke` — bounded source compilation with compile-time reallocation disabled.
- `athena_html20_smoke` and `athena_html20_cpp11_smoke` — RFC 1866 DOM, initial FORM encoding, control layout, and RGBA8 checks.
- `athena_html20_disabled_smoke` — physical HTML 2.0 feature removal and `NOT_COMPILED` behavior.
- `athena_html32_smoke` and `athena_html32_cpp11_smoke` — all 70 HTML 3.2 elements, table spans/alignment, nested geometry, inherited FORM, and RGBA8 checks.
- `athena_html32_disabled_smoke` — physical HTML 3.2 feature removal and `NOT_COMPILED` behavior.
- `athena_html401_smoke` and `athena_html401_cpp11_smoke` — Strict, Transitional, and Frameset packages, row groups, FORM encoding, and exact RGBA8 output.
- `athena_html401_disabled_smoke` — physical HTML 4.01 feature removal and `NOT_COMPILED` behavior.
- `athena_xhtml_smoke` and `athena_xhtml_cpp11_smoke` — XHTML 1.0 profiles and XHTML 1.1 Ruby, strict XML, direct table rows, FORM, and exact RGBA8 output.
- `athena_xhtml_disabled_smoke` — physical XHTML feature removal and `NOT_COMPILED` behavior.
- `athena_html50_smoke` and `athena_html50_cpp11_smoke` — 101 HTML 5.0 elements, implied/recovery DOM, adoption/foster behavior, tokenizer states, and exact RGBA8 output.
- `athena_html50_disabled_smoke` — physical HTML 5.0 feature removal and disabled configuration checks.
- `athena_html50_forms_smoke` and `athena_html50_forms_cpp11_smoke` — initial HTML5 form data sets, binary owner lookup, exact GET/POST encoding, and real Brave GET evidence.
- `athena_html50_forms_disabled_smoke` — physical HTML 5.0 form API removal and `NOT_COMPILED` behavior.
- `athena_html50_values_smoke` and `athena_html50_values_cpp11_smoke` — 41 advanced input values, date grammar, exact range arithmetic, color normalization, and eight documented Chromium deltas.
- `athena_html50_constraints_smoke` and `athena_html50_constraints_cpp11_smoke` — 38 basic constraint states, 16 invalid controls, tree-order form validation, and capacity handling.
- `athena_html50_constraints_disabled_smoke` — physical removal of the HTML 5.0 constraint API and `NOT_COMPILED` behavior.
- `athena_html50_pattern_smoke` and `athena_html50_pattern_cpp11_smoke` — 39 bounded pattern states, 15 invalid controls, Unicode/escapes, multiple email tokens, and four explicit unsupported constructs.
- `athena_html50_pattern_disabled_smoke` — physical removal of the HTML 5.0 pattern/constraint API.
- `athena_html50_activated_smoke` and `athena_html50_activated_cpp11_smoke` — submit/button/image activation, overrides, Windows-1252/NCR, and real GET/POST evidence.
- `athena_html50_activated_disabled_smoke` — physical removal of the activated submission API.
- `athena_html50_snapshot_smoke` and `athena_html50_snapshot_cpp11_smoke` — sorted caller snapshots, value/checked/selected overrides, validation, and three Brave submissions.
- `athena_html50_snapshot_disabled_smoke` — physical removal of the snapshot submission API.
- `athena_html50_controls_smoke` and `athena_html50_controls_cpp11_smoke` — feature 43 control boxes, text/glyphs, absolute geometry, and reference RGBA output.
- `athena_html50_controls_disabled_smoke` — physical removal of the HTML5 control-rendering profile.
- `athena_html50_controls_d3d11_smoke` — byte-identical reference/D3D11 control output with 19 commands and 13 draw calls.
- `athena_html50_media_smoke` and `athena_html50_media_cpp11_smoke` — feature 44 source selection, embedded/sidecar/runtime reads, resource dependencies, and two-read loading.
- `athena_html50_media_disabled_smoke` — physical media feature removal with matching implementation/consumer definitions.
- `athena_css1_color_smoke`, `athena_css1_background_smoke`, `athena_css1_position_smoke`, `athena_css1_shorthand_smoke`, `athena_css1_spacing_smoke`, `athena_css1_decoration_smoke`, `athena_css1_transform_smoke`, `athena_css1_align_smoke`, `athena_css1_indent_smoke`, `athena_css1_vertical_smoke`, `athena_css1_margin_smoke`, `athena_css1_padding_smoke`, `athena_css1_border_smoke`, `athena_css1_border_color_smoke`, `athena_css1_border_style_smoke`, `athena_css1_border_shorthand_smoke`, `athena_css1_display_smoke`, `athena_css1_float_smoke`, `athena_css1_list_style_smoke`, `athena_css1_box_smoke`, `athena_css1_cascade_smoke`, and `athena_css1_pseudo_smoke` — CSS1 computed records, geometry, paint batching, and reference RGBA checks; disabled variants verify physical feature removal.
- `athena_css2_selectors_smoke` — CSS2 attribute selectors, combinators, first-child, inherited language, hover/focus, exact computed colors, and reference RGBA; disabled variant verifies physical feature removal.
- `athena_css2_origins_smoke` — author/user/UA-important cascade ranks, specificity, imports, media, and exact origin records; disabled variant verifies physical feature removal.
- `athena_css2_text_smoke` — CSS2 font adjustment/stretch, shadow records and commands, RTL alignment, bounded bidi override, and reference RGBA; disabled variant verifies physical feature removal.
- `athena_css2_position_smoke` — CSS2 containing blocks, offsets, stable stacking, clips, overflow, visibility, and reference RGBA; disabled variant verifies physical feature removal.
- `athena_css2_sizing_smoke` — CSS2 min/max dimensions, percentages, auto sizing, inheritance, float/positioned clamps, and reference RGBA; disabled variant verifies physical feature removal.
- `athena_css2_tables_smoke` — CSS2 table display modes, source-order spans, row groups, border models, captions, empty-cell suppression, fixed/auto layout, and reference RGBA; disabled variant verifies physical feature removal.
- `athena_css2_content_smoke` — CSS2 before/after content, attributes, counter scopes, quotes, inherit, marker offset, generated glyphs, and reference RGBA; disabled variant verifies physical feature removal.
- `athena_css2_outline_smoke` — all CSS2 outline styles, invert/currentColor, shorthand/inherit, cursor keywords, URI fallback, and reference RGBA; disabled variant verifies physical feature removal.
- `athena_css2_pages_smoke` — CSS2 named pages, size/marks, forced and bounded block breaks, left/right parity, orphans/widows, linear page ranges, and first-page RGBA; disabled variant verifies physical feature removal.
- `athena_css2_aural_smoke` — all 20 CSS2 aural properties, keywords, angles, time/percent, URI shorthand, inheritance, aural/speech media, malformed records, and switches; disabled variant verifies physical feature removal.
- `athena_css2_acceptance_smoke` — aggregate 104/11 CSS2.0 links, four-side page margins, float clearance, positioned stacking, exact geometry, paint order, and reference RGBA.
- `athena_css21_delta_smoke` — CSS2.1 inline-block and white-space layout, six extended list markers, system fonts, aural deltas, removed declarations, percentage page margins, malformed records, and switches; disabled variant verifies physical feature removal.
- `athena_css21_list_font_smoke` — 54 ordered-list boundary markers, 12 system-font cascade cases, exact geometry, reference RGBA, and compile-disabled feature removal.
- `athena_css_syntax3_smoke`, `athena_css_values3_smoke`, `athena_css_namespaces3_smoke`, `athena_css_grammar3_smoke`, `athena_css3_cascade_smoke`, `athena_selectors3_smoke`, `athena_conditional3_smoke`, `athena_css3_acceptance_smoke`, `athena_css3_color_smoke`, `athena_css3_background_smoke`, and `athena_css3_background_clip_smoke` — CSS3 token/unit/namespace/grammar/cascade/selector/condition/color/background records, linked acceptance, gradients, and independent switches; disabled variants verify physical feature removal.
- `athena_css3_borders_smoke`, `athena_css3_fonts_smoke`, and `athena_css3_text_smoke` — CSS3 radii/shadows, packed font features/synthesis, Text3 computed values, inline wrapping, tab stops, and soft-break records; upstream and disabled variants cover behavior and physical feature removal.
- `athena_css3_display_smoke` — Display3 outer/inner/list-item records, contents/none suppression, inherited visibility, signed order, static upstream RGBA, and Brave comparisons; upstream and disabled variants cover behavior and physical feature removal.
- `athena_css3_inline_smoke`, `athena_css3_inline_pixel_smoke` — Inline3 line-height/metric records, trim/stretch geometry, baseline shifts, initial-letter runs, upstream RGBA pairs, and the Brave per-pixel gate; upstream and disabled variants cover behavior and physical feature removal.
- `athena_css3_position_smoke`, `athena_css3_position_pixel_smoke` — Positioned3 modes, inset shorthands, containing nodes, sticky clamps, z-index, exact upstream RGBA and zero-diff Brave pixels; upstream and disabled variants cover behavior and physical feature removal.
- `athena_css3_overflow_smoke`, `athena_css3_overflow_package_smoke`, `athena_css3_overflow_pixel_smoke`, `athena_css3_overflow_d3d11_smoke` — Overflow3 physical/flow records, clip origins, axis masks, classic gutters, bounded scroll resolvers and U+2026 ellipsis, with D3D11/reference parity; upstream and disabled variants cover behavior and physical feature removal.
- `athena_css3_fragmentation_smoke`, `athena_css3_fragmentation_package_smoke`, `athena_css3_fragmentation_pixel_smoke`, `athena_css3_fragmentation_d3d11_smoke` — Fragmentation3 break records, legacy aliases, linear inline fragments, LTR slice/clone solid decorations and six bounded page ranges with two blank parity pages. Shared CSS1-spacing/CSS2-page opt-ins, upstream and compile-disabled variants are covered; D3D11 matches reference RGBA.
- `athena_css3_lists_smoke`, `athena_css3_lists_disabled_smoke`, `athena_css3_lists_pixel_smoke`, `athena_css3_lists_d3d11_smoke` — 59 predefined counter styles, 206 oracle cases, custom descriptors, `counter-set`, reversed/signed list starts, string/custom markers and transparent-text geometry. The compile-disabled target returns `NOT_COMPILED`; browser pixel evidence covers geometry, exact glyph sequences are checked in binary tests, and D3D11 matches reference RGBA.
- `athena_css3_content_smoke`, `athena_css3_content_disabled_smoke`, `athena_css3_content_pixel_smoke`, `athena_css3_content_d3d11_smoke` — named strings, `content()`/`string()`, exact generated ownership and glyph ranges, preorder sibling lookup, transparent-text block geometry, independent switches and D3D11/reference parity.
- `athena_css3_table_display_smoke`, `athena_css3_table_display_pixel_smoke`, `athena_css3_table_display_d3d11_smoke` — shared Display3/CSS2-table records, all internal mappings, cross-profile layout/paint equality, fixed row-group/caption geometry and Brave pixels. Existing Display3 and CSS2-table disabled executables also reject the shared package.
- `athena_css3_writing_smoke`, `athena_css3_writing_disabled_smoke`, `athena_css3_writing_pixel_smoke`, `athena_css3_writing_d3d11_smoke` — inherited writing-mode records, vertical-lr/rl block flow, orientation/combine/bidi state, exact glyph geometry, compile/runtime switches and D3D11/reference parity.
- `athena_css3_ruby_smoke`, `athena_css3_ruby_disabled_smoke`, `athena_css3_ruby_pixel_smoke`, `athena_css3_ruby_d3d11_smoke` — explicit/implicit Ruby bases, bounded pairing, positions, merge/span/overhang records, exact content distribution, Brave pixels and D3D11/reference parity.
- `athena_css3_logical_smoke`, `athena_css3_logical_disabled_smoke`, `athena_css3_logical_pixel_smoke`, `athena_css3_logical_d3d11_smoke` — six logical dimensions, Writing Modes, Q4 percentages/calc, physical/logical cascade, exact geometry, Brave pixels and D3D11/reference parity.
- `athena_css3_logical_edges_smoke`, `athena_css3_logical_edges_disabled_smoke`, `athena_css3_logical_edges_pixel_smoke`, `athena_css3_logical_edges_d3d11_smoke` — 19 logical margin/padding/inset properties, shorthands, LTR/RTL, vertical flow correction, Brave pixels and D3D11/reference parity.
- `athena_css3_logical_borders_smoke`, `athena_css3_logical_borders_disabled_smoke`, `athena_css3_logical_borders_pixel_smoke`, `athena_css3_logical_borders_d3d11_smoke` — all 24 logical border width/style/color properties, shorthands, RTL/cascade, exact core geometry, bounded Brave antialias comparison and zero-radius D3D11/reference parity.
- `athena_css3_logical_radius_smoke`, `athena_css3_logical_radius_disabled_smoke`, `athena_css3_logical_radius_pixel_smoke`, `athena_css3_logical_radius_d3d11_smoke` — four logical corners, elliptical/percentage/calc values, vertical physical axes, source-order cascade, bounded Brave antialias comparison and explicit nonzero-radius D3D11 rejection.
- `athena_css3_logical_keywords_smoke`, `athena_css3_logical_keywords_disabled_smoke`, `athena_css3_logical_keywords_pixel_smoke`, `athena_css3_logical_keywords_d3d11_smoke` — all eight logical float/clear/text-align/caption-side keywords, containing-block mapping, vertical float bounds, empty inline-block baseline, exact Brave pixels and D3D11/reference parity.
- `athena_pmr_string_smoke` — C++11 PMR string SSO, contiguous resource growth, aliases, mutations, lookup, and bounded errors.
- `athena_pmr_string_disabled_smoke` — physical PMR string feature removal.

VS2019, VS2022, and VS2026 additionally include:

- `athena_implementation_cpp20`;
- `athena_cpp20_smoke` — C++20 consumer + C++11 implementation;
- `athena_cpp20_single_smoke` — implementation-as-C++20;
- `athena_conformance`;
- `athena_stress`;
- `athena_profiler`;
- `athena_bake` — C++20 offline package builder;
- `athena_bake_cli_smoke` — real CLI determinism and package integration tests;
- `athena_multi_document_cli_smoke` — shared-source, canonical document, and navigation integration tests;
- `athena_resource_cli_smoke` — resource modes, deterministic sidecars, graphs, and external callbacks;
- `athena_unknown_sections_cpp20_smoke` — unknown-section compatibility on C++20;
- `athena_golden_rebuild_smoke` — byte-identical golden regeneration through the real baker;
- `athena_semantic_cpp20_smoke` — C++20 semantic traversal and lookup;
- `athena_semantic_bake_smoke` — deterministic two-document semantic baking and malformed-input rejection;
- `athena_stream_cpp20_smoke` — C++20 bounded residency and range tests;
- `athena_stream_bake_smoke` — deterministic main/sidecar streaming output;
- `athena_layout_cpp20_smoke` — C++20 layout consumer and `char8_t` adapter;
- `athena_layout_bake_smoke` — deterministic layout output, environment variants, and invalid-input rejection;
- `athena_paint_cpp20_smoke` — C++20 display-list consumer and `char8_t` adapter;
- `athena_paint_bake_smoke` — deterministic paint output, resource variants, and invalid-input rejection;
- `athena_reference_offscreen_cpp20_smoke` — C++20 reference rendering and `char8_t` interop;
- `athena_reference_text_cpp20_smoke` — C++20 text primitive output;
- `athena_reference_image_cpp20_smoke` — C++20 embedded image and blending output;
- `athena_reference_image_bake_smoke` — real baker integration and malformed-image rejection;
- `athena_d3d11_offscreen_cpp20_smoke` — C++20 D3D11/WARP and reference parity;
- `athena_source_to_pixel_cpp20_smoke` — C++20 source-to-pixel output and `char8_t` interop;
- `athena_source_to_pixel_bake_smoke` — repeated/reverse-order real baker integration and two-read loading.
- `athena_zoom_smoke`, `athena_zoom_cpp11_smoke`, and `athena_zoom_cpp20_smoke` — exact precomputed zoom variants and identity checks.
- `athena_zoom_d3d11_smoke` — D3D11/reference parity for fractional and maximum zoom.
- `athena_zoom_session_smoke` — independent sessions, repeated lookup, and bounded switching.
- `athena_zoom_controls_smoke` — the measured 19-step ladder and repeat model.
- `athena_zoom_wrapping_smoke` — transparent-text reflow at 100% and 125%.
- `athena_zoom_bake_smoke` — repeated, reversed-percent, and CRLF package determinism.
- `athena_html10_cpp20_smoke` — C++20 HTML 1.0 consumer and `char8_t` interop.
- `athena_html10_bake_smoke` — deterministic HTML 1.0 baking, rejection cases, Latin-1, old-style documents, and two-document navigation.
- `athena_shared_strings_cpp20_smoke` — C++20 shared-string consumer and `char8_t` interop.
- `athena_shared_strings_bake_smoke` — huge streamed strings, collision/determinism checks, lookup timing, lease blocking, eviction, and fixed session memory.
- `athena_from_memory_cpp20_smoke` — independent/reordered multi-document sessions, shared resources, external I/O, `char8_t`, growth callbacks, and bounded streamed text.
- `athena_from_memory_fixed_cpp20_smoke` — the same advanced scenarios with compile-time reallocation disabled and bounded caller storage.
- `athena_html20_cpp20_smoke` — C++20 HTML 2.0 FORM consumer and `char8_t` interoperability.
- `athena_html20_bake_smoke` — deterministic HTML 2.0 packages, DTD variants, whitespace boundaries, and 26 rejection cases.
- `athena_html32_cpp20_smoke` — C++20 HTML 3.2 table/FORM consumer and `char8_t` interoperability.
- `athena_html32_bake_smoke` — deterministic HTML 3.2 packages, table/legacy rejection cases, and 26 invalid documents.
- `athena_html401_cpp20_smoke` — C++20 HTML 4.01 consumer for all three profiles and exact RGBA8 output.
- `athena_html401_bake_smoke` — deterministic three-profile builds, reordered/CRLF inputs, and 38 invalid documents.
- `athena_xhtml_cpp20_smoke` — C++20 XHTML consumer for all four profiles and exact RGBA8 output.
- `athena_xhtml_bake_smoke` — deterministic four-profile builds, reordered/CRLF inputs, explicit empty ends, optional-attributes positive coverage, and 60 invalid documents.
- `athena_html50_cpp20_smoke` — C++20 HTML 5.0 parser/tree consumer and exact RGBA8 output.
- `athena_html50_bake_smoke` — deterministic HTML 5.0 packages, reordered/CRLF inputs, recovery, and malformed UTF-8/NUL rejection.
- `athena_html50_forms_cpp20_smoke` — C++20 initial-form consumer and `char8_t` interoperability through the shared header.
- `athena_html50_forms_bake_smoke` — repeated, reversed-manifest, and CRLF-identical form package builds.
- `athena_html50_values_cpp20_smoke` — C++20 advanced-value consumer through the shared C99 API.
- `athena_html50_values_bake_smoke` — deterministic advanced-value package builds with reordered and CRLF sources.
- `athena_html50_constraints_cpp20_smoke` — C++20 basic-constraint consumer and shared state dump.
- `athena_html50_constraints_bake_smoke` — repeated, reversed-manifest, and CRLF-identical constraint package builds.
- `athena_html50_pattern_cpp20_smoke` — C++20 bounded-pattern consumer and shared state dump.
- `athena_html50_pattern_bake_smoke` — repeated, reversed-manifest, and CRLF-identical pattern package builds.
- `athena_html50_activated_cpp20_smoke` — C++20 activated-form consumer and request dump.
- `athena_html50_activated_bake_smoke` — repeated, reversed-manifest, and CRLF-identical activated-form package builds.
- `athena_html50_snapshot_cpp20_smoke` — C++20 caller-snapshot consumer and request dump.
- `athena_html50_snapshot_bake_smoke` — repeated, reversed-manifest, and CRLF-identical snapshot package builds.
- `athena_html50_controls_cpp20_smoke` — C++20 control-layout consumer and RGBA checks.
- `athena_html50_controls_bake_smoke` — repeated, reversed-manifest, and CRLF-identical control package builds.
- `athena_html50_media_cpp20_smoke` — C++20 media source/resource consumer through the shared C99 API.
- `athena_html50_media_bake_smoke` — repeated, reversed-manifest, and CRLF-identical package and sidecar builds.
- `athena_pmr_string_cpp20_smoke` — C++20 `std::pmr::string` differential behavior, `char8_t`, `starts_with`, `ends_with`, and `contains`.

Project references connect each consumer to the appropriate implementation library. C++20 projects use `/std:c++20`, `/utf-8`, and `/Zc:__cplusplus`, matching the CMake language-mode checks. `athena_conformance` links `athena_implementation_bake_cpp11` plus system `user32`, `gdi32`, and `windowscodecs` for its interactive visual comparison.

## Generate into the build directory

```bat
rem Generate build/ide/<version>/athena.sln for every IDE
ide\vs\generate_all.bat
```

For one IDE:

```bat
ide\vs\vs22\generate.bat
```

A custom solution directory is also supported:

```bat
ide\vs\vs22\generate.bat D:\work\athena-vs22
```

Regardless of the solution directory, compiled output is written to the repository's `build/ide/vs22` directory.

## Regenerate committed solutions

```bat
ide\vs\generate_committed.bat
```

This command rewrites `.sln/.vcxproj` files under `ide/vs/vsXX`. Verify the resulting changes with a build before committing them.

`ide/vs/common/Generate-NativeSolution.ps1` is the shared generator for v120/v141/v142/v143/v145. VS2013 uses the same native generator, so the absence of VS2013 support in newer CMake versions does not affect this workflow.

## Generate, rebuild, and run applications

```bat
ide\vs\verify_all.bat
```

Or run one IDE:

```bat
ide\vs\vs13\verify.bat
ide\vs\vs17\verify.bat
ide\vs\vs19\verify.bat
ide\vs\vs22\verify.bat
ide\vs\vs26\verify.bat
```

To verify a committed solution without regenerating it, call `Invoke-NativeVerify.ps1` with `-SolutionDir ide\vs\<version>`.

Coverage:

- VS2013: `Debug/Release × Win32/x64`, 308 unique test executables per configuration, plus two shared-package disabled invocations.
- VS2017: x64 Debug, 308 unique core test executables, plus two shared-package disabled invocations.
- VS2019/2022/2026: x64 Debug Rebuild and all registered core/tool/application test executables. The `athena_bake` tool is also built and exercised by its integration tests.

## Requirements

- Windows PowerShell for generation and native verification.
- MSBuild, selected through `vswhere` for VS2017–VS2026.
- VS2013 `vcvarsall.bat` for v120.
- CMake is not required for native solutions; the root CMake workflow remains available independently.

The VS2013 root is detected through `VS120COMNTOOLS` or set explicitly:

```bat
set ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0
ide\vs\vs13\verify.bat
```

For VS2026, `Invoke-NativeVerify.ps1` first queries `vswhere`. If that query does not enumerate the installation, it uses the standard `18\Community` or `18\BuildTools` `MSBuild\Current\Bin\MSBuild.exe` path and prints the selected fallback. The direct committed-solution build and the complete native runner are both exercised during verification.

Generated object and output directories are not committed. The `.sln/.vcxproj` files themselves are intentionally included in the repository.
