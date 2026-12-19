@echo off
setlocal
for %%I in ("%~dp0..\..\..") do set "ATHENA_ROOT=%%~fI"
set "ATHENA_BUILD=%ATHENA_ROOT%\build\ide\vs13"
if not "%~1"=="" set "ATHENA_BUILD=%~f1"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0generate.ps1" -RootDir "%ATHENA_ROOT%" -OutputDir "%ATHENA_BUILD%"
exit /b %ERRORLEVEL%
