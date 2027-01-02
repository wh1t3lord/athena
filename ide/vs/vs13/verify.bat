@echo off
setlocal
for %%I in ("%~dp0..\..\..") do set "ATHENA_ROOT=%%~fI"
call "%~dp0generate.bat" %* || exit /b 1
@echo off
set "ATHENA_BUILD=%ATHENA_ROOT%\build\ide\vs13"
if not "%~1"=="" set "ATHENA_BUILD=%~f1"
set "ATHENA_OUTPUT=%ATHENA_ROOT%\build\ide\vs13"
if not defined ATHENA_VS13_ROOT (
    if defined VS120COMNTOOLS (
        for %%I in ("%VS120COMNTOOLS%..\..") do set "ATHENA_VS13_ROOT=%%~fI"
    ) else if exist "D:\Program Files (x86)\Microsoft Visual Studio 12.0\VC\vcvarsall.bat" (
        set "ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0"
    ) else if exist "C:\Program Files (x86)\Microsoft Visual Studio 12.0\VC\vcvarsall.bat" (
        set "ATHENA_VS13_ROOT=C:\Program Files (x86)\Microsoft Visual Studio 12.0"
    )
)
if not defined ATHENA_VS13_ROOT (
    echo VS2013 was not found. Set ATHENA_VS13_ROOT to its installation directory.>&2
    exit /b 1
)
call "%ATHENA_VS13_ROOT%\VC\vcvarsall.bat" x86 || exit /b 1
for %%P in (Win32 x64) do (
    for %%C in (Debug Release) do (
        msbuild "%ATHENA_BUILD%\athena.sln" /nologo /m:4 /p:Configuration=%%C /p:Platform=%%P || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_c99_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_cpp11_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_fixed_memory_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_monotonic_memory_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_fixed_vector_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_growth_vector_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_inplace_span_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_chunked_vector_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_container_counters_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_memory_stress_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_offset_allocator_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_offset_allocator_model_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_streaming_policy_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_cpu_stream_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_gpu_stream_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_package_directory_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_package_loader_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_bake_writer_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_document_manifest_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_resource_graph_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_compatibility_smoke.exe" "%ATHENA_ROOT%\tests\cases\000031_compatibility\golden\single-document-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_unknown_sections_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000031_compatibility\golden\single-document-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_semantic_smoke.exe" "%ATHENA_ROOT%\tests\cases\000034_semantic_image\golden\semantic-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_semantic_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000034_semantic_image\golden\semantic-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_stream_smoke.exe" "%ATHENA_ROOT%\tests\cases\000036_semantic_stream\golden\stream-v1.athb" "%ATHENA_ROOT%\tests\cases\000036_semantic_stream\golden\stream-v1.athb.chunks" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_stream_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000036_semantic_stream\golden\stream-v1.athb" "%ATHENA_ROOT%\tests\cases\000034_semantic_image\golden\semantic-v1.athb" "%ATHENA_ROOT%\tests\cases\000036_semantic_stream\golden\stream-v1.athb.chunks" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_layout_smoke.exe" "%ATHENA_ROOT%\tests\cases\000038_layout_image\golden\layout-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_layout_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000038_layout_image\golden\layout-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_paint_smoke.exe" "%ATHENA_ROOT%\tests\cases\000040_paint_frame\golden\paint-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_paint_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000040_paint_frame\golden\paint-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_reference_offscreen_smoke.exe" "%ATHENA_ROOT%\tests\cases\000040_paint_frame\golden\paint-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_reference_text_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000043_reference_text\golden\text-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_reference_image_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000044_reference_image\golden\image-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_reference_clips_smoke.exe" "%ATHENA_ROOT%\tests\cases\000040_paint_frame\golden\paint-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_reference_clips_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000040_paint_frame\golden\paint-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_d3d11_offscreen_smoke.exe" "%ATHENA_ROOT%\tests\cases\000040_paint_frame\golden\paint-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_source_to_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_zoom_smoke.exe" "%ATHENA_ROOT%\tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb" 25 || exit /b 1
        for %%Z in (50 75 100 125 150 200 250 300 400 500) do "%ATHENA_OUTPUT%\out\%%P\%%C\athena_zoom_smoke.exe" "%ATHENA_ROOT%\tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb" %%Z || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_zoom_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_zoom_session_smoke.exe" "%ATHENA_ROOT%\tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_zoom_wrapping_smoke.exe" "%ATHENA_ROOT%\tests\cases\000061_zoom_wrapping\golden\wrapping-v1.athb" 100 - || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_zoom_wrapping_smoke.exe" "%ATHENA_ROOT%\tests\cases\000061_zoom_wrapping\golden\wrapping-v1.athb" 125 - || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_zoom_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb" 500 || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_feature_registry_smoke.exe" --self-test || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_feature_registry_smoke.exe" --all "%ATHENA_ROOT%\tests" standards\feature-cases.txt || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html10_smoke.exe" "%ATHENA_ROOT%\tests\cases\001157_html10_draft\golden\html10-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html10_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001157_html10_draft\golden\html10-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_shared_strings_smoke.exe" "%ATHENA_ROOT%\tests\cases\001158_shared_strings\golden\shared-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_shared_strings_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001158_shared_strings\golden\shared-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_from_memory_smoke.exe" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\input\index.html" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\input\site.css" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_from_memory_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\input\index.html" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\input\site.css" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_from_memory_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_from_memory_fixed_smoke.exe" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\input\index.html" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\input\site.css" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html20_smoke.exe" "%ATHENA_ROOT%\tests\cases\001160_html20_forms\golden\forms-v1.athb" "%ATHENA_ROOT%\tests\cases\001160_html20_forms\golden\fallback-v1.athb" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html20_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001160_html20_forms\golden\forms-v1.athb" "%ATHENA_ROOT%\tests\cases\001160_html20_forms\golden\fallback-v1.athb" "%ATHENA_ROOT%\tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html20_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html32_smoke.exe" "%ATHENA_ROOT%\tests\cases\001161_html32_tables\golden\tables-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html32_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001161_html32_tables\golden\tables-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html32_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html401_smoke.exe" "%ATHENA_ROOT%\tests\cases\001162_html401_profiles\golden\strict-v1.athb" "%ATHENA_ROOT%\tests\cases\001162_html401_profiles\golden\transitional-v1.athb" "%ATHENA_ROOT%\tests\cases\001162_html401_profiles\golden\frameset-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html401_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001162_html401_profiles\golden\strict-v1.athb" "%ATHENA_ROOT%\tests\cases\001162_html401_profiles\golden\transitional-v1.athb" "%ATHENA_ROOT%\tests\cases\001162_html401_profiles\golden\frameset-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html401_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_xhtml_smoke.exe" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\strict-v1.athb" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\transitional-v1.athb" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\frameset-v1.athb" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\xhtml11-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_xhtml_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\strict-v1.athb" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\transitional-v1.athb" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\frameset-v1.athb" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\xhtml11-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_xhtml_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001168_xhtml_profiles\golden\strict-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_smoke.exe" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\index-v1.athb" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\implied-v1.athb" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\recovery-v1.athb" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\tokens-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\index-v1.athb" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\implied-v1.athb" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\recovery-v1.athb" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\tokens-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001169_html50_parser\golden\index-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_forms_smoke.exe" "%ATHENA_ROOT%\tests\cases\001170_html50_forms\golden\forms-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_forms_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001170_html50_forms\golden\forms-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_forms_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001170_html50_forms\golden\forms-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_values_smoke.exe" "%ATHENA_ROOT%\tests\cases\001171_html50_input_values\golden\values-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_values_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001171_html50_input_values\golden\values-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html51_temporal_smoke.exe" "%ATHENA_ROOT%\tests\cases\001181_html51_temporal\golden\temporal-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html51_temporal_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001181_html51_temporal\golden\temporal-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html52_delta_smoke.exe" "%ATHENA_ROOT%\tests\cases\001182_html52_delta\golden\delta-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html52_delta_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001182_html52_delta\golden\delta-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html53_delta_smoke.exe" "%ATHENA_ROOT%\tests\cases\001183_html53_delta\golden\delta-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html53_delta_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001183_html53_delta\golden\delta-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_dom_mutation_smoke.exe" "%ATHENA_ROOT%\tests\cases\001184_dom_mutations\golden\mutations-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_dom_mutation_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001184_dom_mutations\golden\mutations-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_dom_mutation_fixed_smoke.exe" "%ATHENA_ROOT%\tests\cases\001184_dom_mutations\golden\mutations-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_comment_smoke.exe" "%ATHENA_ROOT%\tests\cases\001185_html50_comments\golden\comment-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_comment_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001185_html50_comments\golden\comment-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_document_smoke.exe" "%ATHENA_ROOT%\tests\cases\001187_html50_document_nodes\golden\document-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_document_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001187_html50_document_nodes\golden\document-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_constraints_smoke.exe" "%ATHENA_ROOT%\tests\cases\001172_html50_constraints\golden\constraints-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_constraints_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001172_html50_constraints\golden\constraints-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_constraints_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001172_html50_constraints\golden\constraints-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_pattern_smoke.exe" "%ATHENA_ROOT%\tests\cases\001173_html50_pattern\golden\pattern-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_pattern_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001173_html50_pattern\golden\pattern-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_pattern_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001173_html50_pattern\golden\pattern-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_activated_smoke.exe" "%ATHENA_ROOT%\tests\cases\001174_html50_activated_forms\golden\activated-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_activated_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001174_html50_activated_forms\golden\activated-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_activated_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001174_html50_activated_forms\golden\activated-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_snapshot_smoke.exe" "%ATHENA_ROOT%\tests\cases\001175_html50_form_snapshots\golden\snapshots-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_snapshot_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001175_html50_form_snapshots\golden\snapshots-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_snapshot_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001175_html50_form_snapshots\golden\snapshots-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_controls_smoke.exe" "%ATHENA_ROOT%\tests\cases\001176_html50_controls\golden\controls-v1.athb" "%ATHENA_ROOT%\tests\cases\001174_html50_activated_forms\golden\activated-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_controls_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001176_html50_controls\golden\controls-v1.athb" "%ATHENA_ROOT%\tests\cases\001174_html50_activated_forms\golden\activated-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_controls_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001176_html50_controls\golden\controls-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_controls_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001176_html50_controls\golden\controls-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_media_smoke.exe" "%ATHENA_ROOT%\tests\cases\001177_html50_media\golden\media-v1.athb" "%ATHENA_ROOT%\tests\cases\001174_html50_activated_forms\golden\activated-v1.athb" "%ATHENA_ROOT%\tests\cases\001177_html50_media\input" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_media_cpp11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001177_html50_media\golden\media-v1.athb" "%ATHENA_ROOT%\tests\cases\001174_html50_activated_forms\golden\activated-v1.athb" "%ATHENA_ROOT%\tests\cases\001177_html50_media\input" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_html50_media_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001177_html50_media\golden\media-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_pmr_string_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_pmr_string_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_json_sax_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_json_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_json_stream_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_json_fixed_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_json_serialize_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_json_external_default_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_color_smoke.exe" "%ATHENA_ROOT%\tests\cases\001191_css1_color\golden\color-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_color_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001191_css1_color\golden\color-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_background_smoke.exe" "%ATHENA_ROOT%\tests\cases\001192_css1_background\golden\background-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_background_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001192_css1_background\golden\background-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_position_smoke.exe" "%ATHENA_ROOT%\tests\cases\001193_css1_background_position\golden\position-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_position_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001193_css1_background_position\golden\position-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_shorthand_smoke.exe" "%ATHENA_ROOT%\tests\cases\001194_css1_background_shorthand\golden\shorthand-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_shorthand_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001194_css1_background_shorthand\golden\shorthand-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_spacing_smoke.exe" "%ATHENA_ROOT%\tests\cases\001195_css1_text_spacing\golden\spacing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_spacing_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001195_css1_text_spacing\golden\spacing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_decoration_smoke.exe" "%ATHENA_ROOT%\tests\cases\001196_css1_text_decoration\golden\decoration-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_decoration_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001196_css1_text_decoration\golden\decoration-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_transform_smoke.exe" "%ATHENA_ROOT%\tests\cases\001197_css1_text_transform\golden\transform-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_transform_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001197_css1_text_transform\golden\transform-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_align_smoke.exe" "%ATHENA_ROOT%\tests\cases\001198_css1_text_align\golden\align-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_align_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001198_css1_text_align\golden\align-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_indent_smoke.exe" "%ATHENA_ROOT%\tests\cases\001199_css1_text_indent\golden\indent-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_indent_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001199_css1_text_indent\golden\indent-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_vertical_smoke.exe" "%ATHENA_ROOT%\tests\cases\001200_css1_vertical_align\golden\vertical-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_vertical_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001200_css1_vertical_align\golden\vertical-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_margin_smoke.exe" "%ATHENA_ROOT%\tests\cases\001201_css1_margins\golden\margins-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_margin_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001201_css1_margins\golden\margins-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_padding_smoke.exe" "%ATHENA_ROOT%\tests\cases\001202_css1_padding\golden\padding-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_padding_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001202_css1_padding\golden\padding-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_border_smoke.exe" "%ATHENA_ROOT%\tests\cases\001203_css1_border_width\golden\border-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_border_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001203_css1_border_width\golden\border-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_border_color_smoke.exe" "%ATHENA_ROOT%\tests\cases\001204_css1_border_color\golden\colors-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_border_color_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001204_css1_border_color\golden\colors-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_border_style_smoke.exe" "%ATHENA_ROOT%\tests\cases\001205_css1_border_style\golden\styles-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_border_style_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001205_css1_border_style\golden\styles-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_border_shorthand_smoke.exe" "%ATHENA_ROOT%\tests\cases\001206_css1_border_shorthand\golden\shorthand-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_border_shorthand_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001206_css1_border_shorthand\golden\shorthand-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_display_smoke.exe" "%ATHENA_ROOT%\tests\cases\001207_css1_display\golden\display-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_display_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001207_css1_display\golden\display-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_float_smoke.exe" "%ATHENA_ROOT%\tests\cases\001208_css1_float_clear\golden\float-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_float_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001208_css1_float_clear\golden\float-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_list_style_smoke.exe" "%ATHENA_ROOT%\tests\cases\001209_css1_list_style\golden\list-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_list_style_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001209_css1_list_style\golden\list-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_box_smoke.exe" "%ATHENA_ROOT%\tests\cases\001210_css1_box_whitespace\golden\box-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_box_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001210_css1_box_whitespace\golden\box-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_white_space_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001210_css1_box_whitespace\golden\box-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_cascade_smoke.exe" "%ATHENA_ROOT%\tests\cases\001211_css1_cascade\golden\cascade-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_cascade_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001211_css1_cascade\golden\cascade-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_pseudo_smoke.exe" "%ATHENA_ROOT%\tests\cases\001212_css1_pseudo\golden\link-v1.athb" "%ATHENA_ROOT%\tests\cases\001212_css1_pseudo\golden\visited-v1.athb" "%ATHENA_ROOT%\tests\cases\001212_css1_pseudo\golden\active-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css1_pseudo_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001212_css1_pseudo\golden\link-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_selectors_smoke.exe" "%ATHENA_ROOT%\tests\cases\001214_css2_selectors\golden\idle-v1.athb" "%ATHENA_ROOT%\tests\cases\001214_css2_selectors\golden\active-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_selectors_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001214_css2_selectors\golden\idle-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_origins_smoke.exe" "%ATHENA_ROOT%\tests\cases\001215_css2_cascade_origins\golden\origins-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_origins_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001215_css2_cascade_origins\golden\origins-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_text_smoke.exe" "%ATHENA_ROOT%\tests\cases\001216_css2_text\golden\text-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_text_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001216_css2_text\golden\text-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_position_smoke.exe" "%ATHENA_ROOT%\tests\cases\001217_css2_position\golden\position-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_position_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001217_css2_position\golden\position-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_sizing_smoke.exe" "%ATHENA_ROOT%\tests\cases\001218_css2_sizing\golden\sizing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_sizing_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001218_css2_sizing\golden\sizing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_tables_smoke.exe" "%ATHENA_ROOT%\tests\cases\001219_css2_tables\golden\tables-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_tables_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001219_css2_tables\golden\tables-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_content_smoke.exe" "%ATHENA_ROOT%\tests\cases\001220_css2_content\golden\content-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_content_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001220_css2_content\golden\content-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_outline_smoke.exe" "%ATHENA_ROOT%\tests\cases\001221_css2_outline_cursor\golden\outline-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_outline_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001221_css2_outline_cursor\golden\outline-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_pages_smoke.exe" "%ATHENA_ROOT%\tests\cases\001222_css2_pages\golden\pages-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_pages_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001222_css2_pages\golden\pages-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_aural_smoke.exe" "%ATHENA_ROOT%\tests\cases\001223_css2_aural\golden\aural-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_aural_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001223_css2_aural\golden\aural-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_acceptance_smoke.exe" "%ATHENA_ROOT%\tests\cases\001224_css2_acceptance\golden\float-position-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css21_delta_smoke.exe" "%ATHENA_ROOT%\tests\cases\001225_css21_delta\golden\delta-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css21_delta_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001225_css21_delta\golden\delta-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css21_list_font_smoke.exe" "%ATHENA_ROOT%\tests\cases\001226_css21_list_font\golden\ranges-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css21_list_font_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001226_css21_list_font\golden\ranges-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css21_table_content_smoke.exe" "%ATHENA_ROOT%\tests\cases\001227_css21_table_content\golden\table-content-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css21_table_content_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001227_css21_table_content\golden\table-content-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css_syntax3_smoke.exe" "%ATHENA_ROOT%\tests\cases\001229_css_syntax3_tokens\golden\tokens-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css_syntax3_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001229_css_syntax3_tokens\golden\tokens-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css_values3_smoke.exe" "%ATHENA_ROOT%\tests\cases\001230_css_values3\golden\values-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css_values3_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001230_css_values3\golden\values-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css_namespaces3_smoke.exe" "%ATHENA_ROOT%\tests\cases\001231_css_namespaces3\golden\namespaces-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css_namespaces3_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001231_css_namespaces3\golden\namespaces-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css_grammar3_smoke.exe" "%ATHENA_ROOT%\tests\cases\001232_css_grammar3\golden\grammar-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css_grammar3_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001232_css_grammar3\golden\grammar-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_cascade_smoke.exe" "%ATHENA_ROOT%\tests\cases\001233_css3_cascade\golden\cascade-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_cascade_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001233_css3_cascade\golden\cascade-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_selectors3_smoke.exe" "%ATHENA_ROOT%\tests\cases\001234_selectors3\golden\selectors-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_selectors3_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001234_selectors3\golden\selectors-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_conditional3_smoke.exe" "%ATHENA_ROOT%\tests\cases\001235_conditional3\golden\conditional-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_conditional3_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001235_conditional3\golden\conditional-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_acceptance_smoke.exe" "%ATHENA_ROOT%\tests\cases\001236_css3_cascade_acceptance\golden\acceptance-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_color_smoke.exe" "%ATHENA_ROOT%\tests\cases\001237_css3_color\golden\color-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_color_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001237_css3_color\golden\color-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_background_smoke.exe" "%ATHENA_ROOT%\tests\cases\001238_css3_background\golden\background-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_background_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001238_css3_background\golden\background-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_background_clip_smoke.exe" "%ATHENA_ROOT%\tests\cases\001238_css3_background\golden\background-clip-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_borders_smoke.exe" "%ATHENA_ROOT%\tests\cases\001239_css3_borders\golden\borders-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_borders_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001239_css3_borders\golden\borders-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_borders_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001239_css3_borders\golden\upstream-shadow-v1.athb" shadow || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_borders_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001239_css3_borders\golden\upstream-clip-v1.athb" clip || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_visual_acceptance_smoke.exe" "%ATHENA_ROOT%\tests\cases\001240_css3_visual_acceptance\golden\acceptance-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fonts_smoke.exe" "%ATHENA_ROOT%\tests\cases\001241_css3_fonts\golden\fonts-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fonts_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001241_css3_fonts\golden\fonts-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fonts_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001241_css3_fonts\golden\upstream-kerning-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_text_smoke.exe" "%ATHENA_ROOT%\tests\cases\001242_css3_text\golden\text-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_text_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001242_css3_text\golden\text-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_text_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001242_css3_text\golden\upstream-tab-v1.athb" "%ATHENA_ROOT%\tests\cases\001242_css3_text\golden\upstream-nowrap-v1.athb" "%ATHENA_ROOT%\tests\cases\001242_css3_text\golden\upstream-inline-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_text_decor_smoke.exe" "%ATHENA_ROOT%\tests\cases\001243_css3_text_decor\golden\decor-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_text_decor_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001243_css3_text_decor\golden\decor-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_text_decor_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001243_css3_text_decor\golden\upstream-color-v1.athb" "%ATHENA_ROOT%\tests\cases\001243_css3_text_decor\golden\upstream-multiple-v1.athb" "%ATHENA_ROOT%\tests\cases\001243_css3_text_decor\golden\upstream-emphasis-v1.athb" "%ATHENA_ROOT%\tests\cases\001243_css3_text_decor\golden\upstream-shadow-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_box_smoke.exe" "%ATHENA_ROOT%\tests\cases\001244_css3_box\golden\box-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_box_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001244_css3_box\golden\box-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_box_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001244_css3_box\golden\upstream-margin-v1.athb" "%ATHENA_ROOT%\tests\cases\001244_css3_box\golden\upstream-padding-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_sizing_smoke.exe" "%ATHENA_ROOT%\tests\cases\001245_css3_sizing\golden\sizing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_sizing_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001245_css3_sizing\golden\sizing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_sizing_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001245_css3_sizing\golden\upstream-border-v1.athb" "%ATHENA_ROOT%\tests\cases\001245_css3_sizing\golden\upstream-content-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_display_smoke.exe" "%ATHENA_ROOT%\tests\cases\001246_css3_display\golden\display-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_display_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001246_css3_display\golden\display-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_display_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001246_css3_display\golden\upstream-contents-v1.athb" "%ATHENA_ROOT%\tests\cases\001246_css3_display\golden\upstream-contents-ref-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_inline_smoke.exe" "%ATHENA_ROOT%\tests\cases\001247_css3_inline\golden\inline-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_inline_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001247_css3_inline\golden\inline-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_inline_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001247_css3_inline\golden\upstream-baseline-v1.athb" "%ATHENA_ROOT%\tests\cases\001247_css3_inline\golden\upstream-baseline-ref-v1.athb" "%ATHENA_ROOT%\tests\cases\001247_css3_inline\golden\upstream-br-v1.athb" "%ATHENA_ROOT%\tests\cases\001247_css3_inline\golden\upstream-br-ref-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_inline_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001247_css3_inline\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\inline3-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_position_smoke.exe" "%ATHENA_ROOT%\tests\cases\001248_css3_position\golden\position-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_position_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001248_css3_position\golden\position-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_position_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001248_css3_position\golden\upstream-relative-v1.athb" "%ATHENA_ROOT%\tests\cases\001248_css3_position\golden\upstream-relative-ref-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_position_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001248_css3_position\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\position3-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_overflow_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_overflow_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001249_css3_overflow\golden\overflow-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_overflow_package_smoke.exe" "%ATHENA_ROOT%\tests\cases\001249_css3_overflow\golden\overflow-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_overflow_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001249_css3_overflow\golden\upstream-clip-margin-v1.athb" "%ATHENA_ROOT%\tests\cases\001249_css3_overflow\golden\upstream-clip-margin-ref-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_overflow_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001249_css3_overflow\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\overflow3-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_overflow_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001249_css3_overflow\golden\d3d-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fragmentation_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fragmentation_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001250_css3_fragmentation\golden\fragmentation-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fragmentation_package_smoke.exe" "%ATHENA_ROOT%\tests\cases\001250_css3_fragmentation\golden\fragmentation-v1.athb" "%ATHENA_ROOT%\tests\cases\001250_css3_fragmentation\golden\paged-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fragmentation_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001250_css3_fragmentation\golden\upstream-inline-v1.athb" "%ATHENA_ROOT%\tests\cases\001250_css3_fragmentation\golden\upstream-inline-ref-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fragmentation_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001250_css3_fragmentation\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\fragmentation3-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_fragmentation_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001250_css3_fragmentation\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_lists_smoke.exe" "%ATHENA_ROOT%\tests\cases\001251_css3_lists\input\predefined-oracle.txt" "%ATHENA_ROOT%\tests\cases\001251_css3_lists\golden\custom-v1.athb" "%ATHENA_ROOT%\tests\cases\001251_css3_lists\golden\lists-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_lists_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_lists_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001251_css3_lists\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\lists3-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_lists_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001251_css3_lists\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_content_smoke.exe" "%ATHENA_ROOT%\tests\cases\001252_css3_content\golden\content-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_content_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_content_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001252_css3_content\golden\content-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\content3-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_content_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001252_css3_content\golden\content-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_table_display_smoke.exe" "%ATHENA_ROOT%\tests\cases\001253_css3_table_display\golden\shared-v1.athb" "%ATHENA_ROOT%\tests\cases\001219_css2_tables\golden\tables-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_table_display_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001253_css3_table_display\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\table-display-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_table_display_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001253_css3_table_display\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_display_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001253_css3_table_display\golden\shared-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css2_tables_disabled_smoke.exe" "%ATHENA_ROOT%\tests\cases\001253_css3_table_display\golden\shared-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_writing_smoke.exe" "%ATHENA_ROOT%\tests\cases\001254_css3_writing\golden\writing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_writing_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_writing_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001254_css3_writing\golden\writing-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\writing3-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_writing_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001254_css3_writing\golden\writing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_ruby_smoke.exe" "%ATHENA_ROOT%\tests\cases\001255_css3_ruby\golden\ruby-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_ruby_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_ruby_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001255_css3_ruby\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\ruby1-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_ruby_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001255_css3_ruby\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_smoke.exe" "%ATHENA_ROOT%\tests\cases\001261_css3_logical_size\golden\logical-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001261_css3_logical_size\golden\logical-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\logical1-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001261_css3_logical_size\golden\logical-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_edges_smoke.exe" "%ATHENA_ROOT%\tests\cases\001262_css3_logical_edges\golden\edges-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_edges_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_edges_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001262_css3_logical_edges\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\logical1-edges-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_edges_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001262_css3_logical_edges\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_borders_smoke.exe" "%ATHENA_ROOT%\tests\cases\001263_css3_logical_borders\golden\borders-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_borders_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_borders_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001263_css3_logical_borders\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\logical1-borders-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_borders_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001263_css3_logical_borders\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_radius_smoke.exe" "%ATHENA_ROOT%\tests\cases\001264_css3_logical_radius\golden\radius-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_radius_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_radius_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001264_css3_logical_radius\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\logical1-radius-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_radius_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001264_css3_logical_radius\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_keywords_smoke.exe" "%ATHENA_ROOT%\tests\cases\001265_css3_logical_keywords\golden\keywords-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_keywords_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_keywords_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001265_css3_logical_keywords\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\logical1-keywords-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_logical_keywords_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001265_css3_logical_keywords\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flexbox_smoke.exe" "%ATHENA_ROOT%\tests\cases\001266_css3_flexbox\golden\core-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flexbox_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flexbox_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001266_css3_flexbox\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flexbox_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001266_css3_flexbox\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_items_smoke.exe" "%ATHENA_ROOT%\tests\cases\001267_css3_flex_items\golden\core-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_items_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_items_pixel_smoke.exe" "%ATHENA_ROOT%\tests\cases\001267_css3_flex_items\golden\pixel-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-items-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_items_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001267_css3_flex_items\golden\pixel-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_intrinsic_smoke.exe" "%ATHENA_ROOT%\tests\cases\001268_css3_flex_intrinsic\golden\intrinsic-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-intrinsic-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_intrinsic_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001268_css3_flex_intrinsic\golden\intrinsic-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_writing_smoke.exe" "%ATHENA_ROOT%\tests\cases\001269_css3_flex_writing\golden\writing-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-writing-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_writing_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001269_css3_flex_writing\golden\writing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_min_size_smoke.exe" "%ATHENA_ROOT%\tests\cases\001270_css3_flex_min_size\golden\min-size-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-min-size-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_min_size_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001270_css3_flex_min_size\golden\min-size-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_margins_smoke.exe" "%ATHENA_ROOT%\tests\cases\001271_css3_flex_margins\golden\margins-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-margins-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_margins_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001271_css3_flex_margins\golden\margins-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_vertical_margins_smoke.exe" "%ATHENA_ROOT%\tests\cases\001272_css3_flex_vertical_margins\golden\vertical-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-vertical-margins-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_vertical_margins_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001272_css3_flex_vertical_margins\golden\vertical-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_anonymous_smoke.exe" "%ATHENA_ROOT%\tests\cases\001273_css3_flex_anonymous\golden\anonymous-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-anonymous-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_anonymous_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001273_css3_flex_anonymous\golden\anonymous-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_baselines_smoke.exe" "%ATHENA_ROOT%\tests\cases\001274_css3_flex_baselines\golden\baselines-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-baselines-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_baselines_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001274_css3_flex_baselines\golden\baselines-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_static_position_smoke.exe" "%ATHENA_ROOT%\tests\cases\001275_css3_flex_static_position\golden\static-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-static-position-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_static_position_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001275_css3_flex_static_position\golden\static-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_scroll_smoke.exe" "%ATHENA_ROOT%\tests\cases\001276_css3_flex_scroll_min\golden\scroll-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-scroll-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_scroll_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001276_css3_flex_scroll_min\golden\scroll-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_content_basis_smoke.exe" "%ATHENA_ROOT%\tests\cases\001277_css3_flex_content_basis\golden\content-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-content-basis-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_content_basis_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001277_css3_flex_content_basis\golden\content-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_column_content_smoke.exe" "%ATHENA_ROOT%\tests\cases\001278_css3_flex_column_content\golden\column-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-column-content-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_column_content_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001278_css3_flex_column_content\golden\column-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_nested_content_smoke.exe" "%ATHENA_ROOT%\tests\cases\001279_css3_flex_nested_content\golden\nested-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-nested-content-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_nested_content_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001279_css3_flex_nested_content\golden\nested-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_inline_sequence_smoke.exe" "%ATHENA_ROOT%\tests\cases\001280_css3_flex_inline_sequence\golden\inline-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-inline-sequence-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_inline_sequence_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001280_css3_flex_inline_sequence\golden\inline-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_vertical_intrinsic_smoke.exe" "%ATHENA_ROOT%\tests\cases\001281_css3_flex_vertical_intrinsic\golden\vertical-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-vertical-intrinsic-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_vertical_intrinsic_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001281_css3_flex_vertical_intrinsic\golden\vertical-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_vertical_static_smoke.exe" "%ATHENA_ROOT%\tests\cases\001282_css3_flex_vertical_static\golden\static-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-vertical-static-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_vertical_static_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001282_css3_flex_vertical_static\golden\static-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_deep_inline_smoke.exe" "%ATHENA_ROOT%\tests\cases\001283_css3_flex_deep_inline\golden\deep-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\flexbox1-deep-inline-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_flex_deep_inline_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001283_css3_flex_deep_inline\golden\deep-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_explicit_smoke.exe" "%ATHENA_ROOT%\tests\cases\001284_css3_grid_explicit\golden\explicit-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-explicit-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_explicit_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001284_css3_grid_explicit\golden\explicit-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_spanning_smoke.exe" "%ATHENA_ROOT%\tests\cases\001285_css3_grid_spanning\golden\spanning-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-spanning-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_spanning_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001285_css3_grid_spanning\golden\spanning-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_named_smoke.exe" "%ATHENA_ROOT%\tests\cases\001286_css3_grid_named\golden\named-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-named-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_named_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001286_css3_grid_named\golden\named-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_implicit_smoke.exe" "%ATHENA_ROOT%\tests\cases\001287_css3_grid_implicit\golden\implicit-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-implicit-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_implicit_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001287_css3_grid_implicit\golden\implicit-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_order_smoke.exe" "%ATHENA_ROOT%\tests\cases\001288_css3_grid_order\golden\order-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-order-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_order_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001288_css3_grid_order\golden\order-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_fraction_smoke.exe" "%ATHENA_ROOT%\tests\cases\001289_css3_grid_fraction\golden\fraction-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-fraction-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_fraction_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001289_css3_grid_fraction\golden\fraction-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_repeat_smoke.exe" "%ATHENA_ROOT%\tests\cases\001290_css3_grid_repeat_minmax\golden\repeat-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-repeat-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_repeat_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001290_css3_grid_repeat_minmax\golden\repeat-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_intrinsic_smoke.exe" "%ATHENA_ROOT%\tests\cases\001291_css3_grid_intrinsic\golden\intrinsic-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-intrinsic-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_intrinsic_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001291_css3_grid_intrinsic\golden\intrinsic-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_alignment_smoke.exe" "%ATHENA_ROOT%\tests\cases\001292_css3_grid_alignment\golden\alignment-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-alignment-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_alignment_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001292_css3_grid_alignment\golden\alignment-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_auto_margins_smoke.exe" "%ATHENA_ROOT%\tests\cases\001293_css3_grid_auto_margins\golden\margins-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-auto-margins-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_auto_margins_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001293_css3_grid_auto_margins\golden\margins-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_baselines_smoke.exe" "%ATHENA_ROOT%\tests\cases\001294_css3_grid_baselines\golden\baselines-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-baselines-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_baselines_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001294_css3_grid_baselines\golden\baselines-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_writing_smoke.exe" "%ATHENA_ROOT%\tests\cases\001295_css3_grid_writing_modes\golden\writing-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-writing-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_writing_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001295_css3_grid_writing_modes\golden\writing-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_acceptance_smoke.exe" "%ATHENA_ROOT%\tests\cases\001296_css3_grid_acceptance\golden\acceptance-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-acceptance-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_acceptance_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001296_css3_grid_acceptance\golden\acceptance-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_upstream_smoke.exe" "%ATHENA_ROOT%\tests\cases\001297_css3_grid_upstream\golden\explicit-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-upstream-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_upstream_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001297_css3_grid_upstream\golden\explicit-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_vertical_baseline_smoke.exe" "%ATHENA_ROOT%\tests\cases\001298_css3_grid_vertical_baseline\golden\baseline-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\grid1-vertical-baseline-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_css3_grid_vertical_baseline_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001298_css3_grid_vertical_baseline\golden\baseline-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transform_translate_smoke.exe" "%ATHENA_ROOT%\tests\cases\001299_css3_transform_translate\golden\translate-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\transform-translate-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transform_translate_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transform_translate_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001299_css3_transform_translate\golden\translate-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transform_scale_smoke.exe" "%ATHENA_ROOT%\tests\cases\001300_css3_transform_scale\golden\scale-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\transform-scale-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transform_scale_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001300_css3_transform_scale\golden\scale-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transform_matrix_smoke.exe" "%ATHENA_ROOT%\tests\cases\001301_css3_transform_matrix\golden\matrix-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\transform-matrix-pixel.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transform_matrix_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001301_css3_transform_matrix\golden\matrix-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_animations_smoke.exe" "%ATHENA_ROOT%\tests\cases\001302_css3_animations\golden\animations-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\animations-0000.rgba" "%ATHENA_ROOT%\build\ide\vs13\animations-0250.rgba" "%ATHENA_ROOT%\build\ide\vs13\animations-0500.rgba" "%ATHENA_ROOT%\build\ide\vs13\animations-0750.rgba" "%ATHENA_ROOT%\build\ide\vs13\animations-1000.rgba" "%ATHENA_ROOT%\build\ide\vs13\animations-1250.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_animations_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_animations_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001302_css3_animations\golden\animations-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transitions_smoke.exe" "%ATHENA_ROOT%\tests\cases\001303_css3_transitions\golden\transitions-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\transitions-0000.rgba" "%ATHENA_ROOT%\build\ide\vs13\transitions-0250.rgba" "%ATHENA_ROOT%\build\ide\vs13\transitions-0500.rgba" "%ATHENA_ROOT%\build\ide\vs13\transitions-0750.rgba" "%ATHENA_ROOT%\build\ide\vs13\transitions-1000.rgba" "%ATHENA_ROOT%\build\ide\vs13\transitions-1250.rgba" "%ATHENA_ROOT%\build\ide\vs13\transitions-1750.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transitions_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transitions_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001303_css3_transitions\golden\transitions-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_transitions_no_animations_smoke.exe" "%ATHENA_ROOT%\tests\cases\001303_css3_transitions\golden\transitions-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_damage_smoke.exe" "%ATHENA_ROOT%\tests\cases\001303_css3_transitions\golden\transitions-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\damage-0250.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_damage_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_damage_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001303_css3_transitions\golden\transitions-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_media_queries_smoke.exe" "%ATHENA_ROOT%\tests\cases\001305_media_queries\golden\media-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-media.json" "%ATHENA_ROOT%\build\ide\vs13\media-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_media_queries_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_media_queries_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001305_media_queries\golden\media-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_media_variants_smoke.exe" "%ATHENA_ROOT%\tests\cases\001305_media_queries\golden\media-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\media-320x568.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-360x800.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-375x812.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-390x844.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-414x896.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-768x1024.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-1024x768.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-1280x720.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-1366x768.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-1440x900.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-1920x1080.rgba" "%ATHENA_ROOT%\build\ide\vs13\media-2560x1440.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_media_variants_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001305_media_queries\golden\media-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_variables_smoke.exe" "%ATHENA_ROOT%\tests\cases\001306_css3_variables\golden\variables-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-variables.json" "%ATHENA_ROOT%\build\ide\vs13\variables-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_variables_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_variables_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001306_css3_variables\golden\variables-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_containment_smoke.exe" "%ATHENA_ROOT%\tests\cases\001307_css3_containment\golden\containment-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-containment.json" "%ATHENA_ROOT%\build\ide\vs13\containment-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_containment_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_containment_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001307_css3_containment\golden\containment-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_willchange_smoke.exe" "%ATHENA_ROOT%\tests\cases\001308_css3_will_change\golden\will-change-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-will-change.json" "%ATHENA_ROOT%\build\ide\vs13\will-change-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_willchange_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_willchange_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001308_css3_will_change\golden\will-change-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_multicol_smoke.exe" "%ATHENA_ROOT%\tests\cases\001309_css3_multicol\golden\multicol-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-multicol.json" "%ATHENA_ROOT%\build\ide\vs13\multicol-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_multicol_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_multicol_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001309_css3_multicol\golden\multicol-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_multicol_balance_smoke.exe" "%ATHENA_ROOT%\tests\cases\001310_css3_multicol_balance\golden\balance-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-multicol-balance.json" "%ATHENA_ROOT%\build\ide\vs13\balance-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_multicol_balance_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001310_css3_multicol_balance\golden\balance-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_multicol_rules_smoke.exe" "%ATHENA_ROOT%\tests\cases\001311_css3_multicol_rules\golden\rules-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-multicol-rules.json" "%ATHENA_ROOT%\build\ide\vs13\rules-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_multicol_rules_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_multicol_rules_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001311_css3_multicol_rules\golden\rules-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_regions_smoke.exe" "%ATHENA_ROOT%\tests\cases\001312_css3_regions\golden\regions-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-regions.json" "%ATHENA_ROOT%\build\ide\vs13\regions-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_regions_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_regions_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001312_css3_regions\golden\regions-v1.athb" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_shapes_smoke.exe" "%ATHENA_ROOT%\tests\cases\001313_css3_shapes\golden\shapes-v1.athb" "%ATHENA_ROOT%\build\ide\vs13\athena-shapes.json" "%ATHENA_ROOT%\build\ide\vs13\shapes-v1.rgba" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_shapes_disabled_smoke.exe" || exit /b 1
        "%ATHENA_OUTPUT%\out\%%P\%%C\athena_shapes_d3d11_smoke.exe" "%ATHENA_ROOT%\tests\cases\001313_css3_shapes\golden\shapes-v1.athb" || exit /b 1
    )
)
echo VS2013 four-configuration verification passed.
exit /b 0
