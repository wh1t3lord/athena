@echo off
setlocal
for %%I in ("%~dp0..\..\..") do set "ATHENA_ROOT=%%~fI"
call "%~dp0generate.bat" %* || exit /b 1
set "ATHENA_BUILD=%ATHENA_ROOT%\build\ide\vs17"
if not "%~1"=="" set "ATHENA_BUILD=%~f1"
cmake --build "%ATHENA_BUILD%" --config Debug --parallel 2 || exit /b 1
ctest --test-dir "%ATHENA_BUILD%" -C Debug --output-on-failure || exit /b 1
