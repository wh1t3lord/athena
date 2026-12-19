# Athena — история выполненной работы

## 2026-12-19 — Этап 0.1–0.3: базовый single-header и language interoperability

### Реализовано

1. **Single-header foundation (`athena.h`).**
   - Публичные declarations совместимы с C99.
   - Implementation написана в C++11 subset и компилируется как C++20.
   - `ATHENA_IMPLEMENTATION` включает implementation ровно в одном translation unit.
   - Старый `athena.cpp` удалён.
   - Добавлены table of contents и обрамляющие comments для секций 00–12.
   - Mutable global/static state отсутствует.

2. **Версии и статусы.**
   - `athena_version_t` использует три 16-bit поля.
   - Library version: `0.0.1`.
   - Binary format: `1.0.0`, serialization ABI `1`, directory version `1`, standards manifest `1`.
   - `athena_status_t` представлен `uint8_t`; добавлены базовые compatibility/validation status codes и `athena_status_string`.

3. **Feature bitmaps и runtime config.**
   - Четыре 16-bit words предоставляют 64 stable feature bit positions.
   - Добавлены compile-time feature macros со значением по умолчанию `0`.
   - `athena_config_t` содержит `struct_size`, `struct_version`, enabled/disabled bitmaps и зарезервированную memory configuration.
   - Conflicting bits и enabling unavailable features валидируются.
   - Текущий foundation не объявляет незавершённые subsystems скомпилированными.

4. **Binary package header.**
   - `athena_binary_header_t` имеет фиксированный размер 64 bytes.
   - Compile-time проверки фиксируют size и offsets `required_features=28`, `payload_size=52`.
   - Header содержит format/ABI/directory/baker/standards versions, HTML/CSS profiles, required/optional features, document metadata, payload size/alignment, environment и package flags.
   - Реализованы создание default header и проверки magic, header size, major/directory versions, ABI, profiles, alignment, reserved bytes и required features.
   - Более новый minor без новых required features принимается в соответствии с additive compatibility policy.

5. **UTF-8 и C++20.**
   - Добавлен `athena_text_view_t` с `const char*` и 32-bit byte size.
   - Реализованы explicit-size/null-terminated views, equality и UTF-8 validation.
   - Validation обрабатывает continuation bytes, overlong sequences, UTF-16 surrogates, значения выше `U+10FFFF`, truncated sequences и embedded null.
   - `ATHENA_TEXT`/`ATHENA_TEXT_VIEW` поддерживают C++ `u8` literals и C++20 `char8_t` через `__cpp_char8_t`.
   - C++20 adapters принимают `char8_t*`, включая `std::u8string::data()`, без копирования.
   - Для MSVC v120 добавлены отдельные compatibility branches: `throw()` вместо unsupported `noexcept` и ordinary ASCII literals вместо unsupported `u8` literals. Non-ASCII API остаётся byte-oriented UTF-8.

6. **CMake и smoke targets.**
   - Core не требует Freetype или другие external packages.
   - Добавлены C99, C++11 и C++20 targets с target-scoped language standards.
   - Добавлены mixed-link C++20 consumer + C++11 implementation и implementation-as-C++20.
   - VS2013/VS2017 автоматически исключают C++20 targets.
   - MSVC warnings как ошибки, GCC/Clang `-Wall -Wextra -Wpedantic -Werror`.
   - C++ implementation собирается с disabled exceptions; RTTI отключён на GCC/Clang.
   - Устранено дублирование default MSVC `/EHsc` перед отключением exceptions.

7. **Правила, backlog и тестовая документация.**
   - `AGENTS.md` фиксирует языки, memory policy, no-exceptions, no-global-state, binary invariants, shaders, threading, testing и commit checklist.
   - `TASKS.md` содержит этапы 0–11 и конкретные acceptance criteria.
   - Добавлен `tests/manifest.txt`.
   - Тесты `000001–000004` находятся в отдельных папках с README, references, inputs, expected behavior, pass criteria и командами запуска.
   - Общие implementation translation units вынесены в `tests/support` и не дублируются между cases.

### Исправленные проблемы verification

- MSVC warning C4310 в UTF-8 test constants устранён через unsigned byte arrays и pointer conversion без constant truncation.
- MSVC v120 warning C4127 от `do/while(0)` test macro устранён изменением macro form без подавления warnings.
- Для MSVC v120 устранены ошибки C3646 (`noexcept`) и C2065 (`u8`).
- Первая VS2013 probe показала, что Windows slash options в Git Bash требуют `//`; последующие запуски использовали `cmd.exe //d //c`.

### Фактическая проверка

| Toolchain | Конфигурации | Результат |
| --- | --- | --- |
| VS2013 v120 | C99→C++11, C++11→C++11 | 2/2 executables успешны |
| VS2017 | C99→C++11, C++11→C++11 | 2/2 CTest успешны |
| VS2019 | Все четыре language modes | 4/4 CTest успешны |
| VS2022 | Все четыре language modes | 4/4 CTest успешны |
| VS2026 | Все четыре language modes | 4/4 CTest успешны |
| WSL GCC 13.3 | Все четыре language modes | 4/4 CTest успешны |
| WSL Clang 20.1 | Все четыре language modes | 4/4 CTest успешны |

Итого: **24 успешных test invocations**, без failed tests. VS2013 запускался напрямую через `vcvarsall.bat`, поскольку CMake 4.3.2 не предоставляет generator `Visual Studio 12 2013`.

### Связанные задачи

- Завершены `TASKS.md` 0.1, 0.2, 0.3.
- Следующие пункты: 0.4 standards manifests, 0.5 applications, 0.6 VS generators, 0.7 CI.


## 2026-12-19 — Этап 0.4: standards и test manifests

### Реализовано

1. **HTML/XHTML inventory (`tests/standards/html.txt`).**
   - Зафиксированы HTML 1.0 draft, 2.0, 3.2, 4.01, XHTML 1.0/1.1 и HTML 5.0–5.3.
   - Для каждого profile указана конкретная W3C/RFC publication.
   - Современный WHATWG HTML oracle закреплён отдельно и не подменяет historical profiles.

2. **CSS inventory (`tests/standards/css.txt`).**
   - Добавлены maintained CSS1, original CSS2.0 и CSS2.1.
   - Из root listing pinned `w3c/csswg-drafts` получены и включены все 36 Level 3 directories.
   - Добавлены historical/abandoned Level 3 records: Marquee, Regions, Exclusions, Grid Positioning, Pagination Templates, Line Grid и historical Speech.
   - Flexbox, Grid 1/2/3, Transforms 1/2, Animations, Transitions и Media Queries выделены явно.
   - Для полноты CSS3-era и RCSS/SVG добавлены related Multi-column, Custom Properties, Compositing, Easing, Shapes, Masking, Filter Effects, Logical Properties, Will Change, Scroll Snap, Scrollbars, Speech и Containment.
   - Modules Level 4+ не смешиваются с CSS Level 3 profile.

3. **RML/RCSS inventory (`tests/standards/rml.txt`).**
   - Добавлены documents, elements, templates, controls, RCSS language/property index, flexbox, animations, variables, media queries, decorators и font effects.
   - Все записи связаны с pinned RmlUi source identity.

4. **Immutable references (`tests/standards/references.txt`).**
   - `w3c/csswg-drafts`: `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`.
   - WHATWG HTML: `da2035843288f2058aadf19d7b9bba80e7bc2502`.
   - WPT: `985fa51c79f7b1faa7f6140e8b6f7d9fbbc73a0d`.
   - RmlUi: `8f7729032e65c6c805c13c432f8f8e27d492f1f8`.
   - Локальный visual reference: Brave `1.101.67`, Chromium major 159, executable file version `159.1.101.67`.

5. **Manifest contract (`tests/standards/README.md`).**
   - Задан record format и статусы `PLANNED/IMPLEMENTING/PASS/FAIL/N/A/BLOCKED`.
   - `PLANNED` явно не является заявлением о поддержке.
   - Зафиксированы numbered cases, README requirements, historical spec goldens, browser comparison и обоснование `N/A`.

### Проверка данных

- Проверены уникальность test IDs/targets и наличие обязательных README sections.
- Проверены record field counts для HTML/CSS/RML/references.
- Результат inventory: 4 language cases, 11 HTML records, 66 CSS records, 12 RML records.
- Level 3 repository coverage: **36/36 directories**, пропущенных modules нет.

### Связанные задачи

- Завершён `TASKS.md` 0.4.
- Следующий пункт: 0.5, три C++20 smoke-приложения.


### Повторная compiler/application verification

После добавления manifests повторно выполнена вся локальная матрица: VS2013 (2/2), VS2017 (2/2), VS2019 (4/4), VS2022 (4/4), VS2026 (4/4), WSL GCC (4/4), WSL Clang (4/4). Все 24 invocations успешны.
