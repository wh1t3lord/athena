# 000008 — Offline Visual Studio generators

## Что тестируется

Проверяются committed `.sln/.vcxproj`, их генерация и реальная сборка для VS2013, VS2017, VS2019, VS2022 и VS2026 без скачивания dependencies. Проверяются также relative source paths, отсутствие output рядом с исходниками и запуск полученных executables.

## References

- `ide/vs/README.md`.
- `ide/vs/vsXX/athena.sln` и связанные `.vcxproj`.
- `ide/vs/common/Generate-NativeSolution.ps1` и `Invoke-NativeVerify.ps1`.
- Versioned `generate.bat` и `verify.bat`.
- `AGENTS.md`, локальная compiler matrix.

Browser reference не применяется: проверяется build integration.

## Входные условия

- Локальные VS2013 v120, VS2017, VS2019, VS2022 и VS2026.
- CMake 4.3.2 и Windows PowerShell.
- VS2013 root определяется через `VS120COMNTOOLS` или `ATHENA_VS13_ROOT`.
- Output создаётся в `build/ide/<version>` и не включается в commit.

## Ожидаемое поведение

- Все пять `ide/vs/vsXX/athena.sln` существуют и открываются через MSBuild без CMake configure.
- VS2013/2017 содержат три projects, современные IDEs — девять projects.
- Project references корректно связывают executables с implementation.
- VS2013 собирает и запускает `Debug/Release × Win32/x64`.
- VS2017 выполняет x64 Debug Rebuild и запускает два core executables.
- VS2019/2022/2026 выполняют x64 Debug Rebuild и запускают все семь core/application executables.
- `generate_all.bat` создаёт build-tree solutions; `generate_committed.bat` обновляет committed solutions.
- `verify_all.bat` останавливается при первой ошибке и завершается успехом только после всех compilers.

## Критерии прохождения

Все generators выполняются offline. Отсутствуют absolute source paths в generated VS2013 project files, MSBuild errors, compiler warnings, failed tests и crashes applications.

## Запуск

```bat
ide\vs\generate_all.bat
ide\vs\verify_all.bat
```

Для нестандартного VS2013 installation path:

```bat
set ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0
ide\vs\vs13\verify.bat
```
