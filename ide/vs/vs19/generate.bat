@echo off
setlocal
for %%I in ("%~dp0..\..\..") do set "ATHENA_ROOT=%%~fI"
set "ATHENA_BUILD=%ATHENA_ROOT%\build\ide\vs19"
if not "%~1"=="" set "ATHENA_BUILD=%~f1"
cmake -S "%ATHENA_ROOT%" -B "%ATHENA_BUILD%" -G "Visual Studio 16 2019" -A x64
exit /b %ERRORLEVEL%
