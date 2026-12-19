@echo off
setlocal
for %%V in (vs13 vs17 vs19 vs22 vs26) do (
    call "%~dp0%%V\generate.bat" "%~dp0%%V" || exit /b 1
)
echo All committed Visual Studio solutions were regenerated.
