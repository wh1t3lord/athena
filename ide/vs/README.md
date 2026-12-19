# Offline Visual Studio generators

Все generators работают локально без скачивания dependencies. Исходники и tests подключаются из repository root.

## Каталоги

| Directory | IDE/toolchain | Generator mechanism |
| --- | --- | --- |
| `vs13` | Visual Studio 2013, v120 | Native PowerShell `.sln/.vcxproj` generator |
| `vs17` | Visual Studio 2017 | CMake `Visual Studio 15 2017` |
| `vs19` | Visual Studio 2019 | CMake `Visual Studio 16 2019` |
| `vs22` | Visual Studio 2022 | CMake `Visual Studio 17 2022` |
| `vs26` | Visual Studio 2026 | CMake `Visual Studio 18 2026` |

VS2013 использует native generator, поскольку CMake 4.3 больше не предоставляет `Visual Studio 12 2013`. PowerShell script создаёт v120 projects и solution с относительными source paths, static library и project references.

## Generate

```bat
ide\vs\vs22\generate.bat
```

По умолчанию output создаётся в `build/ide/<version>`. Другой output можно передать первым аргументом:

```bat
ide\vs\vs22\generate.bat D:\work\athena-vs22
```

Сгенерировать все versions:

```bat
ide\vs\generate_all.bat
```

Общие `generate_all.bat` и `verify_all.bat` используют отдельные default output directories для каждой IDE. Пользовательский output поддерживается при индивидуальном вызове versioned generator.

## Generate + build + tests

```bat
ide\vs\vs13\verify.bat
ide\vs\vs17\verify.bat
ide\vs\vs19\verify.bat
ide\vs\vs22\verify.bat
ide\vs\vs26\verify.bat
```

Проверить всё последовательно:

```bat
ide\vs\verify_all.bat
```

Покрытие:

- VS2013: `Debug/Release × Win32/x64`, оба core executable запускаются в каждой конфигурации.
- VS2017: x64 Debug, 2 core CTest.
- VS2019/2022/2026: x64 Debug, 7 core/application CTest и три C++20 applications.

## Требования

- CMake на `PATH` для VS2017–VS2026.
- Windows PowerShell для VS2013 generator.
- MSBuild через VS2013 `vcvarsall.bat` для VS2013 verify.
- VS2013 ищется через `VS120COMNTOOLS`, затем по установленным C:/D: paths. Нестандартный путь задаётся явно:

```bat
set ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0
ide\vs\vs13\verify.bat
```

Generated projects и build output не коммитятся.
