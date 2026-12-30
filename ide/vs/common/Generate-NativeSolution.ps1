param(
    [Parameter(Mandatory = $true)][string]$RootDir,
    [Parameter(Mandatory = $true)][string]$OutputDir,
    [Parameter(Mandatory = $true)][string]$OutputName,
    [Parameter(Mandatory = $true)][string]$Toolset,
    [Parameter(Mandatory = $true)][string]$ToolsVersion,
    [Parameter(Mandatory = $true)][string]$VisualStudioName,
    [switch]$IncludeCpp20
)

$ErrorActionPreference = "Stop"
$root = [IO.Path]::GetFullPath($RootDir).TrimEnd('\')
$output = [IO.Path]::GetFullPath($OutputDir).TrimEnd('\')
[IO.Directory]::CreateDirectory($output) | Out-Null

function Get-RelativeRoot {
    $base = New-Object Uri(($output + '\'))
    $target = New-Object Uri(($root + '\'))
    return $base.MakeRelativeUri($target).ToString().Replace('/', '\')
}

$relativeRoot = Get-RelativeRoot
$utf8 = New-Object System.Text.UTF8Encoding($false)

function Write-TextFile {
    param([string]$Path, [string]$Content)
    [IO.File]::WriteAllText($Path, $Content, $utf8)
}

function Xml([string]$Value) {
    return [Security.SecurityElement]::Escape($Value)
}

$configurationMetadata = @()
$projectPropertyGroups = @()
$projectConfiguration = @()
foreach ($platform in @('Win32', 'x64')) {
    foreach ($configuration in @('Debug', 'Release')) {
        $configurationMetadata += @"
        <ProjectConfiguration Include="$configuration|$platform">
            <Configuration>$configuration</Configuration>
            <Platform>$platform</Platform>
        </ProjectConfiguration>
"@
        $debugLibraries = if ($configuration -eq 'Debug') { 'true' } else { 'false' }
        $projectPropertyGroups += @"
    <PropertyGroup Condition="`'`$(Configuration)`|`$(Platform)`'=='$configuration|$platform'" Label="Configuration">
        <ConfigurationType>__TYPE__</ConfigurationType>
        <UseDebugLibraries>$debugLibraries</UseDebugLibraries>
        <PlatformToolset>$Toolset</PlatformToolset>
        <CharacterSet>MultiByte</CharacterSet>
    </PropertyGroup>
"@
        $projectConfiguration += @"
        __GUID__.$configuration|$platform.ActiveCfg = $configuration|$platform
        __GUID__.$configuration|$platform.Build.0 = $configuration|$platform
"@
    }
}

function Write-Project {
    param(
        [string]$Name,
        [string]$Guid,
        [string]$Type,
        [string]$Source,
        [string]$ReferenceName,
        [string]$ReferenceGuid,
        [string]$Definitions,
        [switch]$IncludeHeader,
        [switch]$Cpp20
    )

    $metadata = ($configurationMetadata -join "`n")
    $propertyGroups = ($projectPropertyGroups -join "`n") -replace '__TYPE__', $Type
    $languageStandard = ''
    if ($Cpp20) {
        $languageStandard = @"
            <LanguageStandard>stdcpp20</LanguageStandard>
            <AdditionalOptions>/utf-8 /Zc:__cplusplus %(AdditionalOptions)</AdditionalOptions>
"@
    }

    $nativeLibraries = ''
    if ($Name -eq 'athena_conformance') {
        $nativeLibraries = '<AdditionalDependencies>windowscodecs.lib;%(AdditionalDependencies)</AdditionalDependencies>'
    }

    $featureDefinitions = if ([string]::IsNullOrEmpty($Definitions)) { '' } else { ';' + $Definitions }
    $definitionGroups = @()
    foreach ($platform in @('Win32', 'x64')) {
        foreach ($configuration in @('Debug', 'Release')) {
            $debug = $configuration -eq 'Debug'
            $runtime = if ($debug) { 'MultiThreadedDebug' } else { 'MultiThreaded' }
            $optimization = if ($debug) { 'Disabled' } else { 'MaxSpeed' }
            $debugLibs = if ($debug) { 'true' } else { 'false' }
            $definitionGroups += @"
    <ItemDefinitionGroup Condition="`'`$(Configuration)`|`$(Platform)`'=='$configuration|$platform'">
        <ClCompile>
            <WarningLevel>Level4</WarningLevel>
            <TreatWarningAsError>true</TreatWarningAsError>
            <Optimization>$optimization</Optimization>
            <PreprocessorDefinitions>_HAS_EXCEPTIONS=0$featureDefinitions;_CONSOLE;%(PreprocessorDefinitions)</PreprocessorDefinitions>
            <AdditionalIncludeDirectories>`$(ProjectDir)$relativeRoot;%(AdditionalIncludeDirectories)</AdditionalIncludeDirectories>
            <RuntimeLibrary>$runtime</RuntimeLibrary>
            <ExceptionHandling>false</ExceptionHandling>
            <RuntimeTypeInfo>false</RuntimeTypeInfo>
            <DebugInformationFormat>ProgramDatabase</DebugInformationFormat>
$languageStandard
        </ClCompile>
        <Link>$nativeLibraries
            <SubSystem>Console</SubSystem>
            <GenerateDebugInformation>true</GenerateDebugInformation>
        </Link>
    </ItemDefinitionGroup>
"@
        }
    }

    $outputGroups = @()
    foreach ($platform in @('Win32', 'x64')) {
        foreach ($configuration in @('Debug', 'Release')) {
            $outputGroups += @"
    <PropertyGroup Condition="`'`$(Configuration)`|`$(Platform)`'=='$configuration|$platform'">
        <OutDir>`$(AthenaRoot)build\ide\$OutputName\out\$platform\$configuration\</OutDir>
        <IntDir>`$(AthenaRoot)build\ide\$OutputName\obj\$Name\$platform\$configuration\</IntDir>
        <TargetName>$Name</TargetName>
    </PropertyGroup>
"@
        }
    }

    $reference = ''
    if ($ReferenceName) {
        $reference = @"
    <ItemGroup>
        <ProjectReference Include="`$(ProjectDir)$ReferenceName.vcxproj">
            <Project>$ReferenceGuid</Project>
            <LinkLibraryDependencies>true</LinkLibraryDependencies>
        </ProjectReference>
    </ItemGroup>
"@
    }

    $header = ''
    if ($IncludeHeader) {
        $header = @"
    <ItemGroup>
        <ClInclude Include="${relativeRoot}athena.h" />
    </ItemGroup>
"@
    }

    $escapedSource = Xml ($relativeRoot + $Source)
    $project = @"
<?xml version="1.0" encoding="utf-8"?>
<Project DefaultTargets="Build" ToolsVersion="$ToolsVersion" xmlns="http://schemas.microsoft.com/developer/msbuild/2003">
    <ItemGroup Label="ProjectConfigurations">
$metadata
    </ItemGroup>
    <PropertyGroup Label="Globals">
        <ProjectGuid>$Guid</ProjectGuid>
        <Keyword>Win32Proj</Keyword>
        <RootNamespace>$Name</RootNamespace>
        <ProjectName>$Name</ProjectName>
    </PropertyGroup>
    <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.Default.props" />
$propertyGroups
    <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.props" />
    <ImportGroup Label="ExtensionSettings" />
    <ImportGroup Label="PropertySheets">
        <Import Project="`$(UserRootDir)\Microsoft.Cpp.`$(Platform).user.props" Condition="exists('`$(UserRootDir)\Microsoft.Cpp.`$(Platform).user.props')" Label="LocalAppDataPlatform" />
    </ImportGroup>
    <PropertyGroup Label="UserMacros" />
    <PropertyGroup>
        <AthenaRoot>`$(ProjectDir)$relativeRoot</AthenaRoot>
    </PropertyGroup>
$($outputGroups -join "`n")
$($definitionGroups -join "`n")
    <ItemGroup>
        <ClCompile Include="$escapedSource" />
    </ItemGroup>
$header
$reference
    <Import Project="`$(VCTargetsPath)\Microsoft.Cpp.targets" />
    <ImportGroup Label="ExtensionTargets" />
</Project>
"@
    Write-TextFile -Path (Join-Path $output "$Name.vcxproj") -Content $project
}

$projects = @(
    @{ Name = 'athena_implementation_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000001}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false },
    @{ Name = 'athena_implementation_minimal_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000093}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_minimal_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false },
    @{ Name = 'athena_implementation_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_HTML20_ENABLED=0;ATHENA_HTML32_ENABLED=0;ATHENA_HTML401_ENABLED=0;ATHENA_XHTML_ENABLED=0;ATHENA_HTML50_ENABLED=0;ATHENA_HTML50_CONTROLS_ENABLED=0;ATHENA_MEDIA_ENABLED=0;ATHENA_STRING_ENABLED=0;ATHENA_JSON_ENABLED=0;ATHENA_SOURCE_COMPILE_ENABLED=0' },
    @{ Name = 'athena_c99_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000002}'; Type = 'Application'; Source = 'tests\cases\000001_c99_cpp11_interop\c99_consumer.c'; ReferenceName = 'athena_implementation_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000001}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000003}'; Type = 'Application'; Source = 'tests\cases\000002_cpp11_cpp11_interop\cpp11_consumer.cpp'; ReferenceName = 'athena_implementation_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000001}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_fixed_memory_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000010}'; Type = 'Application'; Source = 'tests\cases\000010_fixed_memory_resources\fixed_memory_smoke.cpp'; ReferenceName = 'athena_implementation_minimal_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000093}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_implementation_realloc_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000011}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_realloc_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false },
    @{ Name = 'athena_monotonic_memory_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000012}'; Type = 'Application'; Source = 'tests\cases\000011_monotonic_memory_growth\monotonic_memory_smoke.cpp'; ReferenceName = 'athena_implementation_realloc_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000011}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_fixed_vector_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000013}'; Type = 'Application'; Source = 'tests\cases\000012_vector_fixed_storage\vector_fixed_smoke.cpp'; ReferenceName = 'athena_implementation_minimal_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000093}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_growth_vector_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000014}'; Type = 'Application'; Source = 'tests\cases\000013_vector_growth\vector_growth_smoke.cpp'; ReferenceName = 'athena_implementation_realloc_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000011}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_inplace_span_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000015}'; Type = 'Application'; Source = 'tests\cases\000014_inplace_vector_span\inplace_span_smoke.cpp'; ReferenceName = 'athena_implementation_minimal_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000093}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_chunked_vector_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000016}'; Type = 'Application'; Source = 'tests\cases\000015_chunked_vector_growth\chunked_vector_smoke.cpp'; ReferenceName = 'athena_implementation_realloc_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000011}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_container_counters_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000017}'; Type = 'Application'; Source = 'tests\cases\000016_container_counters\container_counters_smoke.cpp'; ReferenceName = 'athena_implementation_realloc_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000011}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_memory_stress_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000018}'; Type = 'Application'; Source = 'tests\cases\000017_memory_stress\memory_stress_smoke.cpp'; ReferenceName = 'athena_implementation_realloc_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000011}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_implementation_offset_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000019}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_offset_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false },
    @{ Name = 'athena_offset_allocator_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000020}'; Type = 'Application'; Source = 'tests\cases\000018_offset_allocator\offset_allocator_smoke.cpp'; ReferenceName = 'athena_implementation_offset_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000019}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_offset_allocator_model_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000021}'; Type = 'Application'; Source = 'tests\cases\000019_offset_allocator_model\offset_allocator_model_smoke.cpp'; ReferenceName = 'athena_implementation_offset_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000019}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_implementation_streaming_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000022}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_streaming_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false },
    @{ Name = 'athena_streaming_policy_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000023}'; Type = 'Application'; Source = 'tests\cases\000020_adaptive_streaming_policy\streaming_policy_smoke.c'; ReferenceName = 'athena_implementation_streaming_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000022}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_cpu_stream_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000024}'; Type = 'Application'; Source = 'tests\cases\000021_cpu_streaming\cpu_stream_smoke.cpp'; ReferenceName = 'athena_implementation_streaming_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000022}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_gpu_stream_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000025}'; Type = 'Application'; Source = 'tests\cases\000022_gpu_streaming\gpu_stream_smoke.cpp'; ReferenceName = 'athena_implementation_streaming_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000022}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_implementation_package_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000026}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_package_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false },
    @{ Name = 'athena_package_directory_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000027}'; Type = 'Application'; Source = 'tests\cases\000023_package_directory\package_directory_smoke.c'; ReferenceName = 'athena_implementation_package_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000026}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_package_loader_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000028}'; Type = 'Application'; Source = 'tests\cases\000024_two_read_loader\package_loader_smoke.c'; ReferenceName = 'athena_implementation_package_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000026}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_implementation_bake_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_bake_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false },
    @{ Name = 'athena_bake_writer_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000030}'; Type = 'Application'; Source = 'tests\cases\000025_deterministic_bake\bake_writer_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_document_manifest_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000033}'; Type = 'Application'; Source = 'tests\cases\000027_document_manifest\document_manifest_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_resource_graph_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000035}'; Type = 'Application'; Source = 'tests\cases\000029_resource_graph\resource_graph_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_compatibility_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000037}'; Type = 'Application'; Source = 'tests\cases\000031_compatibility\compatibility_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_unknown_sections_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000038}'; Type = 'Application'; Source = 'tests\cases\000032_unknown_sections\compat_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_semantic_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000041}'; Type = 'Application'; Source = 'tests\cases\000034_semantic_image\semantic_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_semantic_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000042}'; Type = 'Application'; Source = 'tests\cases\000034_semantic_image\semantic_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_stream_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000045}'; Type = 'Application'; Source = 'tests\cases\000036_semantic_stream\stream_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_stream_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000046}'; Type = 'Application'; Source = 'tests\cases\000036_semantic_stream\stream_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_layout_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000049}'; Type = 'Application'; Source = 'tests\cases\000038_layout_image\layout_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_layout_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000050}'; Type = 'Application'; Source = 'tests\cases\000038_layout_image\layout_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_paint_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000053}'; Type = 'Application'; Source = 'tests\cases\000040_paint_frame\paint_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_paint_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000054}'; Type = 'Application'; Source = 'tests\cases\000040_paint_frame\paint_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_reference_offscreen_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000057}'; Type = 'Application'; Source = 'tests\cases\000042_reference_offscreen\reference_offscreen_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_reference_text_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000058}'; Type = 'Application'; Source = 'tests\cases\000043_reference_text\reference_text_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_reference_clips_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000060}'; Type = 'Application'; Source = 'tests\cases\000045_reference_clips\reference_clips_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_d3d11_offscreen_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000062}'; Type = 'Application'; Source = 'tests\cases\000046_d3d11_offscreen\d3d11_offscreen_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_source_to_pixel_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000068}'; Type = 'Application'; Source = 'tests\cases\000047_source_to_pixel\source_to_pixel_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_zoom_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000071}'; Type = 'Application'; Source = 'tests\cases\000048_zoom_025\zoom_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_zoom_d3d11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000072}'; Type = 'Application'; Source = 'tests\cases\000048_zoom_025\zoom_d3d11_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_zoom_session_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000073}'; Type = 'Application'; Source = 'tests\cases\000059_zoom_sessions\zoom_sessions_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_zoom_wrapping_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000074}'; Type = 'Application'; Source = 'tests\cases\000061_zoom_wrapping\wrapping_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_feature_registry_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000079}'; Type = 'Application'; Source = 'tests\cases\001156_feature_registry\feature_registry_smoke.c'; ReferenceName = ''; ReferenceGuid = ''; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html10_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000007A}'; Type = 'Application'; Source = 'tests\cases\001157_html10_draft\html10_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_shared_strings_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000007E}'; Type = 'Application'; Source = 'tests\cases\001158_shared_strings\shared_strings_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_from_memory_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000082}'; Type = 'Application'; Source = 'tests\cases\001159_from_memory\from_memory_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_from_memory_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000083}'; Type = 'Application'; Source = 'tests\cases\001159_from_memory\from_memory_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_SOURCE_COMPILE_ENABLED=0' },
    @{ Name = 'athena_from_memory_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000084}'; Type = 'Application'; Source = 'tests\cases\001159_from_memory\from_memory_cpp11_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_implementation_from_memory_fixed_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000086}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_from_memory_fixed_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false },
    @{ Name = 'athena_from_memory_fixed_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000087}'; Type = 'Application'; Source = 'tests\cases\001159_from_memory\from_memory_smoke.c'; ReferenceName = 'athena_implementation_from_memory_fixed_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000086}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000089}'; Type = 'Application'; Source = 'tests\cases\001160_html20_forms\html20_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html20_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000008A}'; Type = 'Application'; Source = 'tests\cases\001160_html20_forms\html20_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html20_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000008B}'; Type = 'Application'; Source = 'tests\cases\001160_html20_forms\html20_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML20_ENABLED=0' },
    @{ Name = 'athena_html32_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000008E}'; Type = 'Application'; Source = 'tests\cases\001161_html32_tables\html32_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html32_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000008F}'; Type = 'Application'; Source = 'tests\cases\001161_html32_tables\html32_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html32_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000090}'; Type = 'Application'; Source = 'tests\cases\001161_html32_tables\html32_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML32_ENABLED=0' },
    @{ Name = 'athena_html401_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000005D}'; Type = 'Application'; Source = 'tests\cases\001162_html401_profiles\html401_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html401_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000005E}'; Type = 'Application'; Source = 'tests\cases\001162_html401_profiles\html401_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html401_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000005F}'; Type = 'Application'; Source = 'tests\cases\001162_html401_profiles\html401_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML401_ENABLED=0' },
    @{ Name = 'athena_xhtml_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A0}'; Type = 'Application'; Source = 'tests\cases\001168_xhtml_profiles\xhtml_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_xhtml_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A1}'; Type = 'Application'; Source = 'tests\cases\001168_xhtml_profiles\xhtml_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_xhtml_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A2}'; Type = 'Application'; Source = 'tests\cases\001168_xhtml_profiles\xhtml_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_XHTML_ENABLED=0' },
    @{ Name = 'athena_html50_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A5}'; Type = 'Application'; Source = 'tests\cases\001169_html50_parser\html50_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A6}'; Type = 'Application'; Source = 'tests\cases\001169_html50_parser\html50_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A7}'; Type = 'Application'; Source = 'tests\cases\001169_html50_parser\html50_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_ENABLED=0' },
    @{ Name = 'athena_html50_forms_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000AD}'; Type = 'Application'; Source = 'tests\cases\001170_html50_forms\html50_forms_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_forms_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000AE}'; Type = 'Application'; Source = 'tests\cases\001170_html50_forms\html50_forms_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_forms_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000AF}'; Type = 'Application'; Source = 'tests\cases\001170_html50_forms\html50_forms_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_ENABLED=0' },
    @{ Name = 'athena_html50_values_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B2}'; Type = 'Application'; Source = 'tests\cases\001171_html50_input_values\html50_values_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_values_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B3}'; Type = 'Application'; Source = 'tests\cases\001171_html50_input_values\html50_values_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_constraints_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B6}'; Type = 'Application'; Source = 'tests\cases\001172_html50_constraints\html50_constraints_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_constraints_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B7}'; Type = 'Application'; Source = 'tests\cases\001172_html50_constraints\html50_constraints_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_constraints_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B8}'; Type = 'Application'; Source = 'tests\cases\001172_html50_constraints\html50_constraints_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_ENABLED=0' },
    @{ Name = 'athena_html50_pattern_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000BB}'; Type = 'Application'; Source = 'tests\cases\001173_html50_pattern\html50_pattern_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_pattern_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000BC}'; Type = 'Application'; Source = 'tests\cases\001173_html50_pattern\html50_pattern_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_pattern_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000BD}'; Type = 'Application'; Source = 'tests\cases\001173_html50_pattern\html50_pattern_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_ENABLED=0' },
    @{ Name = 'athena_html50_activated_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C0}'; Type = 'Application'; Source = 'tests\cases\001174_html50_activated_forms\html50_activated_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_activated_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C1}'; Type = 'Application'; Source = 'tests\cases\001174_html50_activated_forms\html50_activated_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_activated_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C2}'; Type = 'Application'; Source = 'tests\cases\001174_html50_activated_forms\html50_activated_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_ENABLED=0' },
    @{ Name = 'athena_html50_snapshot_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C5}'; Type = 'Application'; Source = 'tests\cases\001175_html50_form_snapshots\html50_snapshot_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_snapshot_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C6}'; Type = 'Application'; Source = 'tests\cases\001175_html50_form_snapshots\html50_snapshot_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_snapshot_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C7}'; Type = 'Application'; Source = 'tests\cases\001175_html50_form_snapshots\html50_snapshot_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_ENABLED=0' },
    @{ Name = 'athena_html50_controls_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000CA}'; Type = 'Application'; Source = 'tests\cases\001176_html50_controls\html50_controls_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_controls_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000CB}'; Type = 'Application'; Source = 'tests\cases\001176_html50_controls\html50_controls_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_controls_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000CC}'; Type = 'Application'; Source = 'tests\cases\001176_html50_controls\html50_controls_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_CONTROLS_ENABLED=0' },
    @{ Name = 'athena_html50_controls_d3d11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000CD}'; Type = 'Application'; Source = 'tests\cases\001176_html50_controls\html50_controls_d3d11_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_media_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D0}'; Type = 'Application'; Source = 'tests\cases\001177_html50_media\html50_media_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_media_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D1}'; Type = 'Application'; Source = 'tests\cases\001177_html50_media\html50_media_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html50_media_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D2}'; Type = 'Application'; Source = 'tests\cases\001177_html50_media\html50_media_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_MEDIA_ENABLED=0' },
    @{ Name = 'athena_implementation_html51_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D5}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_HTML51_ENABLED=0' },
    @{ Name = 'athena_html51_temporal_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D6}'; Type = 'Application'; Source = 'tests\cases\001181_html51_temporal\html51_temporal_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html51_temporal_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D7}'; Type = 'Application'; Source = 'tests\cases\001181_html51_temporal\html51_temporal_disabled_smoke.c'; ReferenceName = 'athena_implementation_html51_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000D5}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML51_ENABLED=0' },
    @{ Name = 'athena_implementation_html52_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D9}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_HTML52_ENABLED=0' },
    @{ Name = 'athena_html52_delta_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000DA}'; Type = 'Application'; Source = 'tests\cases\001182_html52_delta\html52_delta_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html52_delta_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000DB}'; Type = 'Application'; Source = 'tests\cases\001182_html52_delta\html52_delta_disabled_smoke.c'; ReferenceName = 'athena_implementation_html52_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000D9}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML52_ENABLED=0' },
    @{ Name = 'athena_implementation_html53_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000DD}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_HTML53_ENABLED=0' },
    @{ Name = 'athena_html53_delta_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000DE}'; Type = 'Application'; Source = 'tests\cases\001183_html53_delta\html53_delta_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_html53_delta_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000DF}'; Type = 'Application'; Source = 'tests\cases\001183_html53_delta\html53_delta_disabled_smoke.c'; ReferenceName = 'athena_implementation_html53_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000DD}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML53_ENABLED=0' },
    @{ Name = 'athena_implementation_dom_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E1}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_DOM_MUTATIONS_ENABLED=0' },
    @{ Name = 'athena_dom_mutation_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E2}'; Type = 'Application'; Source = 'tests\cases\001184_dom_mutations\dom_mutation_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_dom_mutation_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E3}'; Type = 'Application'; Source = 'tests\cases\001184_dom_mutations\dom_mutation_disabled_smoke.c'; ReferenceName = 'athena_implementation_dom_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000E1}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_DOM_MUTATIONS_ENABLED=0' },
    @{ Name = 'athena_implementation_dom_fixed_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E5}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_REALLOCATION_ENABLED=0' },
    @{ Name = 'athena_dom_mutation_fixed_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E6}'; Type = 'Application'; Source = 'tests\cases\001184_dom_mutations\dom_mutation_fixed_smoke.c'; ReferenceName = 'athena_implementation_dom_fixed_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000E5}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_REALLOCATION_ENABLED=0' },
    @{ Name = 'athena_implementation_comments_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E7}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_HTML50_COMMENTS_ENABLED=0' },
    @{ Name = 'athena_comment_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E8}'; Type = 'Application'; Source = 'tests\cases\001185_html50_comments\comment_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_comment_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E9}'; Type = 'Application'; Source = 'tests\cases\001185_html50_comments\comment_disabled_smoke.c'; ReferenceName = 'athena_implementation_comments_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000E7}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_COMMENTS_ENABLED=0' },
    @{ Name = 'athena_implementation_document_nodes_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000EB}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_HTML50_DOCUMENT_NODES_ENABLED=0' },
    @{ Name = 'athena_document_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000EC}'; Type = 'Application'; Source = 'tests\cases\001187_html50_document_nodes\document_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_document_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000ED}'; Type = 'Application'; Source = 'tests\cases\001187_html50_document_nodes\document_disabled_smoke.c'; ReferenceName = 'athena_implementation_document_nodes_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000EB}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_HTML50_DOCUMENT_NODES_ENABLED=0' },
    @{ Name = 'athena_pmr_string_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000062}'; Type = 'Application'; Source = 'tests\cases\001163_pmr_string\pmr_string_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_pmr_string_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000063}'; Type = 'Application'; Source = 'tests\cases\001163_pmr_string\pmr_string_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_STRING_ENABLED=0' },
    @{ Name = 'athena_json_sax_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000095}'; Type = 'Application'; Source = 'tests\cases\001164_stream_json\json_sax_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_json_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000096}'; Type = 'Application'; Source = 'tests\cases\001164_stream_json\json_disabled_smoke.c'; ReferenceName = 'athena_implementation_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000094}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_JSON_ENABLED=0' },
    @{ Name = 'athena_json_stream_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000097}'; Type = 'Application'; Source = 'tests\cases\001165_json_stream\json_stream_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_json_fixed_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000098}'; Type = 'Application'; Source = 'tests\cases\001165_json_stream\json_fixed_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_json_serialize_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000099}'; Type = 'Application'; Source = 'tests\cases\001166_json_serialization\json_serialize_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_json_external_default_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000009D}'; Type = 'Application'; Source = 'tests\cases\001167_boost_json_adapter\boost_json_default_smoke.c'; ReferenceName = 'athena_implementation_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000001}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_implementation_css1_color_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F1}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_COLOR_ENABLED=0' },
    @{ Name = 'athena_css1_color_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F2}'; Type = 'Application'; Source = 'tests\cases\001191_css1_color\css1_color_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_color_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F3}'; Type = 'Application'; Source = 'tests\cases\001191_css1_color\css1_color_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_color_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000F1}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_COLOR_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_background_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F4}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BACKGROUND_ENABLED=0' },
    @{ Name = 'athena_css1_background_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F5}'; Type = 'Application'; Source = 'tests\cases\001192_css1_background\css1_background_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_background_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F6}'; Type = 'Application'; Source = 'tests\cases\001192_css1_background\css1_background_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_background_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000F4}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BACKGROUND_ENABLED=0' },
    @{ Name = 'athena_css1_position_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F7}'; Type = 'Application'; Source = 'tests\cases\001193_css1_background_position\css1_position_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_position_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F8}'; Type = 'Application'; Source = 'tests\cases\001193_css1_background_position\css1_position_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_background_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000F4}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BACKGROUND_ENABLED=0' },
    @{ Name = 'athena_css1_shorthand_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000F9}'; Type = 'Application'; Source = 'tests\cases\001194_css1_background_shorthand\css1_shorthand_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_shorthand_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000FA}'; Type = 'Application'; Source = 'tests\cases\001194_css1_background_shorthand\css1_shorthand_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_background_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000F4}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BACKGROUND_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_spacing_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000FB}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_SPACING_ENABLED=0' },
    @{ Name = 'athena_css1_spacing_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000FC}'; Type = 'Application'; Source = 'tests\cases\001195_css1_text_spacing\css1_spacing_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_spacing_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000FD}'; Type = 'Application'; Source = 'tests\cases\001195_css1_text_spacing\css1_spacing_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_spacing_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000FB}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_SPACING_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_decoration_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000FE}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_DECORATION_ENABLED=0' },
    @{ Name = 'athena_css1_decoration_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000FF}'; Type = 'Application'; Source = 'tests\cases\001196_css1_text_decoration\css1_decoration_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_decoration_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000100}'; Type = 'Application'; Source = 'tests\cases\001196_css1_text_decoration\css1_decoration_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_decoration_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-0000000000FE}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_DECORATION_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_transform_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000101}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_TRANSFORM_ENABLED=0' },
    @{ Name = 'athena_css1_transform_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000102}'; Type = 'Application'; Source = 'tests\cases\001197_css1_text_transform\css1_transform_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_transform_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000103}'; Type = 'Application'; Source = 'tests\cases\001197_css1_text_transform\css1_transform_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_transform_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000101}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_TRANSFORM_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_align_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000104}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_ALIGN_ENABLED=0' },
    @{ Name = 'athena_css1_align_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000105}'; Type = 'Application'; Source = 'tests\cases\001198_css1_text_align\css1_align_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_align_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000106}'; Type = 'Application'; Source = 'tests\cases\001198_css1_text_align\css1_align_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_align_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000104}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_ALIGN_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_indent_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000107}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_INDENT_ENABLED=0' },
    @{ Name = 'athena_css1_indent_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000108}'; Type = 'Application'; Source = 'tests\cases\001199_css1_text_indent\css1_indent_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_indent_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000109}'; Type = 'Application'; Source = 'tests\cases\001199_css1_text_indent\css1_indent_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_indent_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000107}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_INDENT_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_vertical_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000010A}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_VERTICAL_ALIGN_ENABLED=0' },
    @{ Name = 'athena_css1_vertical_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000010B}'; Type = 'Application'; Source = 'tests\cases\001200_css1_vertical_align\css1_vertical_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_vertical_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000010C}'; Type = 'Application'; Source = 'tests\cases\001200_css1_vertical_align\css1_vertical_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_vertical_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000010A}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_VERTICAL_ALIGN_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_margin_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000010D}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_MARGIN_ENABLED=0' },
    @{ Name = 'athena_css1_margin_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000010E}'; Type = 'Application'; Source = 'tests\cases\001201_css1_margins\css1_margin_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_margin_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000010F}'; Type = 'Application'; Source = 'tests\cases\001201_css1_margins\css1_margin_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_margin_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000010D}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_MARGIN_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_padding_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000110}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_PADDING_ENABLED=0' },
    @{ Name = 'athena_css1_padding_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000111}'; Type = 'Application'; Source = 'tests\cases\001202_css1_padding\css1_padding_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_padding_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000112}'; Type = 'Application'; Source = 'tests\cases\001202_css1_padding\css1_padding_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_padding_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000110}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_PADDING_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_border_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000113}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BORDER_WIDTH_ENABLED=0' },
    @{ Name = 'athena_css1_border_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000114}'; Type = 'Application'; Source = 'tests\cases\001203_css1_border_width\css1_border_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_border_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000115}'; Type = 'Application'; Source = 'tests\cases\001203_css1_border_width\css1_border_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_border_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000113}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BORDER_WIDTH_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_border_color_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000116}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BORDER_COLOR_ENABLED=0' },
    @{ Name = 'athena_css1_border_color_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000117}'; Type = 'Application'; Source = 'tests\cases\001204_css1_border_color\css1_border_color_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_border_color_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000118}'; Type = 'Application'; Source = 'tests\cases\001204_css1_border_color\css1_border_color_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_border_color_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000116}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BORDER_COLOR_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_border_style_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000119}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BORDER_STYLE_ENABLED=0' },
    @{ Name = 'athena_css1_border_style_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000011A}'; Type = 'Application'; Source = 'tests\cases\001205_css1_border_style\css1_border_style_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_border_style_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000011B}'; Type = 'Application'; Source = 'tests\cases\001205_css1_border_style\css1_border_style_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_border_style_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000119}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BORDER_STYLE_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_border_shorthand_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000011C}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BORDER_SHORTHAND_ENABLED=0' },
    @{ Name = 'athena_css1_border_shorthand_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000011D}'; Type = 'Application'; Source = 'tests\cases\001206_css1_border_shorthand\css1_border_shorthand_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_border_shorthand_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000011E}'; Type = 'Application'; Source = 'tests\cases\001206_css1_border_shorthand\css1_border_shorthand_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_border_shorthand_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000011C}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BORDER_SHORTHAND_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_display_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000011F}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_DISPLAY_ENABLED=0' },
    @{ Name = 'athena_css1_display_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000120}'; Type = 'Application'; Source = 'tests\cases\001207_css1_display\css1_display_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_display_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000121}'; Type = 'Application'; Source = 'tests\cases\001207_css1_display\css1_display_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_display_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000011F}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_DISPLAY_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_float_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000122}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_FLOAT_ENABLED=0' },
    @{ Name = 'athena_css1_float_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000123}'; Type = 'Application'; Source = 'tests\cases\001208_css1_float_clear\css1_float_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_float_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000124}'; Type = 'Application'; Source = 'tests\cases\001208_css1_float_clear\css1_float_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_float_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000122}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_FLOAT_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_list_style_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000125}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_LIST_STYLE_ENABLED=0' },
    @{ Name = 'athena_css1_list_style_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000126}'; Type = 'Application'; Source = 'tests\cases\001209_css1_list_style\css1_list_style_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_list_style_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000127}'; Type = 'Application'; Source = 'tests\cases\001209_css1_list_style\css1_list_style_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_list_style_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000125}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_LIST_STYLE_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_box_size_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000128}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BOX_SIZE_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_white_space_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000129}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_WHITE_SPACE_ENABLED=0' },
    @{ Name = 'athena_css1_box_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000012A}'; Type = 'Application'; Source = 'tests\cases\001210_css1_box_whitespace\css1_box_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_box_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000012B}'; Type = 'Application'; Source = 'tests\cases\001210_css1_box_whitespace\css1_box_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_box_size_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000128}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_BOX_SIZE_ENABLED=0' },
    @{ Name = 'athena_css1_white_space_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000012C}'; Type = 'Application'; Source = 'tests\cases\001210_css1_box_whitespace\css1_white_space_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_white_space_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000129}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_WHITE_SPACE_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_cascade_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000012D}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_CASCADE_ENABLED=0' },
    @{ Name = 'athena_css1_cascade_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000012E}'; Type = 'Application'; Source = 'tests\cases\001211_css1_cascade\css1_cascade_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_cascade_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000012F}'; Type = 'Application'; Source = 'tests\cases\001211_css1_cascade\css1_cascade_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_cascade_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000012D}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_CASCADE_ENABLED=0' },
    @{ Name = 'athena_implementation_css1_pseudo_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000130}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS1_PSEUDO_ENABLED=0' },
    @{ Name = 'athena_css1_pseudo_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000131}'; Type = 'Application'; Source = 'tests\cases\001212_css1_pseudo\css1_pseudo_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css1_pseudo_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000132}'; Type = 'Application'; Source = 'tests\cases\001212_css1_pseudo\css1_pseudo_disabled_smoke.c'; ReferenceName = 'athena_implementation_css1_pseudo_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000130}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS1_PSEUDO_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_selectors_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000133}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_SELECTORS_ENABLED=0' },
    @{ Name = 'athena_css2_selectors_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000134}'; Type = 'Application'; Source = 'tests\cases\001214_css2_selectors\css2_selectors_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_selectors_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000135}'; Type = 'Application'; Source = 'tests\cases\001214_css2_selectors\css2_selectors_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_selectors_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000133}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_SELECTORS_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_origins_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000136}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_CASCADE_ORIGINS_ENABLED=0' },
    @{ Name = 'athena_css2_origins_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000137}'; Type = 'Application'; Source = 'tests\cases\001215_css2_cascade_origins\css2_origins_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_origins_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000138}'; Type = 'Application'; Source = 'tests\cases\001215_css2_cascade_origins\css2_origins_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_origins_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000136}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_CASCADE_ORIGINS_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_text_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000139}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_TEXT_ENABLED=0' },
    @{ Name = 'athena_css2_text_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000013A}'; Type = 'Application'; Source = 'tests\cases\001216_css2_text\css2_text_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_text_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000013B}'; Type = 'Application'; Source = 'tests\cases\001216_css2_text\css2_text_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_text_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000139}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_TEXT_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_position_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000013C}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_POSITION_ENABLED=0' },
    @{ Name = 'athena_css2_position_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000013D}'; Type = 'Application'; Source = 'tests\cases\001217_css2_position\css2_position_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_position_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000013E}'; Type = 'Application'; Source = 'tests\cases\001217_css2_position\css2_position_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_position_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000013C}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_POSITION_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_sizing_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000013F}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_SIZING_ENABLED=0' },
    @{ Name = 'athena_css2_sizing_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000140}'; Type = 'Application'; Source = 'tests\cases\001218_css2_sizing\css2_sizing_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_sizing_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000141}'; Type = 'Application'; Source = 'tests\cases\001218_css2_sizing\css2_sizing_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_sizing_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000013F}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_SIZING_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_table_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000142}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_TABLE_ENABLED=0' },
    @{ Name = 'athena_css2_tables_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000143}'; Type = 'Application'; Source = 'tests\cases\001219_css2_tables\css2_tables_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_tables_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000144}'; Type = 'Application'; Source = 'tests\cases\001219_css2_tables\css2_tables_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_table_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000142}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_TABLE_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_content_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000145}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_CONTENT_ENABLED=0' },
    @{ Name = 'athena_css2_content_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000146}'; Type = 'Application'; Source = 'tests\cases\001220_css2_content\css2_content_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_content_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000147}'; Type = 'Application'; Source = 'tests\cases\001220_css2_content\css2_content_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_content_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000145}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_CONTENT_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_outline_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000148}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_OUTLINE_ENABLED=0;ATHENA_CSS2_CURSOR_ENABLED=0' },
    @{ Name = 'athena_css2_outline_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000149}'; Type = 'Application'; Source = 'tests\cases\001221_css2_outline_cursor\css2_outline_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_outline_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000014A}'; Type = 'Application'; Source = 'tests\cases\001221_css2_outline_cursor\css2_outline_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_outline_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000148}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_OUTLINE_ENABLED=0;ATHENA_CSS2_CURSOR_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_page_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000014B}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_PAGE_ENABLED=0' },
    @{ Name = 'athena_css2_pages_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000014C}'; Type = 'Application'; Source = 'tests\cases\001222_css2_pages\css2_pages_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_pages_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000014D}'; Type = 'Application'; Source = 'tests\cases\001222_css2_pages\css2_pages_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_page_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000014B}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_PAGE_ENABLED=0' },
    @{ Name = 'athena_implementation_css2_aural_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-00000000014E}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS2_AURAL_ENABLED=0' },
    @{ Name = 'athena_css2_aural_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000014F}'; Type = 'Application'; Source = 'tests\cases\001223_css2_aural\css2_aural_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css2_aural_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000150}'; Type = 'Application'; Source = 'tests\cases\001223_css2_aural\css2_aural_disabled_smoke.c'; ReferenceName = 'athena_implementation_css2_aural_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-00000000014E}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS2_AURAL_ENABLED=0' },
    @{ Name = 'athena_css2_acceptance_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000151}'; Type = 'Application'; Source = 'tests\cases\001224_css2_acceptance\css2_acceptance_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_implementation_css21_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000152}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS21_ENABLED=0' },
    @{ Name = 'athena_css21_delta_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000153}'; Type = 'Application'; Source = 'tests\cases\001225_css21_delta\css21_delta_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css21_delta_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000154}'; Type = 'Application'; Source = 'tests\cases\001225_css21_delta\css21_delta_disabled_smoke.c'; ReferenceName = 'athena_implementation_css21_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000152}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS21_ENABLED=0' },
    @{ Name = 'athena_css21_list_font_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000155}'; Type = 'Application'; Source = 'tests\cases\001226_css21_list_font\css21_list_font_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css21_list_font_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000156}'; Type = 'Application'; Source = 'tests\cases\001226_css21_list_font\css21_list_font_disabled_smoke.c'; ReferenceName = 'athena_implementation_css21_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000152}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS21_ENABLED=0' },
    @{ Name = 'athena_css21_table_content_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000157}'; Type = 'Application'; Source = 'tests\cases\001227_css21_table_content\css21_table_content_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css21_table_content_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000158}'; Type = 'Application'; Source = 'tests\cases\001227_css21_table_content\css21_table_content_disabled_smoke.c'; ReferenceName = 'athena_implementation_css21_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000152}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS21_ENABLED=0' },
    @{ Name = 'athena_implementation_css_syntax3_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000159}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS_SYNTAX3_ENABLED=0' },
    @{ Name = 'athena_css_syntax3_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000160}'; Type = 'Application'; Source = 'tests\cases\001229_css_syntax3_tokens\css_syntax3_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css_syntax3_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000161}'; Type = 'Application'; Source = 'tests\cases\001229_css_syntax3_tokens\css_syntax3_disabled_smoke.c'; ReferenceName = 'athena_implementation_css_syntax3_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000159}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS_SYNTAX3_ENABLED=0' },
    @{ Name = 'athena_implementation_css_values3_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000162}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS_VALUES3_ENABLED=0' },
    @{ Name = 'athena_css_values3_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000163}'; Type = 'Application'; Source = 'tests\cases\001230_css_values3\css_values3_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css_values3_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000164}'; Type = 'Application'; Source = 'tests\cases\001230_css_values3\css_values3_disabled_smoke.c'; ReferenceName = 'athena_implementation_css_values3_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000162}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS_VALUES3_ENABLED=0' },
    @{ Name = 'athena_implementation_css_namespaces3_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000165}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS_NAMESPACES3_ENABLED=0' },
    @{ Name = 'athena_css_namespaces3_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000166}'; Type = 'Application'; Source = 'tests\cases\001231_css_namespaces3\css_namespaces3_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css_namespaces3_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000167}'; Type = 'Application'; Source = 'tests\cases\001231_css_namespaces3\css_namespaces3_disabled_smoke.c'; ReferenceName = 'athena_implementation_css_namespaces3_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000165}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS_NAMESPACES3_ENABLED=0' },
    @{ Name = 'athena_implementation_css_grammar3_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000168}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS_GRAMMAR3_ENABLED=0' },
    @{ Name = 'athena_css_grammar3_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000169}'; Type = 'Application'; Source = 'tests\cases\001232_css_grammar3\css_grammar3_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css_grammar3_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000170}'; Type = 'Application'; Source = 'tests\cases\001232_css_grammar3\css_grammar3_disabled_smoke.c'; ReferenceName = 'athena_implementation_css_grammar3_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000168}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS_GRAMMAR3_ENABLED=0' },
    @{ Name = 'athena_implementation_css_cascade3_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000171}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CSS_CASCADE3_ENABLED=0' },
    @{ Name = 'athena_css3_cascade_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000172}'; Type = 'Application'; Source = 'tests\cases\001233_css3_cascade\css3_cascade_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_css3_cascade_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000173}'; Type = 'Application'; Source = 'tests\cases\001233_css3_cascade\css3_cascade_disabled_smoke.c'; ReferenceName = 'athena_implementation_css_cascade3_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000171}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CSS_CASCADE3_ENABLED=0' },
    @{ Name = 'athena_implementation_selectors3_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000174}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_SELECTORS3_ENABLED=0' },
    @{ Name = 'athena_selectors3_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000175}'; Type = 'Application'; Source = 'tests\cases\001234_selectors3\selectors3_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_selectors3_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000176}'; Type = 'Application'; Source = 'tests\cases\001234_selectors3\selectors3_disabled_smoke.c'; ReferenceName = 'athena_implementation_selectors3_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000174}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_SELECTORS3_ENABLED=0' },
    @{ Name = 'athena_implementation_conditional3_disabled_cpp11'; Guid = '{0D7A950B-C582-4B8C-9301-000000000177}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp11.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $false; Definitions = 'ATHENA_CONDITIONAL3_ENABLED=0' },
    @{ Name = 'athena_conditional3_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000178}'; Type = 'Application'; Source = 'tests\cases\001235_conditional3\conditional3_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
    @{ Name = 'athena_conditional3_disabled_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000179}'; Type = 'Application'; Source = 'tests\cases\001235_conditional3\conditional3_disabled_smoke.c'; ReferenceName = 'athena_implementation_conditional3_disabled_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000177}'; Header = $false; Cpp20 = $false; Definitions = 'ATHENA_CONDITIONAL3_ENABLED=0' },
    @{ Name = 'athena_css3_acceptance_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000180}'; Type = 'Application'; Source = 'tests\cases\001236_css3_cascade_acceptance\acceptance_smoke.c'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false }
)

if (-not $IncludeCpp20) {
    $projects += @(
        @{ Name = 'athena_reference_image_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000059}'; Type = 'Application'; Source = 'tests\cases\000044_reference_image\reference_image_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
        @{ Name = 'athena_reference_clips_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000061}'; Type = 'Application'; Source = 'tests\cases\000045_reference_clips\reference_clips_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
        @{ Name = 'athena_zoom_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000075}'; Type = 'Application'; Source = 'tests\cases\000048_zoom_025\zoom_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
        @{ Name = 'athena_html10_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000007B}'; Type = 'Application'; Source = 'tests\cases\001157_html10_draft\html10_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false },
        @{ Name = 'athena_shared_strings_cpp11_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000007F}'; Type = 'Application'; Source = 'tests\cases\001158_shared_strings\shared_strings_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $false }
    )
}

if ($IncludeCpp20) {
    $projects += @(
        @{ Name = 'athena_implementation_cpp20'; Guid = '{0D7A950B-C582-4B8C-9301-000000000004}'; Type = 'StaticLibrary'; Source = 'tests\support\implementation_cpp20.cpp'; ReferenceName = ''; ReferenceGuid = ''; Header = $true; Cpp20 = $true },
        @{ Name = 'athena_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000005}'; Type = 'Application'; Source = 'tests\cases\000003_cpp20_cpp11_interop\cpp20_consumer.cpp'; ReferenceName = 'athena_implementation_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000001}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_cpp20_single_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000006}'; Type = 'Application'; Source = 'tests\cases\000003_cpp20_cpp11_interop\cpp20_consumer.cpp'; ReferenceName = 'athena_implementation_cpp20'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000004}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_conformance'; Guid = '{0D7A950B-C582-4B8C-9301-000000000007}'; Type = 'Application'; Source = 'apps\conformance\main.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_stress'; Guid = '{0D7A950B-C582-4B8C-9301-000000000008}'; Type = 'Application'; Source = 'apps\stress\main.cpp'; ReferenceName = 'athena_implementation_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000001}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_profiler'; Guid = '{0D7A950B-C582-4B8C-9301-000000000009}'; Type = 'Application'; Source = 'apps\profiler\main.cpp'; ReferenceName = 'athena_implementation_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000001}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_bake'; Guid = '{0D7A950B-C582-4B8C-9301-000000000031}'; Type = 'Application'; Source = 'tools\athena_bake.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_bake_cli_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000032}'; Type = 'Application'; Source = 'tests\cases\000026_bake_cli\bake_cli_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_multi_document_cli_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000034}'; Type = 'Application'; Source = 'tests\cases\000028_multi_document_cli\multi_document_cli_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_resource_cli_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000036}'; Type = 'Application'; Source = 'tests\cases\000030_resource_cli\resource_cli_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_unknown_sections_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000039}'; Type = 'Application'; Source = 'tests\cases\000032_unknown_sections\compat_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_golden_rebuild_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000040}'; Type = 'Application'; Source = 'tests\cases\000033_golden_rebuild\golden_rebuild_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_semantic_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000043}'; Type = 'Application'; Source = 'tests\cases\000034_semantic_image\semantic_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_semantic_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000044}'; Type = 'Application'; Source = 'tests\cases\000035_semantic_cli\semantic_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_stream_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000047}'; Type = 'Application'; Source = 'tests\cases\000036_semantic_stream\stream_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_stream_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000048}'; Type = 'Application'; Source = 'tests\cases\000037_semantic_stream_cli\stream_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_layout_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000051}'; Type = 'Application'; Source = 'tests\cases\000038_layout_image\layout_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_layout_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000052}'; Type = 'Application'; Source = 'tests\cases\000039_layout_cli\layout_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_paint_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000055}'; Type = 'Application'; Source = 'tests\cases\000040_paint_frame\paint_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_paint_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000056}'; Type = 'Application'; Source = 'tests\cases\000041_paint_cli\paint_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_reference_offscreen_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000063}'; Type = 'Application'; Source = 'tests\cases\000042_reference_offscreen\reference_offscreen_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_reference_text_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000064}'; Type = 'Application'; Source = 'tests\cases\000043_reference_text\reference_text_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_reference_image_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000065}'; Type = 'Application'; Source = 'tests\cases\000044_reference_image\reference_image_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_reference_image_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000066}'; Type = 'Application'; Source = 'tests\cases\000044_reference_image\reference_image_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_d3d11_offscreen_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000067}'; Type = 'Application'; Source = 'tests\cases\000046_d3d11_offscreen\d3d11_offscreen_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_source_to_pixel_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000069}'; Type = 'Application'; Source = 'tests\cases\000047_source_to_pixel\source_to_pixel_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_source_to_pixel_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000070}'; Type = 'Application'; Source = 'tests\cases\000047_source_to_pixel\source_to_pixel_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_zoom_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000076}'; Type = 'Application'; Source = 'tests\cases\000048_zoom_025\zoom_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_zoom_controls_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000077}'; Type = 'Application'; Source = 'tests\cases\000060_zoom_controls\zoom_controls_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_zoom_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000078}'; Type = 'Application'; Source = 'tests\cases\000048_zoom_025\zoom_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html10_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000007C}'; Type = 'Application'; Source = 'tests\cases\001157_html10_draft\html10_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html10_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000007D}'; Type = 'Application'; Source = 'tests\cases\001157_html10_draft\html10_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_shared_strings_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000080}'; Type = 'Application'; Source = 'tests\cases\001158_shared_strings\shared_strings_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_shared_strings_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000081}'; Type = 'Application'; Source = 'tests\cases\001158_shared_strings\shared_strings_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_from_memory_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000085}'; Type = 'Application'; Source = 'tests\cases\001159_from_memory\from_memory_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_from_memory_fixed_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000088}'; Type = 'Application'; Source = 'tests\cases\001159_from_memory\from_memory_consumer.cpp'; ReferenceName = 'athena_implementation_from_memory_fixed_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000086}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html20_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000008C}'; Type = 'Application'; Source = 'tests\cases\001160_html20_forms\html20_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html20_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000008D}'; Type = 'Application'; Source = 'tests\cases\001160_html20_forms\html20_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html32_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000091}'; Type = 'Application'; Source = 'tests\cases\001161_html32_tables\html32_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html32_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000092}'; Type = 'Application'; Source = 'tests\cases\001161_html32_tables\html32_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html401_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000060}'; Type = 'Application'; Source = 'tests\cases\001162_html401_profiles\html401_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html401_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000061}'; Type = 'Application'; Source = 'tests\cases\001162_html401_profiles\html401_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_xhtml_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A3}'; Type = 'Application'; Source = 'tests\cases\001168_xhtml_profiles\xhtml_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_xhtml_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A4}'; Type = 'Application'; Source = 'tests\cases\001168_xhtml_profiles\xhtml_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A8}'; Type = 'Application'; Source = 'tests\cases\001169_html50_parser\html50_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000A9}'; Type = 'Application'; Source = 'tests\cases\001169_html50_parser\html50_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_forms_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B0}'; Type = 'Application'; Source = 'tests\cases\001170_html50_forms\html50_forms_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_forms_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B1}'; Type = 'Application'; Source = 'tests\cases\001170_html50_forms\html50_forms_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_values_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B4}'; Type = 'Application'; Source = 'tests\cases\001171_html50_input_values\html50_values_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_values_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B5}'; Type = 'Application'; Source = 'tests\cases\001171_html50_input_values\html50_values_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_constraints_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000B9}'; Type = 'Application'; Source = 'tests\cases\001172_html50_constraints\html50_constraints_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_constraints_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000BA}'; Type = 'Application'; Source = 'tests\cases\001172_html50_constraints\html50_constraints_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_pattern_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000BE}'; Type = 'Application'; Source = 'tests\cases\001173_html50_pattern\html50_pattern_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_pattern_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000BF}'; Type = 'Application'; Source = 'tests\cases\001173_html50_pattern\html50_pattern_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_activated_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C3}'; Type = 'Application'; Source = 'tests\cases\001174_html50_activated_forms\html50_activated_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_activated_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C4}'; Type = 'Application'; Source = 'tests\cases\001174_html50_activated_forms\html50_activated_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_snapshot_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C8}'; Type = 'Application'; Source = 'tests\cases\001175_html50_form_snapshots\html50_snapshot_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_snapshot_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000C9}'; Type = 'Application'; Source = 'tests\cases\001175_html50_form_snapshots\html50_snapshot_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_controls_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000CE}'; Type = 'Application'; Source = 'tests\cases\001176_html50_controls\html50_controls_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_controls_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000CF}'; Type = 'Application'; Source = 'tests\cases\001176_html50_controls\html50_controls_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_media_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D3}'; Type = 'Application'; Source = 'tests\cases\001177_html50_media\html50_media_consumer.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html50_media_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D4}'; Type = 'Application'; Source = 'tests\cases\001177_html50_media\html50_media_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html51_temporal_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000D8}'; Type = 'Application'; Source = 'tests\cases\001181_html51_temporal\html51_temporal_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html52_delta_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000DC}'; Type = 'Application'; Source = 'tests\cases\001182_html52_delta\html52_delta_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_html53_delta_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E0}'; Type = 'Application'; Source = 'tests\cases\001183_html53_delta\html53_delta_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_dom_mutation_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000E4}'; Type = 'Application'; Source = 'tests\cases\001184_dom_mutations\dom_mutation_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_comment_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000EA}'; Type = 'Application'; Source = 'tests\cases\001185_html50_comments\comment_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_document_bake_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-0000000000EE}'; Type = 'Application'; Source = 'tests\cases\001187_html50_document_nodes\document_bake_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_pmr_string_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-000000000064}'; Type = 'Application'; Source = 'tests\cases\001163_pmr_string\pmr_string_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_json_sax_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000009A}'; Type = 'Application'; Source = 'tests\cases\001164_stream_json\json_sax_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_json_stream_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000009B}'; Type = 'Application'; Source = 'tests\cases\001165_json_stream\json_stream_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true },
        @{ Name = 'athena_json_serialize_cpp20_smoke'; Guid = '{0D7A950B-C582-4B8C-9301-00000000009C}'; Type = 'Application'; Source = 'tests\cases\001166_json_serialization\json_serialize_smoke.cpp'; ReferenceName = 'athena_implementation_bake_cpp11'; ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000029}'; Header = $false; Cpp20 = $true }
    )
}

$unifiedImplementation = 'athena_implementation_cpp11'
$redundantImplementations = @(
    'athena_implementation_bake_cpp11',
    'athena_implementation_realloc_cpp11',
    'athena_implementation_offset_cpp11',
    'athena_implementation_streaming_cpp11',
    'athena_implementation_package_cpp11'
)
$projects = @($projects | Where-Object { $redundantImplementations -notcontains $_.Name } | ForEach-Object {
    if ($redundantImplementations -contains $_.ReferenceName) {
        $_.ReferenceName = $unifiedImplementation
        $_.ReferenceGuid = '{0D7A950B-C582-4B8C-9301-000000000001}'
    }
    $_
})

foreach ($project in $projects) {
    Write-Project -Name $project.Name -Guid $project.Guid -Type $project.Type `
        -Source $project.Source -ReferenceName $project.ReferenceName `
        -ReferenceGuid $project.ReferenceGuid -IncludeHeader:$project.Header `
        -Cpp20:$project.Cpp20 -Definitions $project.Definitions
}

$solutionProjects = @()
$solutionConfigs = @()
foreach ($project in $projects) {
    $guid = $project.Guid
    $name = $project.Name
    $dependency = ''
    if ($project.ReferenceName) {
        $dependency = @"
        ProjectSection(ProjectDependencies) = postProject
            $($project.ReferenceGuid) = $($project.ReferenceGuid)
        EndProjectSection
"@
    }
    $solutionProjects += @"
Project("{8BC9CEB8-8B4A-11D0-8D11-00A0C91BC942}") = "$name", "$name.vcxproj", "$guid"
$dependency
EndProject
"@
    $configs = ($projectConfiguration -join "`n") -replace '__NAME__', $name
    $configs = $configs -replace '__GUID__', $guid
    $solutionConfigs += $configs
}

$solutionConfigurationPlatforms = @()
foreach ($platform in @('Win32', 'x64')) {
    foreach ($configuration in @('Debug', 'Release')) {
        $solutionConfigurationPlatforms += "        $configuration|$platform = $configuration|$platform"
    }
}

$solution = @"
Microsoft Visual Studio Solution File, Format Version 12.00
# $VisualStudioName
VisualStudioVersion = $ToolsVersion
MinimumVisualStudioVersion = 10.0.40219.1
$($solutionProjects -join "`n")
Global
    GlobalSection(SolutionConfigurationPlatforms) = preSolution
$($solutionConfigurationPlatforms -join "`n")
    EndGlobalSection
    GlobalSection(ProjectConfigurationPlatforms) = postSolution
$($solutionConfigs -join "`n")
    EndGlobalSection
    GlobalSection(SolutionProperties) = preSolution
        HideSolutionNode = FALSE
    EndGlobalSection
    GlobalSection(ExtensibilityGlobals) = postSolution
        SolutionGuid = {0D7A950B-C582-4B8C-9301-000000000010}
    EndGlobalSection
EndGlobal
"@

Write-TextFile -Path (Join-Path $output 'athena.sln') -Content $solution
Write-Output "Generated $VisualStudioName solution: $(Join-Path $output 'athena.sln')"
