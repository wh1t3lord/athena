param(
    [Parameter(Mandatory = $true)][string]$RootDir,
    [Parameter(Mandatory = $true)][string]$SolutionDir,
    [Parameter(Mandatory = $true)][string]$Version,
    [Parameter(Mandatory = $true)][string]$VsWhereRange,
    [switch]$IncludeCpp20
)

$ErrorActionPreference = 'Stop'
$root = [IO.Path]::GetFullPath($RootDir)
$solutionDir = [IO.Path]::GetFullPath($SolutionDir)
$solution = Join-Path $solutionDir 'athena.sln'
if (-not (Test-Path $solution)) {
    throw "Solution not found: $solution"
}

$vswhereCandidates = @(
    "${env:ProgramFiles(x86)}\Microsoft Visual Studio\Installer\vswhere.exe",
    "${env:ProgramFiles}\Microsoft Visual Studio\Installer\vswhere.exe"
)
$vswhere = $vswhereCandidates | Where-Object { Test-Path $_ } | Select-Object -First 1
if (-not $vswhere) {
    throw 'vswhere.exe was not found'
}

$msbuild = & $vswhere -version $VsWhereRange -products '*' `
    -requires Microsoft.Component.MSBuild `
    -find 'MSBuild\**\Bin\MSBuild.exe' | Select-Object -First 1
if (-not $msbuild -and $Version -eq 'vs26') {
    $vs26Candidates = @(
        "${env:ProgramFiles}\Microsoft Visual Studio\18\Community\MSBuild\Current\Bin\MSBuild.exe",
        "${env:ProgramFiles}\Microsoft Visual Studio\18\BuildTools\MSBuild\Current\Bin\MSBuild.exe"
    )
    $msbuild = $vs26Candidates | Where-Object { Test-Path $_ } | Select-Object -First 1
    if ($msbuild) {
        Write-Output "Using VS2026 MSBuild fallback: $msbuild"
    }
}
if (-not $msbuild -or -not (Test-Path $msbuild)) {
    throw "MSBuild was not found for $VsWhereRange"
}

$nativeTarget = if ($env:ATHENA_NATIVE_REBUILD -eq '1') { 'Rebuild' } else { 'Build' }
& $msbuild $solution /nologo /m:4 /t:$nativeTarget /p:Configuration=Debug /p:Platform=x64
if ($LASTEXITCODE -ne 0) {
    throw "MSBuild failed for $Version"
}

$executableDir = Join-Path $root "build\ide\$Version\out\x64\Debug"
$tests = @(
    @{ Name = 'athena_c99_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_cpp11_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_fixed_memory_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_monotonic_memory_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_fixed_vector_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_growth_vector_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_inplace_span_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_chunked_vector_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_container_counters_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_memory_stress_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_offset_allocator_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_offset_allocator_model_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_streaming_policy_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_cpu_stream_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_gpu_stream_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_package_directory_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_package_loader_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_bake_writer_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_document_manifest_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_resource_graph_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_compatibility_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000031_compatibility\golden\single-document-v1.athb')
    ) },
    @{ Name = 'athena_unknown_sections_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000031_compatibility\golden\single-document-v1.athb')
    ) },
    @{ Name = 'athena_semantic_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000034_semantic_image\golden\semantic-v1.athb')
    ) },
    @{ Name = 'athena_semantic_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000034_semantic_image\golden\semantic-v1.athb')
    ) },
    @{ Name = 'athena_stream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000036_semantic_stream\golden\stream-v1.athb'),
        (Join-Path $root 'tests\cases\000036_semantic_stream\golden\stream-v1.athb.chunks')
    ) },
    @{ Name = 'athena_stream_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000036_semantic_stream\golden\stream-v1.athb'),
        (Join-Path $root 'tests\cases\000034_semantic_image\golden\semantic-v1.athb'),
        (Join-Path $root 'tests\cases\000036_semantic_stream\golden\stream-v1.athb.chunks')
    ) },
    @{ Name = 'athena_layout_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000038_layout_image\golden\layout-v1.athb')
    ) },
    @{ Name = 'athena_layout_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000038_layout_image\golden\layout-v1.athb')
    ) },
    @{ Name = 'athena_paint_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
    ) },
    @{ Name = 'athena_paint_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
    ) },
    @{ Name = 'athena_reference_offscreen_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
    ) },
    @{ Name = 'athena_reference_text_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000043_reference_text\golden\text-v1.athb')
    ) },
    @{ Name = 'athena_reference_clips_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
    ) },
    @{ Name = 'athena_d3d11_offscreen_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
    ) },
    @{ Name = 'athena_source_to_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb')
    ) },
    @{ Name = 'athena_zoom_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb'), '25'
    ) },
    @{ Name = 'athena_zoom_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb')
    ) },
    @{ Name = 'athena_zoom_session_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb')
    ) },
    @{ Name = 'athena_zoom_wrapping_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000061_zoom_wrapping\golden\wrapping-v1.athb'), '100', '-'
    ) },
    @{ Name = 'athena_feature_registry_smoke.exe'; Arguments = @('--self-test') },
    @{ Name = 'athena_feature_registry_smoke.exe'; Arguments = @(
        '--all', (Join-Path $root 'tests'), 'standards\feature-cases.txt'
    ) },
    @{ Name = 'athena_html10_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001157_html10_draft\golden\html10-v1.athb')
    ) },
    @{ Name = 'athena_shared_strings_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001158_shared_strings\golden\shared-v1.athb')
    ) },
    @{ Name = 'athena_from_memory_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000047_source_to_pixel\input\index.html'),
        (Join-Path $root 'tests\cases\000047_source_to_pixel\input\site.css'),
        (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb')
    ) },
    @{ Name = 'athena_from_memory_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_from_memory_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000047_source_to_pixel\input\index.html'),
        (Join-Path $root 'tests\cases\000047_source_to_pixel\input\site.css'),
        (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb')
    ) },
    @{ Name = 'athena_from_memory_fixed_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000047_source_to_pixel\input\index.html'),
        (Join-Path $root 'tests\cases\000047_source_to_pixel\input\site.css'),
        (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb')
    ) },
    @{ Name = 'athena_html20_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001160_html20_forms\golden\forms-v1.athb'),
        (Join-Path $root 'tests\cases\001160_html20_forms\golden\fallback-v1.athb'),
        (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb')
    ) },
    @{ Name = 'athena_html20_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001160_html20_forms\golden\forms-v1.athb'),
        (Join-Path $root 'tests\cases\001160_html20_forms\golden\fallback-v1.athb'),
        (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb')
    ) },
    @{ Name = 'athena_html20_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_html32_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001161_html32_tables\golden\tables-v1.athb')
    ) },
    @{ Name = 'athena_html32_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001161_html32_tables\golden\tables-v1.athb')
    ) },
    @{ Name = 'athena_html32_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_html401_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001162_html401_profiles\golden\strict-v1.athb'),
        (Join-Path $root 'tests\cases\001162_html401_profiles\golden\transitional-v1.athb'),
        (Join-Path $root 'tests\cases\001162_html401_profiles\golden\frameset-v1.athb')
    ) },
    @{ Name = 'athena_html401_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001162_html401_profiles\golden\strict-v1.athb'),
        (Join-Path $root 'tests\cases\001162_html401_profiles\golden\transitional-v1.athb'),
        (Join-Path $root 'tests\cases\001162_html401_profiles\golden\frameset-v1.athb')
    ) },
    @{ Name = 'athena_html401_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_xhtml_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\strict-v1.athb'),
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\transitional-v1.athb'),
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\frameset-v1.athb'),
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\xhtml11-v1.athb')
    ) },
    @{ Name = 'athena_xhtml_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\strict-v1.athb'),
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\transitional-v1.athb'),
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\frameset-v1.athb'),
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\xhtml11-v1.athb')
    ) },
    @{ Name = 'athena_xhtml_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\strict-v1.athb')
    ) },
    @{ Name = 'athena_html50_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\index-v1.athb'),
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\implied-v1.athb'),
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\recovery-v1.athb'),
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\tokens-v1.athb')
    ) },
    @{ Name = 'athena_html50_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\index-v1.athb'),
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\implied-v1.athb'),
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\recovery-v1.athb'),
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\tokens-v1.athb')
    ) },
    @{ Name = 'athena_html50_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001169_html50_parser\golden\index-v1.athb')
    ) },
    @{ Name = 'athena_html50_forms_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001170_html50_forms\golden\forms-v1.athb')
    ) },
    @{ Name = 'athena_html50_forms_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001170_html50_forms\golden\forms-v1.athb')
    ) },
    @{ Name = 'athena_html50_forms_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001170_html50_forms\golden\forms-v1.athb')
    ) },
    @{ Name = 'athena_html50_values_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001171_html50_input_values\golden\values-v1.athb')
    ) },
    @{ Name = 'athena_html50_values_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001171_html50_input_values\golden\values-v1.athb')
    ) },
    @{ Name = 'athena_html50_constraints_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001172_html50_constraints\golden\constraints-v1.athb')
    ) },
    @{ Name = 'athena_html50_constraints_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001172_html50_constraints\golden\constraints-v1.athb')
    ) },
    @{ Name = 'athena_html50_constraints_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001172_html50_constraints\golden\constraints-v1.athb')
    ) },
    @{ Name = 'athena_html50_pattern_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001173_html50_pattern\golden\pattern-v1.athb')
    ) },
    @{ Name = 'athena_html50_pattern_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001173_html50_pattern\golden\pattern-v1.athb')
    ) },
    @{ Name = 'athena_html50_pattern_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001173_html50_pattern\golden\pattern-v1.athb')
    ) },
    @{ Name = 'athena_html50_activated_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb')
    ) },
    @{ Name = 'athena_html50_activated_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb')
    ) },
    @{ Name = 'athena_html50_activated_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb')
    ) },
    @{ Name = 'athena_html50_snapshot_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001175_html50_form_snapshots\golden\snapshots-v1.athb')
    ) },
    @{ Name = 'athena_html50_snapshot_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001175_html50_form_snapshots\golden\snapshots-v1.athb')
    ) },
    @{ Name = 'athena_html50_snapshot_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001175_html50_form_snapshots\golden\snapshots-v1.athb')
    ) },
    @{ Name = 'athena_html50_controls_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001176_html50_controls\golden\controls-v1.athb'),
        (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb')
    ) },
    @{ Name = 'athena_html50_controls_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001176_html50_controls\golden\controls-v1.athb'),
        (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb')
    ) },
    @{ Name = 'athena_html50_controls_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001176_html50_controls\golden\controls-v1.athb')
    ) },
    @{ Name = 'athena_html50_controls_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001176_html50_controls\golden\controls-v1.athb')
    ) },
    @{ Name = 'athena_html50_media_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001177_html50_media\golden\media-v1.athb'),
        (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb'),
        (Join-Path $root 'tests\cases\001177_html50_media\input')
    ) },
    @{ Name = 'athena_html50_media_cpp11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001177_html50_media\golden\media-v1.athb'),
        (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb'),
        (Join-Path $root 'tests\cases\001177_html50_media\input')
    ) },
    @{ Name = 'athena_html50_media_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001177_html50_media\golden\media-v1.athb')
    ) },
    @{ Name = 'athena_pmr_string_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_pmr_string_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_json_sax_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_json_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_json_stream_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_json_fixed_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_json_serialize_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_json_external_default_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css1_color_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001191_css1_color\golden\color-v1.athb')
    ) },
    @{ Name = 'athena_css1_color_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001191_css1_color\golden\color-v1.athb')
    ) },
    @{ Name = 'athena_css1_background_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001192_css1_background\golden\background-v1.athb')
    ) },
    @{ Name = 'athena_css1_background_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001192_css1_background\golden\background-v1.athb')
    ) },
    @{ Name = 'athena_css1_position_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001193_css1_background_position\golden\position-v1.athb')
    ) },
    @{ Name = 'athena_css1_position_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001193_css1_background_position\golden\position-v1.athb')
    ) },
    @{ Name = 'athena_css1_shorthand_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001194_css1_background_shorthand\golden\shorthand-v1.athb')
    ) },
    @{ Name = 'athena_css1_shorthand_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001194_css1_background_shorthand\golden\shorthand-v1.athb')
    ) },
    @{ Name = 'athena_css1_spacing_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001195_css1_text_spacing\golden\spacing-v1.athb')
    ) },
    @{ Name = 'athena_css1_spacing_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001195_css1_text_spacing\golden\spacing-v1.athb')
    ) },
    @{ Name = 'athena_css1_decoration_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001196_css1_text_decoration\golden\decoration-v1.athb')
    ) },
    @{ Name = 'athena_css1_decoration_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001196_css1_text_decoration\golden\decoration-v1.athb')
    ) },
    @{ Name = 'athena_css1_transform_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001197_css1_text_transform\golden\transform-v1.athb')
    ) },
    @{ Name = 'athena_css1_transform_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001197_css1_text_transform\golden\transform-v1.athb')
    ) },
    @{ Name = 'athena_css1_align_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001198_css1_text_align\golden\align-v1.athb')
    ) },
    @{ Name = 'athena_css1_align_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001198_css1_text_align\golden\align-v1.athb')
    ) },
    @{ Name = 'athena_css1_indent_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001199_css1_text_indent\golden\indent-v1.athb')
    ) },
    @{ Name = 'athena_css1_indent_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001199_css1_text_indent\golden\indent-v1.athb')
    ) },
    @{ Name = 'athena_css1_vertical_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001200_css1_vertical_align\golden\vertical-v1.athb')
    ) },
    @{ Name = 'athena_css1_vertical_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001200_css1_vertical_align\golden\vertical-v1.athb')
    ) },
    @{ Name = 'athena_css1_margin_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001201_css1_margins\golden\margins-v1.athb')
    ) },
    @{ Name = 'athena_css1_margin_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001201_css1_margins\golden\margins-v1.athb')
    ) },
    @{ Name = 'athena_css1_padding_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001202_css1_padding\golden\padding-v1.athb')
    ) },
    @{ Name = 'athena_css1_padding_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001202_css1_padding\golden\padding-v1.athb')
    ) },
    @{ Name = 'athena_css1_border_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001203_css1_border_width\golden\border-v1.athb')
    ) },
    @{ Name = 'athena_css1_border_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001203_css1_border_width\golden\border-v1.athb')
    ) },
    @{ Name = 'athena_css1_border_color_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001204_css1_border_color\golden\colors-v1.athb')
    ) },
    @{ Name = 'athena_css1_border_color_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001204_css1_border_color\golden\colors-v1.athb')
    ) },
    @{ Name = 'athena_css1_border_style_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001205_css1_border_style\golden\styles-v1.athb')
    ) },
    @{ Name = 'athena_css1_border_style_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001205_css1_border_style\golden\styles-v1.athb')
    ) },
    @{ Name = 'athena_css1_border_shorthand_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001206_css1_border_shorthand\golden\shorthand-v1.athb')
    ) },
    @{ Name = 'athena_css1_border_shorthand_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001206_css1_border_shorthand\golden\shorthand-v1.athb')
    ) },
    @{ Name = 'athena_css1_display_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001207_css1_display\golden\display-v1.athb')
    ) },
    @{ Name = 'athena_css1_display_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001207_css1_display\golden\display-v1.athb')
    ) },
    @{ Name = 'athena_css1_float_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001208_css1_float_clear\golden\float-v1.athb')
    ) },
    @{ Name = 'athena_css1_float_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001208_css1_float_clear\golden\float-v1.athb')
    ) },
    @{ Name = 'athena_css1_list_style_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001209_css1_list_style\golden\list-v1.athb')
    ) },
    @{ Name = 'athena_css1_list_style_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001209_css1_list_style\golden\list-v1.athb')
    ) },
    @{ Name = 'athena_css1_box_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001210_css1_box_whitespace\golden\box-v1.athb')
    ) },
    @{ Name = 'athena_css1_box_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001210_css1_box_whitespace\golden\box-v1.athb')
    ) },
    @{ Name = 'athena_css1_white_space_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001210_css1_box_whitespace\golden\box-v1.athb')
    ) },
    @{ Name = 'athena_css1_cascade_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001211_css1_cascade\golden\cascade-v1.athb')
    ) },
    @{ Name = 'athena_css1_cascade_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001211_css1_cascade\golden\cascade-v1.athb')
    ) },
    @{ Name = 'athena_css1_pseudo_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001212_css1_pseudo\golden\link-v1.athb'),
        (Join-Path $root 'tests\cases\001212_css1_pseudo\golden\visited-v1.athb'),
        (Join-Path $root 'tests\cases\001212_css1_pseudo\golden\active-v1.athb')
    ) },
    @{ Name = 'athena_css1_pseudo_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001212_css1_pseudo\golden\link-v1.athb')
    ) },
    @{ Name = 'athena_css2_selectors_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001214_css2_selectors\golden\idle-v1.athb'),
        (Join-Path $root 'tests\cases\001214_css2_selectors\golden\active-v1.athb')
    ) },
    @{ Name = 'athena_css2_selectors_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001214_css2_selectors\golden\idle-v1.athb')
    ) },
    @{ Name = 'athena_css2_origins_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001215_css2_cascade_origins\golden\origins-v1.athb')
    ) },
    @{ Name = 'athena_css2_origins_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001215_css2_cascade_origins\golden\origins-v1.athb')
    ) },
    @{ Name = 'athena_css2_text_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001216_css2_text\golden\text-v1.athb')
    ) },
    @{ Name = 'athena_css2_text_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001216_css2_text\golden\text-v1.athb')
    ) },
    @{ Name = 'athena_css2_position_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001217_css2_position\golden\position-v1.athb')
    ) },
    @{ Name = 'athena_css2_position_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001217_css2_position\golden\position-v1.athb')
    ) },
    @{ Name = 'athena_css2_sizing_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001218_css2_sizing\golden\sizing-v1.athb')
    ) },
    @{ Name = 'athena_css2_sizing_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001218_css2_sizing\golden\sizing-v1.athb')
    ) },
    @{ Name = 'athena_css2_tables_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001219_css2_tables\golden\tables-v1.athb')
    ) },
    @{ Name = 'athena_css2_tables_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001219_css2_tables\golden\tables-v1.athb')
    ) },
    @{ Name = 'athena_css2_content_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001220_css2_content\golden\content-v1.athb')
    ) },
    @{ Name = 'athena_css2_content_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001220_css2_content\golden\content-v1.athb')
    ) },
    @{ Name = 'athena_css2_outline_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001221_css2_outline_cursor\golden\outline-v1.athb')
    ) },
    @{ Name = 'athena_css2_outline_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001221_css2_outline_cursor\golden\outline-v1.athb')
    ) },
    @{ Name = 'athena_css2_pages_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001222_css2_pages\golden\pages-v1.athb')
    ) },
    @{ Name = 'athena_css2_pages_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001222_css2_pages\golden\pages-v1.athb')
    ) },
    @{ Name = 'athena_css2_aural_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001223_css2_aural\golden\aural-v1.athb')
    ) },
    @{ Name = 'athena_css2_aural_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001223_css2_aural\golden\aural-v1.athb')
    ) },
    @{ Name = 'athena_css2_acceptance_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001224_css2_acceptance\golden\float-position-v1.athb')
    ) },
    @{ Name = 'athena_css21_delta_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001225_css21_delta\golden\delta-v1.athb')
    ) },
    @{ Name = 'athena_css21_delta_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001225_css21_delta\golden\delta-v1.athb')
    ) },
    @{ Name = 'athena_css21_list_font_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001226_css21_list_font\golden\ranges-v1.athb')
    ) },
    @{ Name = 'athena_css21_list_font_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001226_css21_list_font\golden\ranges-v1.athb')
    ) },
    @{ Name = 'athena_css21_table_content_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001227_css21_table_content\golden\table-content-v1.athb')
    ) },
    @{ Name = 'athena_css21_table_content_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001227_css21_table_content\golden\table-content-v1.athb')
    ) },
    @{ Name = 'athena_css_syntax3_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001229_css_syntax3_tokens\golden\tokens-v1.athb')
    ) },
    @{ Name = 'athena_css_syntax3_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001229_css_syntax3_tokens\golden\tokens-v1.athb')
    ) },
    @{ Name = 'athena_css_values3_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001230_css_values3\golden\values-v1.athb')
    ) },
    @{ Name = 'athena_css_values3_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001230_css_values3\golden\values-v1.athb')
    ) },
    @{ Name = 'athena_css_namespaces3_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001231_css_namespaces3\golden\namespaces-v1.athb')
    ) },
    @{ Name = 'athena_css_namespaces3_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001231_css_namespaces3\golden\namespaces-v1.athb')
    ) },
    @{ Name = 'athena_css_grammar3_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001232_css_grammar3\golden\grammar-v1.athb')
    ) },
    @{ Name = 'athena_css_grammar3_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001232_css_grammar3\golden\grammar-v1.athb')
    ) },
    @{ Name = 'athena_css3_cascade_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001233_css3_cascade\golden\cascade-v1.athb')
    ) },
    @{ Name = 'athena_css3_cascade_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001233_css3_cascade\golden\cascade-v1.athb')
    ) },
    @{ Name = 'athena_selectors3_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001234_selectors3\golden\selectors-v1.athb')
    ) },
    @{ Name = 'athena_selectors3_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001234_selectors3\golden\selectors-v1.athb')
    ) },
    @{ Name = 'athena_conditional3_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001235_conditional3\golden\conditional-v1.athb')
    ) },
    @{ Name = 'athena_conditional3_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001235_conditional3\golden\conditional-v1.athb')
    ) },
    @{ Name = 'athena_css3_acceptance_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001236_css3_cascade_acceptance\golden\acceptance-v1.athb')
    ) },
    @{ Name = 'athena_css3_color_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001237_css3_color\golden\color-v1.athb')
    ) },
    @{ Name = 'athena_css3_color_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001237_css3_color\golden\color-v1.athb')
    ) },
    @{ Name = 'athena_css3_background_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001238_css3_background\golden\background-v1.athb')
    ) },
    @{ Name = 'athena_css3_background_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001238_css3_background\golden\background-v1.athb')
    ) },
    @{ Name = 'athena_css3_background_clip_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001238_css3_background\golden\background-clip-v1.athb')
    ) },
    @{ Name = 'athena_css3_borders_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001239_css3_borders\golden\borders-v1.athb')
    ) },
    @{ Name = 'athena_css3_borders_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001239_css3_borders\golden\borders-v1.athb')
    ) },
    @{ Name = 'athena_css3_borders_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001239_css3_borders\golden\upstream-shadow-v1.athb'), 'shadow'
    ) },
    @{ Name = 'athena_css3_borders_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001239_css3_borders\golden\upstream-clip-v1.athb'), 'clip'
    ) },
    @{ Name = 'athena_css3_visual_acceptance_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001240_css3_visual_acceptance\golden\acceptance-v1.athb')
    ) },
    @{ Name = 'athena_css3_fonts_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001241_css3_fonts\golden\fonts-v1.athb')
    ) },
    @{ Name = 'athena_css3_fonts_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001241_css3_fonts\golden\fonts-v1.athb')
    ) },
    @{ Name = 'athena_css3_fonts_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001241_css3_fonts\golden\upstream-kerning-v1.athb')
    ) },
    @{ Name = 'athena_css3_text_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001242_css3_text\golden\text-v1.athb')
    ) },
    @{ Name = 'athena_css3_text_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001242_css3_text\golden\text-v1.athb')
    ) },
    @{ Name = 'athena_css3_text_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001242_css3_text\golden\upstream-tab-v1.athb'),
        (Join-Path $root 'tests\cases\001242_css3_text\golden\upstream-nowrap-v1.athb'),
        (Join-Path $root 'tests\cases\001242_css3_text\golden\upstream-inline-v1.athb')
    ) },
    @{ Name = 'athena_css3_text_decor_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001243_css3_text_decor\golden\decor-v1.athb')
    ) },
    @{ Name = 'athena_css3_text_decor_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001243_css3_text_decor\golden\decor-v1.athb')
    ) },
    @{ Name = 'athena_css3_text_decor_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001243_css3_text_decor\golden\upstream-color-v1.athb'),
        (Join-Path $root 'tests\cases\001243_css3_text_decor\golden\upstream-multiple-v1.athb'),
        (Join-Path $root 'tests\cases\001243_css3_text_decor\golden\upstream-emphasis-v1.athb'),
        (Join-Path $root 'tests\cases\001243_css3_text_decor\golden\upstream-shadow-v1.athb')
    ) },
    @{ Name = 'athena_css3_box_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001244_css3_box\golden\box-v1.athb')
    ) },
    @{ Name = 'athena_css3_box_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001244_css3_box\golden\box-v1.athb')
    ) },
    @{ Name = 'athena_css3_box_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001244_css3_box\golden\upstream-margin-v1.athb'),
        (Join-Path $root 'tests\cases\001244_css3_box\golden\upstream-padding-v1.athb')
    ) },
    @{ Name = 'athena_css3_sizing_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001245_css3_sizing\golden\sizing-v1.athb')
    ) },
    @{ Name = 'athena_css3_sizing_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001245_css3_sizing\golden\sizing-v1.athb')
    ) },
    @{ Name = 'athena_css3_sizing_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001245_css3_sizing\golden\upstream-border-v1.athb'),
        (Join-Path $root 'tests\cases\001245_css3_sizing\golden\upstream-content-v1.athb')
    ) },
    @{ Name = 'athena_css3_display_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001246_css3_display\golden\display-v1.athb')
    ) },
    @{ Name = 'athena_css3_display_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001246_css3_display\golden\display-v1.athb')
    ) },
    @{ Name = 'athena_css3_display_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001246_css3_display\golden\upstream-contents-v1.athb'),
        (Join-Path $root 'tests\cases\001246_css3_display\golden\upstream-contents-ref-v1.athb')
    ) },
    @{ Name = 'athena_css3_inline_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001247_css3_inline\golden\inline-v1.athb')
    ) },
    @{ Name = 'athena_css3_inline_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001247_css3_inline\golden\inline-v1.athb')
    ) },
    @{ Name = 'athena_css3_inline_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001247_css3_inline\golden\upstream-baseline-v1.athb'),
        (Join-Path $root 'tests\cases\001247_css3_inline\golden\upstream-baseline-ref-v1.athb'),
        (Join-Path $root 'tests\cases\001247_css3_inline\golden\upstream-br-v1.athb'),
        (Join-Path $root 'tests\cases\001247_css3_inline\golden\upstream-br-ref-v1.athb')
    ) },
    @{ Name = 'athena_css3_inline_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001247_css3_inline\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\inline3-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_position_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001248_css3_position\golden\position-v1.athb')
    ) },
    @{ Name = 'athena_css3_position_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001248_css3_position\golden\position-v1.athb')
    ) },
    @{ Name = 'athena_css3_position_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001248_css3_position\golden\upstream-relative-v1.athb'),
        (Join-Path $root 'tests\cases\001248_css3_position\golden\upstream-relative-ref-v1.athb')
    ) },
    @{ Name = 'athena_css3_position_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001248_css3_position\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\position3-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_overflow_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_overflow_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001249_css3_overflow\golden\overflow-v1.athb')
    ) },
    @{ Name = 'athena_css3_overflow_package_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001249_css3_overflow\golden\overflow-v1.athb')
    ) },
    @{ Name = 'athena_css3_overflow_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001249_css3_overflow\golden\upstream-clip-margin-v1.athb'),
        (Join-Path $root 'tests\cases\001249_css3_overflow\golden\upstream-clip-margin-ref-v1.athb')
    ) },
    @{ Name = 'athena_css3_overflow_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001249_css3_overflow\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\overflow3-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_overflow_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001249_css3_overflow\golden\d3d-v1.athb')
    ) },
    @{ Name = 'athena_css3_fragmentation_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_fragmentation_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001250_css3_fragmentation\golden\fragmentation-v1.athb')
    ) },
    @{ Name = 'athena_css3_fragmentation_package_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001250_css3_fragmentation\golden\fragmentation-v1.athb'),
        (Join-Path $root 'tests\cases\001250_css3_fragmentation\golden\paged-v1.athb')
    ) },
    @{ Name = 'athena_css3_fragmentation_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001250_css3_fragmentation\golden\upstream-inline-v1.athb'),
        (Join-Path $root 'tests\cases\001250_css3_fragmentation\golden\upstream-inline-ref-v1.athb')
    ) },
    @{ Name = 'athena_css3_fragmentation_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001250_css3_fragmentation\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\fragmentation3-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_fragmentation_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001250_css3_fragmentation\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_lists_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001251_css3_lists\input\predefined-oracle.txt'),
        (Join-Path $root 'tests\cases\001251_css3_lists\golden\custom-v1.athb'),
        (Join-Path $root 'tests\cases\001251_css3_lists\golden\lists-v1.athb')
    ) },
    @{ Name = 'athena_css3_lists_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_lists_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001251_css3_lists\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\lists3-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_lists_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001251_css3_lists\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_content_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001252_css3_content\golden\content-v1.athb')
    ) },
    @{ Name = 'athena_css3_content_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_content_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001252_css3_content\golden\content-v1.athb'),
        (Join-Path $root "build\ide\$Version\content3-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_content_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001252_css3_content\golden\content-v1.athb')
    ) },
    @{ Name = 'athena_css3_table_display_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001253_css3_table_display\golden\shared-v1.athb'),
        (Join-Path $root 'tests\cases\001219_css2_tables\golden\tables-v1.athb')
    ) },
    @{ Name = 'athena_css3_table_display_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001253_css3_table_display\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\table-display-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_table_display_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001253_css3_table_display\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_display_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001253_css3_table_display\golden\shared-v1.athb')
    ) },
    @{ Name = 'athena_css2_tables_disabled_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001253_css3_table_display\golden\shared-v1.athb')
    ) },
    @{ Name = 'athena_css3_writing_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001254_css3_writing\golden\writing-v1.athb')
    ) },
    @{ Name = 'athena_css3_writing_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_writing_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001254_css3_writing\golden\writing-v1.athb'),
        (Join-Path $root "build\ide\$Version\writing3-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_writing_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001254_css3_writing\golden\writing-v1.athb')
    ) },
    @{ Name = 'athena_css3_ruby_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001255_css3_ruby\golden\ruby-v1.athb')
    ) },
    @{ Name = 'athena_css3_ruby_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_ruby_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001255_css3_ruby\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\ruby1-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_ruby_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001255_css3_ruby\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001261_css3_logical_size\golden\logical-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_logical_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001261_css3_logical_size\golden\logical-v1.athb'),
        (Join-Path $root "build\ide\$Version\logical1-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_logical_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001261_css3_logical_size\golden\logical-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_edges_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001262_css3_logical_edges\golden\edges-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_edges_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_logical_edges_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001262_css3_logical_edges\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\logical1-edges-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_logical_edges_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001262_css3_logical_edges\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_borders_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001263_css3_logical_borders\golden\borders-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_borders_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_logical_borders_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001263_css3_logical_borders\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\logical1-borders-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_logical_borders_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001263_css3_logical_borders\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_radius_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001264_css3_logical_radius\golden\radius-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_radius_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_logical_radius_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001264_css3_logical_radius\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\logical1-radius-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_logical_radius_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001264_css3_logical_radius\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_keywords_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001265_css3_logical_keywords\golden\keywords-v1.athb')
    ) },
    @{ Name = 'athena_css3_logical_keywords_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_logical_keywords_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001265_css3_logical_keywords\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\logical1-keywords-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_logical_keywords_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001265_css3_logical_keywords\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_flexbox_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001266_css3_flexbox\golden\core-v1.athb')
    ) },
    @{ Name = 'athena_css3_flexbox_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_flexbox_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001266_css3_flexbox\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flexbox_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001266_css3_flexbox\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_items_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001267_css3_flex_items\golden\core-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_items_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_flex_items_pixel_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001267_css3_flex_items\golden\pixel-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-items-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_items_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001267_css3_flex_items\golden\pixel-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_intrinsic_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001268_css3_flex_intrinsic\golden\intrinsic-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-intrinsic-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_intrinsic_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001268_css3_flex_intrinsic\golden\intrinsic-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_writing_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001269_css3_flex_writing\golden\writing-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-writing-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_writing_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001269_css3_flex_writing\golden\writing-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_min_size_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001270_css3_flex_min_size\golden\min-size-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-min-size-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_min_size_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001270_css3_flex_min_size\golden\min-size-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_margins_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001271_css3_flex_margins\golden\margins-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-margins-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_margins_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001271_css3_flex_margins\golden\margins-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_vertical_margins_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001272_css3_flex_vertical_margins\golden\vertical-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-vertical-margins-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_vertical_margins_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001272_css3_flex_vertical_margins\golden\vertical-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_anonymous_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001273_css3_flex_anonymous\golden\anonymous-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-anonymous-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_anonymous_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001273_css3_flex_anonymous\golden\anonymous-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_baselines_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001274_css3_flex_baselines\golden\baselines-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-baselines-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_baselines_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001274_css3_flex_baselines\golden\baselines-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_static_position_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001275_css3_flex_static_position\golden\static-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-static-position-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_static_position_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001275_css3_flex_static_position\golden\static-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_scroll_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001276_css3_flex_scroll_min\golden\scroll-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-scroll-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_scroll_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001276_css3_flex_scroll_min\golden\scroll-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_content_basis_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001277_css3_flex_content_basis\golden\content-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-content-basis-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_content_basis_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001277_css3_flex_content_basis\golden\content-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_column_content_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001278_css3_flex_column_content\golden\column-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-column-content-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_column_content_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001278_css3_flex_column_content\golden\column-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_nested_content_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001279_css3_flex_nested_content\golden\nested-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-nested-content-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_nested_content_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001279_css3_flex_nested_content\golden\nested-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_inline_sequence_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001280_css3_flex_inline_sequence\golden\inline-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-inline-sequence-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_inline_sequence_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001280_css3_flex_inline_sequence\golden\inline-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_vertical_intrinsic_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001281_css3_flex_vertical_intrinsic\golden\vertical-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-vertical-intrinsic-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_vertical_intrinsic_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001281_css3_flex_vertical_intrinsic\golden\vertical-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_vertical_static_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001282_css3_flex_vertical_static\golden\static-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-vertical-static-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_vertical_static_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001282_css3_flex_vertical_static\golden\static-v1.athb')
    ) },
    @{ Name = 'athena_css3_flex_deep_inline_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001283_css3_flex_deep_inline\golden\deep-v1.athb'),
        (Join-Path $root "build\ide\$Version\flexbox1-deep-inline-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_flex_deep_inline_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001283_css3_flex_deep_inline\golden\deep-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_explicit_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001284_css3_grid_explicit\golden\explicit-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-explicit-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_explicit_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001284_css3_grid_explicit\golden\explicit-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_css3_grid_spanning_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001285_css3_grid_spanning\golden\spanning-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-spanning-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_spanning_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001285_css3_grid_spanning\golden\spanning-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_named_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001286_css3_grid_named\golden\named-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-named-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_named_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001286_css3_grid_named\golden\named-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_implicit_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001287_css3_grid_implicit\golden\implicit-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-implicit-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_implicit_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001287_css3_grid_implicit\golden\implicit-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_order_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001288_css3_grid_order\golden\order-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-order-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_order_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001288_css3_grid_order\golden\order-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_fraction_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001289_css3_grid_fraction\golden\fraction-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-fraction-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_fraction_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001289_css3_grid_fraction\golden\fraction-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_repeat_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001290_css3_grid_repeat_minmax\golden\repeat-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-repeat-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_repeat_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001290_css3_grid_repeat_minmax\golden\repeat-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_intrinsic_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001291_css3_grid_intrinsic\golden\intrinsic-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-intrinsic-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_intrinsic_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001291_css3_grid_intrinsic\golden\intrinsic-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_alignment_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001292_css3_grid_alignment\golden\alignment-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-alignment-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_alignment_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001292_css3_grid_alignment\golden\alignment-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_auto_margins_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001293_css3_grid_auto_margins\golden\margins-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-auto-margins-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_auto_margins_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001293_css3_grid_auto_margins\golden\margins-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_baselines_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001294_css3_grid_baselines\golden\baselines-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-baselines-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_baselines_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001294_css3_grid_baselines\golden\baselines-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_writing_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001295_css3_grid_writing_modes\golden\writing-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-writing-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_writing_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001295_css3_grid_writing_modes\golden\writing-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_acceptance_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001296_css3_grid_acceptance\golden\acceptance-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-acceptance-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_acceptance_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001296_css3_grid_acceptance\golden\acceptance-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_upstream_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001297_css3_grid_upstream\golden\explicit-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-upstream-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_upstream_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001297_css3_grid_upstream\golden\explicit-v1.athb')
    ) },
    @{ Name = 'athena_css3_grid_vertical_baseline_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001298_css3_grid_vertical_baseline\golden\baseline-v1.athb'),
        (Join-Path $root "build\ide\$Version\grid1-vertical-baseline-pixel.rgba")
    ) },
    @{ Name = 'athena_css3_grid_vertical_baseline_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001298_css3_grid_vertical_baseline\golden\baseline-v1.athb')
    ) },
    @{ Name = 'athena_transform_translate_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001299_css3_transform_translate\golden\translate-v1.athb'),
        (Join-Path $root "build\ide\$Version\transform-translate-pixel.rgba")
    ) },
    @{ Name = 'athena_transform_translate_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_transform_translate_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001299_css3_transform_translate\golden\translate-v1.athb')
    ) },
    @{ Name = 'athena_transform_scale_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001300_css3_transform_scale\golden\scale-v1.athb'),
        (Join-Path $root "build\ide\$Version\transform-scale-pixel.rgba")
    ) },
    @{ Name = 'athena_transform_scale_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001300_css3_transform_scale\golden\scale-v1.athb')
    ) },
    @{ Name = 'athena_transform_matrix_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001301_css3_transform_matrix\golden\matrix-v1.athb'),
        (Join-Path $root "build\ide\$Version\transform-matrix-pixel.rgba")
    ) },
    @{ Name = 'athena_transform_matrix_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001301_css3_transform_matrix\golden\matrix-v1.athb')
    ) },
    @{ Name = 'athena_animations_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001302_css3_animations\golden\animations-v1.athb'),
        (Join-Path $root "build\ide\$Version\animations-0000.rgba"),
        (Join-Path $root "build\ide\$Version\animations-0250.rgba"),
        (Join-Path $root "build\ide\$Version\animations-0500.rgba"),
        (Join-Path $root "build\ide\$Version\animations-0750.rgba"),
        (Join-Path $root "build\ide\$Version\animations-1000.rgba"),
        (Join-Path $root "build\ide\$Version\animations-1250.rgba")
    ) },
    @{ Name = 'athena_animations_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_animations_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001302_css3_animations\golden\animations-v1.athb')
    ) },
    @{ Name = 'athena_transitions_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001303_css3_transitions\golden\transitions-v1.athb'),
        (Join-Path $root "build\ide\$Version\transitions-0000.rgba"),
        (Join-Path $root "build\ide\$Version\transitions-0250.rgba"),
        (Join-Path $root "build\ide\$Version\transitions-0500.rgba"),
        (Join-Path $root "build\ide\$Version\transitions-0750.rgba"),
        (Join-Path $root "build\ide\$Version\transitions-1000.rgba"),
        (Join-Path $root "build\ide\$Version\transitions-1250.rgba"),
        (Join-Path $root "build\ide\$Version\transitions-1750.rgba")
    ) },
    @{ Name = 'athena_transitions_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_transitions_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001303_css3_transitions\golden\transitions-v1.athb')
    ) },
    @{ Name = 'athena_transitions_no_animations_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001303_css3_transitions\golden\transitions-v1.athb')
    ) },
    @{ Name = 'athena_damage_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001303_css3_transitions\golden\transitions-v1.athb'),
        (Join-Path $root "build\ide\$Version\damage-0250.rgba")
    ) },
    @{ Name = 'athena_damage_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_damage_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001303_css3_transitions\golden\transitions-v1.athb')
    ) },
    @{ Name = 'athena_media_queries_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001305_media_queries\golden\media-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-media.json"),
        (Join-Path $root "build\ide\$Version\media-v1.rgba")
    ) },
    @{ Name = 'athena_media_queries_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_media_queries_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001305_media_queries\golden\media-v1.athb')
    ) },
    @{ Name = 'athena_media_variants_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001305_media_queries\golden\media-v1.athb'),
        (Join-Path $root "build\ide\$Version\media-320x568.rgba"),
        (Join-Path $root "build\ide\$Version\media-360x800.rgba"),
        (Join-Path $root "build\ide\$Version\media-375x812.rgba"),
        (Join-Path $root "build\ide\$Version\media-390x844.rgba"),
        (Join-Path $root "build\ide\$Version\media-414x896.rgba"),
        (Join-Path $root "build\ide\$Version\media-768x1024.rgba"),
        (Join-Path $root "build\ide\$Version\media-1024x768.rgba"),
        (Join-Path $root "build\ide\$Version\media-1280x720.rgba"),
        (Join-Path $root "build\ide\$Version\media-1366x768.rgba"),
        (Join-Path $root "build\ide\$Version\media-1440x900.rgba"),
        (Join-Path $root "build\ide\$Version\media-1920x1080.rgba"),
        (Join-Path $root "build\ide\$Version\media-2560x1440.rgba")
    ) },
    @{ Name = 'athena_media_variants_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001305_media_queries\golden\media-v1.athb')
    ) },
    @{ Name = 'athena_variables_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001306_css3_variables\golden\variables-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-variables.json"),
        (Join-Path $root "build\ide\$Version\variables-v1.rgba")
    ) },
    @{ Name = 'athena_variables_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_variables_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001306_css3_variables\golden\variables-v1.athb')
    ) },
    @{ Name = 'athena_containment_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001307_css3_containment\golden\containment-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-containment.json"),
        (Join-Path $root "build\ide\$Version\containment-v1.rgba")
    ) },
    @{ Name = 'athena_containment_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_containment_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001307_css3_containment\golden\containment-v1.athb')
    ) },
    @{ Name = 'athena_willchange_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001308_css3_will_change\golden\will-change-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-will-change.json"),
        (Join-Path $root "build\ide\$Version\will-change-v1.rgba")
    ) },
    @{ Name = 'athena_willchange_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_willchange_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001308_css3_will_change\golden\will-change-v1.athb')
    ) },
    @{ Name = 'athena_multicol_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001309_css3_multicol\golden\multicol-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-multicol.json"),
        (Join-Path $root "build\ide\$Version\multicol-v1.rgba")
    ) },
    @{ Name = 'athena_multicol_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_multicol_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001309_css3_multicol\golden\multicol-v1.athb')
    ) },
    @{ Name = 'athena_multicol_balance_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001310_css3_multicol_balance\golden\balance-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-multicol-balance.json"),
        (Join-Path $root "build\ide\$Version\balance-v1.rgba")
    ) },
    @{ Name = 'athena_multicol_balance_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001310_css3_multicol_balance\golden\balance-v1.athb')
    ) },
    @{ Name = 'athena_multicol_rules_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001311_css3_multicol_rules\golden\rules-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-multicol-rules.json"),
        (Join-Path $root "build\ide\$Version\rules-v1.rgba")
    ) },
    @{ Name = 'athena_multicol_rules_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_multicol_rules_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001311_css3_multicol_rules\golden\rules-v1.athb')
    ) },
    @{ Name = 'athena_regions_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001312_css3_regions\golden\regions-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-regions.json"),
        (Join-Path $root "build\ide\$Version\regions-v1.rgba")
    ) },
    @{ Name = 'athena_regions_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_regions_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001312_css3_regions\golden\regions-v1.athb')
    ) },
    @{ Name = 'athena_shapes_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001313_css3_shapes\golden\shapes-v1.athb'),
        (Join-Path $root "build\ide\$Version\athena-shapes.json"),
        (Join-Path $root "build\ide\$Version\shapes-v1.rgba")
    ) },
    @{ Name = 'athena_shapes_disabled_smoke.exe'; Arguments = @() },
    @{ Name = 'athena_shapes_d3d11_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\001313_css3_shapes\golden\shapes-v1.athb')
    ) }
)
foreach ($percent in @('50', '75', '100', '125', '150', '200', '250', '300', '400', '500')) {
    $tests += @{ Name = 'athena_zoom_smoke.exe'; Arguments = @(
        (Join-Path $root 'tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb'), $percent
    ) }
}
$tests += @{ Name = 'athena_zoom_wrapping_smoke.exe'; Arguments = @(
    (Join-Path $root 'tests\cases\000061_zoom_wrapping\golden\wrapping-v1.athb'), '125', '-'
) }
if (-not $IncludeCpp20) {
    $tests += @(
        @{ Name = 'athena_reference_image_cpp11_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000044_reference_image\golden\image-v1.athb')
        ) },
        @{ Name = 'athena_reference_clips_cpp11_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
        ) },
        @{ Name = 'athena_zoom_cpp11_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb'), '500'
        ) },
        @{ Name = 'athena_html10_cpp11_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001157_html10_draft\golden\html10-v1.athb')
        ) },
        @{ Name = 'athena_shared_strings_cpp11_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001158_shared_strings\golden\shared-v1.athb')
        ) }
    )
}
if ($IncludeCpp20) {
    $tests += @(
        @{ Name = 'athena_cpp20_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_cpp20_single_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_conformance.exe'; Arguments = @('--root', $root, '--smoke') },
        @{ Name = 'athena_stress.exe'; Arguments = @('--smoke') },
        @{ Name = 'athena_profiler.exe'; Arguments = @('--smoke') },
        @{ Name = 'athena_bake_cli_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000026_bake_cli\input'),
            (Join-Path $root "build\ide\$Version\bake-cli-work")
        ) },
        @{ Name = 'athena_multi_document_cli_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000028_multi_document_cli\input'),
            (Join-Path $root "build\ide\$Version\multi-document-cli-work")
        ) },
        @{ Name = 'athena_resource_cli_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000030_resource_cli\input'),
            (Join-Path $root "build\ide\$Version\resource-cli-work")
        ) },
        @{ Name = 'athena_unknown_sections_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000031_compatibility\golden\single-document-v1.athb')
        ) },
        @{ Name = 'athena_golden_rebuild_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000031_compatibility\golden\single-document-v1.athb'),
            (Join-Path $root 'tests\cases\000026_bake_cli\input\release.athbake'),
            (Join-Path $root "build\ide\$Version\golden-rebuild-work")
        ) },
        @{ Name = 'athena_semantic_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000034_semantic_image\golden\semantic-v1.athb')
        ) },
        @{ Name = 'athena_semantic_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000034_semantic_image\input'),
            (Join-Path $root 'tests\cases\000034_semantic_image\golden\semantic-v1.athb'),
            (Join-Path $root "build\ide\$Version\semantic-bake-work")
        ) },
        @{ Name = 'athena_stream_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000036_semantic_stream\golden\stream-v1.athb'),
            (Join-Path $root 'tests\cases\000034_semantic_image\golden\semantic-v1.athb'),
            (Join-Path $root 'tests\cases\000036_semantic_stream\golden\stream-v1.athb.chunks')
        ) },
        @{ Name = 'athena_stream_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000034_semantic_image\input'),
            (Join-Path $root 'tests\cases\000036_semantic_stream\golden\stream-v1.athb'),
            (Join-Path $root 'tests\cases\000034_semantic_image\golden\semantic-v1.athb'),
            (Join-Path $root "build\ide\$Version\stream-bake-work")
        ) },
        @{ Name = 'athena_layout_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000038_layout_image\golden\layout-v1.athb')
        ) },
        @{ Name = 'athena_layout_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000038_layout_image\input'),
            (Join-Path $root 'tests\cases\000038_layout_image\golden\layout-v1.athb'),
            (Join-Path $root 'tests\cases\000039_layout_cli\input'),
            (Join-Path $root 'tests\cases\000034_semantic_image\input\semantic.athbake'),
            (Join-Path $root "build\ide\$Version\layout-bake-work")
        ) },
        @{ Name = 'athena_paint_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
        ) },
        @{ Name = 'athena_paint_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000040_paint_frame\input'),
            (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb'),
            (Join-Path $root 'tests\cases\000041_paint_cli\input'),
            (Join-Path $root "build\ide\$Version\paint-bake-work")
        ) },
        @{ Name = 'athena_reference_offscreen_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
        ) },
        @{ Name = 'athena_reference_text_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000043_reference_text\golden\text-v1.athb')
        ) },
        @{ Name = 'athena_reference_image_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000044_reference_image\golden\image-v1.athb')
        ) },
        @{ Name = 'athena_reference_image_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000044_reference_image\input'),
            (Join-Path $root "build\ide\$Version\reference-image-bake-work")
        ) },
        @{ Name = 'athena_d3d11_offscreen_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000040_paint_frame\golden\paint-v1.athb')
        ) },
        @{ Name = 'athena_source_to_pixel_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb')
        ) },
        @{ Name = 'athena_source_to_pixel_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000047_source_to_pixel\input'),
            (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb'),
            (Join-Path $root "build\ide\$Version\source-to-pixel-bake-work")
        ) },
        @{ Name = 'athena_zoom_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb'), '500'
        ) },
        @{ Name = 'athena_zoom_controls_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_zoom_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\000048_zoom_025\input'),
            (Join-Path $root 'tests\cases\000048_zoom_025\golden\zoom-variants-v1.athb'),
            (Join-Path $root "build\ide\$Version\zoom-bake-work")
        ) },
        @{ Name = 'athena_html10_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001157_html10_draft\golden\html10-v1.athb')
        ) },
        @{ Name = 'athena_html10_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001157_html10_draft\input'),
            (Join-Path $root 'tests\cases\001157_html10_draft\golden\html10-v1.athb'),
            (Join-Path $root "build\ide\$Version\html10-bake-work")
        ) },
        @{ Name = 'athena_shared_strings_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001158_shared_strings\golden\shared-v1.athb')
        ) },
        @{ Name = 'athena_shared_strings_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001158_shared_strings\input'),
            (Join-Path $root 'tests\cases\001158_shared_strings\golden\shared-v1.athb'),
            (Join-Path $root "build\ide\$Version\shared-strings-bake-work")
        ) },
        @{ Name = 'athena_from_memory_cpp20_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_from_memory_fixed_cpp20_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_html20_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001160_html20_forms\golden\forms-v1.athb'),
            (Join-Path $root 'tests\cases\001160_html20_forms\golden\fallback-v1.athb'),
            (Join-Path $root 'tests\cases\000047_source_to_pixel\golden\source-to-pixel-v1.athb')
        ) },
        @{ Name = 'athena_html20_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001160_html20_forms\input'),
            (Join-Path $root 'tests\cases\001160_html20_forms\golden\forms-v1.athb'),
            (Join-Path $root 'tests\cases\001160_html20_forms\golden\fallback-v1.athb'),
            (Join-Path $root "build\ide\$Version\html20-bake-work")
        ) },
        @{ Name = 'athena_html32_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001161_html32_tables\golden\tables-v1.athb')
        ) },
        @{ Name = 'athena_html32_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001161_html32_tables\golden\tables-v1.athb')
        ) },
        @{ Name = 'athena_html32_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001161_html32_tables\input'),
            (Join-Path $root 'tests\cases\001161_html32_tables\golden\tables-v1.athb'),
            (Join-Path $root "build\ide\$Version\html32-bake-work")
        ) },
        @{ Name = 'athena_html401_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001162_html401_profiles\golden\strict-v1.athb'),
            (Join-Path $root 'tests\cases\001162_html401_profiles\golden\transitional-v1.athb'),
            (Join-Path $root 'tests\cases\001162_html401_profiles\golden\frameset-v1.athb')
        ) },
        @{ Name = 'athena_html401_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001162_html401_profiles\input'),
            (Join-Path $root 'tests\cases\001162_html401_profiles\golden\strict-v1.athb'),
            (Join-Path $root 'tests\cases\001162_html401_profiles\golden\transitional-v1.athb'),
            (Join-Path $root 'tests\cases\001162_html401_profiles\golden\frameset-v1.athb'),
            (Join-Path $root "build\ide\$Version\html401-bake-work")
        ) },
        @{ Name = 'athena_xhtml_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\strict-v1.athb'),
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\transitional-v1.athb'),
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\frameset-v1.athb'),
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\xhtml11-v1.athb')
        ) },
        @{ Name = 'athena_xhtml_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\input'),
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\strict-v1.athb'),
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\transitional-v1.athb'),
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\frameset-v1.athb'),
            (Join-Path $root 'tests\cases\001168_xhtml_profiles\golden\xhtml11-v1.athb'),
            (Join-Path $root "build\ide\$Version\xhtml-bake-work")
        ) },
        @{ Name = 'athena_html50_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001169_html50_parser\golden\index-v1.athb'),
            (Join-Path $root 'tests\cases\001169_html50_parser\golden\implied-v1.athb'),
            (Join-Path $root 'tests\cases\001169_html50_parser\golden\recovery-v1.athb'),
            (Join-Path $root 'tests\cases\001169_html50_parser\golden\tokens-v1.athb')
        ) },
        @{ Name = 'athena_html50_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001169_html50_parser\input'),
            (Join-Path $root 'tests\cases\001169_html50_parser\golden\index-v1.athb'),
            (Join-Path $root 'tests\cases\001169_html50_parser\golden\implied-v1.athb'),
            (Join-Path $root 'tests\cases\001169_html50_parser\golden\recovery-v1.athb'),
            (Join-Path $root 'tests\cases\001169_html50_parser\golden\tokens-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-bake-work")
        ) },
        @{ Name = 'athena_html50_forms_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001170_html50_forms\golden\forms-v1.athb')
        ) },
        @{ Name = 'athena_html50_forms_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001170_html50_forms\input'),
            (Join-Path $root 'tests\cases\001170_html50_forms\golden\forms-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-forms-bake-work")
        ) },
        @{ Name = 'athena_html50_values_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001171_html50_input_values\golden\values-v1.athb')
        ) },
        @{ Name = 'athena_html50_values_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001171_html50_input_values\input'),
            (Join-Path $root 'tests\cases\001171_html50_input_values\golden\values-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-values-bake-work")
        ) },
        @{ Name = 'athena_html50_constraints_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001172_html50_constraints\golden\constraints-v1.athb')
        ) },
        @{ Name = 'athena_html50_constraints_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001172_html50_constraints\input'),
            (Join-Path $root 'tests\cases\001172_html50_constraints\golden\constraints-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-constraints-bake-work")
        ) },
        @{ Name = 'athena_html50_pattern_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001173_html50_pattern\golden\pattern-v1.athb')
        ) },
        @{ Name = 'athena_html50_pattern_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001173_html50_pattern\input'),
            (Join-Path $root 'tests\cases\001173_html50_pattern\golden\pattern-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-pattern-bake-work")
        ) },
        @{ Name = 'athena_html50_activated_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb')
        ) },
        @{ Name = 'athena_html50_activated_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001174_html50_activated_forms\input'),
            (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-activated-bake-work")
        ) },
        @{ Name = 'athena_html50_snapshot_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001175_html50_form_snapshots\golden\snapshots-v1.athb')
        ) },
        @{ Name = 'athena_html50_snapshot_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001175_html50_form_snapshots\input'),
            (Join-Path $root 'tests\cases\001175_html50_form_snapshots\golden\snapshots-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-snapshot-bake-work")
        ) },
        @{ Name = 'athena_html50_controls_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001176_html50_controls\golden\controls-v1.athb'),
            (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb')
        ) },
        @{ Name = 'athena_html50_controls_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001176_html50_controls\input'),
            (Join-Path $root 'tests\cases\001176_html50_controls\golden\controls-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-controls-bake-work")
        ) },
        @{ Name = 'athena_html50_media_cpp20_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001177_html50_media\golden\media-v1.athb'),
            (Join-Path $root 'tests\cases\001174_html50_activated_forms\golden\activated-v1.athb'),
            (Join-Path $root 'tests\cases\001177_html50_media\input')
        ) },
        @{ Name = 'athena_html50_media_bake_smoke.exe'; Arguments = @(
            (Join-Path $executableDir 'athena_bake.exe'),
            (Join-Path $root 'tests\cases\001177_html50_media\input'),
            (Join-Path $root 'tests\cases\001177_html50_media\golden\media-v1.athb'),
            (Join-Path $root "build\ide\$Version\html50-media-bake-work")
        ) },
        @{ Name = 'athena_pmr_string_cpp20_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_json_sax_cpp20_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_json_stream_cpp20_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_json_serialize_cpp20_smoke.exe'; Arguments = @() },
        @{ Name = 'athena_damage_threads_smoke.exe'; Arguments = @(
            (Join-Path $root 'tests\cases\001303_css3_transitions\golden\transitions-v1.athb')
        ) }
    )
}

foreach ($test in $tests) {
    $executable = Join-Path $executableDir $test.Name
    if (-not (Test-Path $executable)) {
        throw "Test executable not found: $executable"
    }
    & $executable @($test.Arguments)
    if ($LASTEXITCODE -ne 0) {
        throw "Test failed: $executable"
    }
}

Write-Output "Native solution verification passed: $Version"
