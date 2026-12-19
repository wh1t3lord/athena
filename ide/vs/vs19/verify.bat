@echo off
setlocal
for %%I in ("%~dp0..\..\..") do set "ATHENA_ROOT=%%~fI"
call "%~dp0generate.bat" %* || exit /b 1
set "ATHENA_BUILD=%ATHENA_ROOT%\build\ide\vs19"
if not "%~1"=="" set "ATHENA_BUILD=%~f1"
powershell.exe -NoProfile -ExecutionPolicy Bypass -File "%~dp0..\common\Invoke-NativeVerify.ps1" -RootDir "%ATHENA_ROOT%" -SolutionDir "%ATHENA_BUILD%" -Version vs19 -VsWhereRange "[16.0,17.0)" -IncludeCpp20
exit /b %ERRORLEVEL%
