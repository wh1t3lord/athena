@echo off
setlocal
for %%I in ("%~dp0..\..\..") do set "ATHENA_ROOT=%%~fI"
set "ATHENA_BUILD=%ATHENA_ROOT%\build\ide\vs17"
if not "%~1"=="" set "ATHENA_BUILD=%~f1"
cmake -S "%ATHENA_ROOT%" -B "%ATHENA_BUILD%" -G "Visual Studio 15 2017" -A x64
exit /b %ERRORLEVEL%
