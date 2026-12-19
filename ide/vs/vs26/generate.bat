@echo off
setlocal
for %%I in ("%~dp0..\..\..") do set "ATHENA_ROOT=%%~fI"
set "ATHENA_BUILD=%ATHENA_ROOT%\build\ide\vs26"
if not "%~1"=="" set "ATHENA_BUILD=%~f1"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0..\common\Generate-NativeSolution.ps1" -RootDir "%ATHENA_ROOT%" -OutputDir "%ATHENA_BUILD%" -OutputName vs26 -Toolset v145 -ToolsVersion 18.0 -VisualStudioName "Visual Studio 2026" -IncludeCpp20
exit /b %ERRORLEVEL%
