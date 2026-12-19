<div align="center">

# ATHENA

**Single-header UI infrastructure для линейных данных, ограниченной памяти и offline rendering.**

C99 API · C++11 implementation · C++20 integration · без external dependencies в core

[![CI](https://github.com/wh1t3lord/athena/actions/workflows/ci.yml/badge.svg)](https://github.com/wh1t3lord/athena/actions/workflows/ci.yml)
![C99](https://img.shields.io/badge/C-99-00599C?logo=c&logoColor=white)
![C++](https://img.shields.io/badge/C%2B%2B-11%20%2F%2020-00599C?logo=cplusplus&logoColor=white)
![MSVC](https://img.shields.io/badge/MSVC-2013--2026-68217A?logo=visualstudio&logoColor=white)
![WSL](https://img.shields.io/badge/WSL-GCC%20%7C%20Clang-F05032?logo=linux&logoColor=white)
[![License](https://img.shields.io/badge/license-Apache%202.0-3DA639)](LICENSE)

</div>

---

## Быстрый обзор

Athena проектируется как data-oriented UI library: линейные DOM/layout/paint structures, компактные indices, ограниченные memory pools, precomputed binary packages и batching для разных GPU backends.

**Сейчас завершён infrastructure этап 0.** Он включает рабочий single-header, language interoperability, versioned binary header, native Visual Studio solutions, C++20 applications, manifests и CI.

> HTML/CSS parsing, DOM, baker, layout и graphics rendering находятся в следующих этапах [`TASKS.md`](TASKS.md). Полная поддержка HTML/CSS пока не заявляется.

### Что уже работает

| Область | Реализовано |
| --- | --- |
| Single header | `athena.h`, `ATHENA_IMPLEMENTATION`, удалённый `athena.cpp` |
| Языки | C99 declarations, C++11 implementation, C++20 consumers |
| Unicode | UTF-8 views/validation, `char8_t`, `std::u8string` |
| Binary contract | 64-byte header, format/ABI/directory versions, feature bitmaps |
| Visual Studio | Готовые solutions для VS2013–VS2026 и offline regeneration |
| Applications | `athena_conformance`, `athena_stress`, `athena_profiler` |
| Tests | 9 numbered cases с отдельными README |
| Standards inventory | HTML/XHTML, 66 CSS records, 36/36 Level 3 modules, RML/RCSS |
| CI | Windows, Linux, macOS; Debug/Release; hosted и legacy workflows |

## Быстрый старт

### 1. Подключите implementation

В одном `.cpp` файле:

```cpp
#define ATHENA_IMPLEMENTATION
#include "athena.h"
```

В остальных файлах достаточно:

```cpp
#include "athena.h"
```

Core не требует Freetype, Boost, ANTLR или другие packages.

### 2. Используйте C99 API

```c
#include "athena.h"

#include <stdio.h>

int main(void)
{
    const athena_version_t version = athena_get_version();
    printf("Athena %u.%u.%u\n",
           (unsigned)version.major,
           (unsigned)version.minor,
           (unsigned)version.patch);
    return 0;
}
```

C99 consumer может линковаться с implementation, собранной как C++11.

### 3. Используйте C++20 и `char8_t`

```cpp
#include "athena.h"

#include <string>

int main()
{
    const std::u8string text = u8"Привет, Athena \U0001F600";
    const athena_text_view_t view = athena::make_text_view(
        text.data(), static_cast<uint32_t>(text.size()));

    return athena_text_view_is_valid_utf8(view) ? 0 : 1;
}
```

C ABI передаёт только UTF-8 bytes и explicit size. `char8_t` и STL types не попадают в ABI. Для C99 и MSVC v120 non-ASCII данные передаются через UTF-8 byte arrays или resources.

## Готовые Visual Studio solutions

Откройте нужный `athena.sln` напрямую — CMake configure не требуется.

| IDE | Toolset | Solution | Projects |
| --- | --- | --- | --- |
| VS2013 | v120 | [`ide/vs/vs13/athena.sln`](ide/vs/vs13/athena.sln) | 3 core |
| VS2017 | v141 | [`ide/vs/vs17/athena.sln`](ide/vs/vs17/athena.sln) | 3 core |
| VS2019 | v142 | [`ide/vs/vs19/athena.sln`](ide/vs/vs19/athena.sln) | 9 core + apps |
| VS2022 | v143 | [`ide/vs/vs22/athena.sln`](ide/vs/vs22/athena.sln) | 9 core + apps |
| VS2026 | v145 | [`ide/vs/vs26/athena.sln`](ide/vs/vs26/athena.sln) | 9 core + apps |

Все projects используют относительные пути. Build output записывается только в `build/ide/<version>`.

### Offline workflow

```bat
rem Создать build-tree solutions для всех IDEs
ide\vs\generate_all.bat

rem Обновить committed .sln/.vcxproj
ide\vs\generate_committed.bat

rem Rebuild и запуск applications для всех toolchains
ide\vs\verify_all.bat
```

VS2013 root при нестандартном расположении:

```bat
set ATHENA_VS13_ROOT=D:\Program Files (x86)\Microsoft Visual Studio 12.0
```

Подробности и команды для одной IDE: [`ide/vs/README.md`](ide/vs/README.md).

## Сборка через CMake

Доступны два независимых переключателя:

```text
ATHENA_BUILD_TESTS         ON/OFF, default ON
ATHENA_BUILD_APPLICATIONS  ON/OFF, default ON
```

<details>
<summary><strong>VS2022 / VS2019 / VS2026</strong></summary>

```bat
cmake -S . -B build/vs22 -G "Visual Studio 17 2022" -A x64
cmake --build build/vs22 --config Debug --parallel 2
ctest --test-dir build/vs22 -C Debug --output-on-failure
```

Для VS2019/2026 используются `Visual Studio 16 2019` и `Visual Studio 18 2026`.

</details>

<details>
<summary><strong>VS2017</strong></summary>

```bat
cmake -S . -B build/vs17 -G "Visual Studio 15 2017" -A x64
cmake --build build/vs17 --config Debug --parallel 2
ctest --test-dir build/vs17 -C Debug --output-on-failure
```

VS2013/VS2017 проверяют C++11 core. C++20 applications создаются только на поддерживающих toolchains.

</details>

<details>
<summary><strong>WSL GCC / Clang</strong></summary>

```sh
# GCC
cmake -S /mnt/d/prj/cpp/athena \
      -B /mnt/d/prj/cpp/athena/build/wsl-gcc \
      -G Ninja -DCMAKE_BUILD_TYPE=Debug \
      -DCMAKE_C_COMPILER=gcc -DCMAKE_CXX_COMPILER=g++
cmake --build /mnt/d/prj/cpp/athena/build/wsl-gcc --parallel 2
ctest --test-dir /mnt/d/prj/cpp/athena/build/wsl-gcc --output-on-failure

# Clang: та же конфигурация с build/wsl-clang, clang и clang++
```

</details>

## Applications

### `athena_conformance`

```sh
athena_conformance --root . --list
athena_conformance --root . --case 000005
athena_conformance --root . --smoke
```

Ordered manifest, README validation, выбор case, циклическая Left/Right navigation и held-key repeat с delay 350 ms и interval 90 ms.

### `athena_stress`

```sh
athena_stress --smoke
athena_stress --frames 32 --tasks 64 --mode simulation-render
athena_stress --frames 32 --tasks 64 --mode tasks
```

Render-thread, simulation/render и task-system modes сравниваются по одинаковому checksum, числу operations и frames.

### `athena_profiler`

```sh
athena_profiler --smoke
athena_profiler --frames 16 --nodes 100000
```

Heavy-document counters и integrated CPU/GPU overlay в том же output. На infrastructure этапе samples явно помечены `simulated`; hardware timestamps и Tracy transport добавляются на profiling/backend этапе.

## Tests и спецификации

Каждый тест имеет стабильный номер и собственную документацию:

```text
tests/cases/NNNNNN_slug/README.md
```

README содержит:

- что тестируется и normative references;
- входные conditions и environment;
- ожидаемое поведение;
- pass criteria;
- команды запуска и developer notes.

| Manifest | Назначение |
| --- | --- |
| [`tests/manifest.txt`](tests/manifest.txt) | Ordered test registry |
| [`tests/standards/html.txt`](tests/standards/html.txt) | HTML 1.0–5.3 и XHTML profiles |
| [`tests/standards/css.txt`](tests/standards/css.txt) | CSS1/2/2.1, Level 3 и related families |
| [`tests/standards/rml.txt`](tests/standards/rml.txt) | RML/RCSS inventory |
| [`tests/standards/references.txt`](tests/standards/references.txt) | Pinned specs, WPT и browser references |

Проверка metadata и committed solutions:

```sh
python3 tools/check_manifests.py
```

## CI/CD

### Hosted matrix

[`.github/workflows/ci.yml`](.github/workflows/ci.yml) содержит отдельный manifests job и восемь build jobs:

| OS | Compiler | Configurations |
| --- | --- | --- |
| Windows | MSVC | Debug, Release |
| Ubuntu | GCC | Debug, Release |
| Ubuntu | Clang | Debug, Release |
| macOS | AppleClang | Debug, Release |

Каждая job выполняет configure, build, CTest и applications-only build.

### Legacy toolchains

[`.github/workflows/legacy-windows.yml`](.github/workflows/legacy-windows.yml) запускается вручную на self-hosted runner:

- VS2013, VS2017, VS2019, VS2022, VS2026;
- WSL GCC и Clang;
- проверенные offline generators и native solutions.

## Структура репозитория

```text
athena.h                 Single-header library
apps/                    Три C++20 applications
ide/vs/                  Committed solutions и native generators
tests/cases/             Numbered tests + README
tests/standards/         Pinned standards inventory
tests/support/           Shared implementation translation units
tools/check_manifests.py Metadata and solutions validator
.github/workflows/       Hosted и legacy CI
AGENTS.md                Правила разработки
TASKS.md                 Этапы и статусы
HISTORY.md               Изменения и verification
```

## Разработка

- [`AGENTS.md`](AGENTS.md) — memory policy, ABI, no-exceptions, no-global-state, binary invariants и commit checklist.
- [`TASKS.md`](TASKS.md) — roadmap по памяти, binary packages, HTML/CSS/RML, SVG, Lottie, video и backends.
- [`HISTORY.md`](HISTORY.md) — фактически выполненная работа и результаты проверок.

Перед каждым `git acp` выполняются применимые compiler checks и запускаются applications.

## Лицензия

[Apache License 2.0](LICENSE).
