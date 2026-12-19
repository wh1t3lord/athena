@echo off
setlocal
for %%V in (vs13 vs17 vs19 vs22 vs26) do (
    echo Verifying %%V...
    call "%~dp0%%V\verify.bat" || exit /b 1
)
echo All Visual Studio generators and tests passed.
