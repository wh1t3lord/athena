param(
    [Parameter(Mandatory = $true)][string]$RootDir,
    [Parameter(Mandatory = $true)][string]$OutputDir
)

& "$PSScriptRoot\..\common\Generate-NativeSolution.ps1" `
    -RootDir $RootDir `
    -OutputDir $OutputDir `
    -OutputName 'vs13' `
    -Toolset 'v120' `
    -ToolsVersion '12.0' `
    -VisualStudioName 'Visual Studio 2013'
exit $LASTEXITCODE
