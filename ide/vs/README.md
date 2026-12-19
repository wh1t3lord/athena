# Offline Visual Studio solutions

Здесь находятся **готовые `.sln` и `.vcxproj`**, а также generators для их обновления. Открытие solution в IDE не требует CMake configure или скачивания dependencies.

## Открыть solution

| Directory | IDE/toolchain | Solution | Projects |
| --- | --- | --- | --- |
| `vs13` | Visual Studio 2013, v120 | [athena.sln](vs13/athena.sln) | 3 core |
| `vs17` | Visual Studio 2017, v141 | [athena.sln](vs17/athena.sln) | 3 core |
| `vs19` | Visual Studio 2019, v142 | [athena.sln](vs19/athena.sln) | 9 core + applications |
| `vs22` | Visual Studio 2022, v143 | [athena.sln](vs22/athena.sln) | 9 core + applications |
| `vs26` | Visual Studio 2026, v145 | [athena.sln](vs26/athena.sln) | 9 core + applications |

Все projects используют относительные source/include paths. Object files, libraries, executables и logs записываются только в `build/ide/<version>`, а не рядом с исходниками.

## Структура projects

VS2013/VS2017:

- `athena_implementation_cpp11` — static library;
- `athena_c99_smoke` — C99 consumer;
- `athena_cpp11_smoke` — C++11 consumer.

VS2019/2022/2026 дополнительно содержат:

- `athena_implementation_cpp20`;
- `athena_cpp20_smoke` — C++20 consumer + C++11 implementation;
- `athena_cpp20_single_smoke` — implementation-as-C++20;
- `athena_conformance`;
- `athena_stress`;
- `athena_profiler`.

Project references связывают consumers с нужной implementation library.

## Генерация в build directory

```bat
rem Создать build/ide/<version>/athena.sln для всех IDEs
ide\vs\generate_all.bat
```

Для одной IDE:

```bat
ide\vs\vs22\generate.bat
```

Можно указать другой solution directory:

```bat
ide\vs\vs22\generate.bat D:\work\athena-vs22
```

Независимо от solution directory, compiled output создаётся в repository `build/ide/vs22`.

## Обновление committed solutions

```bat
ide\vs\generate_committed.bat
```

Эта команда перезаписывает `.sln/.vcxproj` в `ide/vs/vsXX`. Изменения затем нужно проверить сборкой и включить в commit.

`ide/vs/common/Generate-NativeSolution.ps1` является единым generator для v120/v141/v142/v143/v145. VS2013 использует тот же native generator, поэтому отсутствие поддержки VS2013 в новых CMake versions не влияет на workflow.

## Generate + rebuild + applications

```bat
ide\vs\verify_all.bat
```

Или отдельно:

```bat
ide\vs\vs13\verify.bat
ide\vs\vs17\verify.bat
ide\vs\vs19\verify.bat
ide\vs\vs22\verify.bat
ide\vs\vs26\verify.bat
```

Для проверки именно committed solution без повторной генерации можно вызвать `Invoke-NativeVerify.ps1` с `-SolutionDir ide\vs\<version>`.

Покрытие:

- VS2013: `Debug/Release × Win32/x64`, два executable в каждой конфигурации.
- VS2017: x64 Debug, два core executable.
- VS2019/2022/2026: x64 Debug Rebuild и все семь core/application executables.

## Требования

- Windows PowerShell для generation и native verify.
- MSBuild, выбранный через `vswhere` для VS2017–VS2026.
- VS2013 `vcvarsall.bat` для v120.
- CMake не требуется для native solutions; корневой CMake workflow остаётся доступен отдельно.

VS2013 root определяется через `VS120COMNTOOLS` или явно:

```bat
set ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0
ide\vs\vs13\verify.bat
```

Generated object/output directories не коммитятся. Сами `.sln/.vcxproj` намеренно включены в репозиторий.
