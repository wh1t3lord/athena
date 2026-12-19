# 000008 — Offline Visual Studio generators

## Что тестируется

Проверяется генерация и реальная сборка проектов для VS2013, VS2017, VS2019, VS2022 и VS2026 без скачивания dependencies. Проверяются также relative source paths и запуск полученных executables.

## References

- `ide/vs/README.md`.
- `ide/vs/vs13/generate.ps1` и `ide/vs/vs13/verify.bat`.
- Versioned `generate.bat` и `verify.bat` для остальных IDE.
- `AGENTS.md`, локальная compiler matrix.

Browser reference не применяется: проверяется build integration.

## Входные условия

- Локальные VS2013 v120, VS2017, VS2019, VS2022 и VS2026.
- CMake 4.3.2 и Windows PowerShell.
- VS2013 root определяется через `VS120COMNTOOLS` или `ATHENA_VS13_ROOT`.
- Output создаётся в `build/ide/<version>` и не включается в commit.

## Ожидаемое поведение

- VS2013 создаёт readable `.sln` и три `.vcxproj`: C++11 static library, C99 consumer и C++11 consumer.
- Project references корректно связывают executables с implementation.
- VS2013 собирает и запускает `Debug/Release × Win32/x64`.
- VS2017 создаёт x64 Debug и проходит 2 core tests.
- VS2019/2022/2026 создают x64 Debug и проходят 7 core/application tests.
- `generate_all.bat` создаёт все solutions без сборки.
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
