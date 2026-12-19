# Athena — правила разработки

## 1. Статус и порядок работы

- Работа выполняется последовательно по `TASKS.md`.
- `HISTORY.md` пополняется после каждого завершённого и проверенного пункта.
- Поддержка стандарта, backend или другой возможности объявляется только после реализации и прохождения её тестов.
- Изменения сдаются через `git acp` только после успешной сборки всех применимых локальных конфигураций, запуска тестов и проверки работающих приложений.
- Сгенерированные build output, logs, screenshots и crash dumps не коммитятся.

## 2. Языки и ABI

- `athena.h` — единственный файл библиотеки. `athena.cpp` удалён и не восстанавливается.
- Публичные объявления совместимы с C99.
- Реализация использует C++11 и обязана компилироваться также как C++20.
- `ATHENA_IMPLEMENTATION` определяется ровно в одном C++ translation unit.
- Для MSVC v120 используются `ATHENA_NOEXCEPT` (`throw()`), `ATHENA_ALIGNAS` (`__declspec(align)`) и `ATHENA_ALIGNOF` (`__alignof`), для остальных compilers — `noexcept`, `alignas` и `alignof`.
- `athena_conformance`, `athena_stress`, `athena_profiler` и consumer tests используют C++20.
- C++20 applications собираются только на поддерживающих их toolchain. VS2013/VS2017 проверяют C++11 core.
- C ABI не содержит STL types, C++ objects, exceptions или ownership через C++ destructors.
- Исключения, `try`, `catch` и RTTI в собственном коде запрещены.
- Ошибки возвращаются через `athena_status_t`. Отсутствие скомпилированной возможности возвращает `ATHENA_STATUS_NOT_COMPILED`.
- При переполнении fixed pool в debug срабатывает assert, а caller получает `ATHENA_STATUS_OUT_OF_MEMORY`; повреждённое состояние не используется.

## 3. Память и данные

- Индексы, IDs, небольшие counts и flags используют `uint8_t`, `int8_t`, `uint16_t` или `int16_t`.
- `uint32_t` допускается для byte sizes и file offsets; `size_t` — на системной границе памяти/I/O.
- `uint64_t` допускается для timestamps, GPU fences и обязательных внешних API.
- Координаты, transforms и vertices используют `float`. Цвета хранятся как RGBA8.
- Большие массивы делятся на chunks с локальными 16-bit indices.
- DOM, layout, paint и dependency graphs линейны и cache-friendly. Собственные tree traversals рекурсию не используют.
- Данные организуются через vectors, static-size arrays, SoA, spans и lookup tables. Hot path не использует linked lists или unordered maps.
- Небольшие temporary calculations используют stack. Большие scratch buffers принадлежат session/context arena.
- Скрытые allocations и unbounded caches запрещены. Каждый cache имеет явный budget и runtime policy.
- `ATHENA_REALLOCATION_ENABLED` управляет физическим наличием growth-кода; runtime bitmap управляет его использованием.

## 4. Глобальное состояние

- Mutable namespace-scope variables, function-local `static`, singleton contexts, global pools, global caches и global callbacks запрещены.
- Всё mutable state принадлежит `athena_context_t`, session, render context, profiler context или task context.
- Read-only `constexpr` lookup tables, version tables и shader blobs разрешены внутри implementation.
- Read-only данные не содержат mutable pointers и не изменяются через `const_cast`.
- Несколько Athena contexts в одном процессе независимы.

## 5. Организация `athena.h`

- Файл редактируется напрямую и не собирается из фрагментов.
- Публичные комментарии и идентификаторы пишутся на English. `README.md` и вся остальная документация пишутся на English для международной аудитории. Только `AGENTS.md`, `TASKS.md` и `HISTORY.md` ведутся на Russian.
- В начале файла находятся usage example и table of contents.
- Каждая крупная секция имеет обрамляющий multiline banner с section ID, назначением, invariants и threading/ownership rules там, где применимо.
- Section IDs не перенумеровываются. Оглавление не содержит line numbers.
- Публичные API получают краткие Doxygen-комментарии о parameters, ownership, lifetime, threading, feature flags, errors и версии добавления.
- При изменении поведения в том же изменении обновляются устаревшие comments и связанные README.
- Formatting следует `.clang-format`; warnings рассматриваются как ошибки.

## 6. UTF-8 и `char8_t`

- C API принимает UTF-8 через `athena_text_view_t` с `const char*` и явным byte size.
- `char8_t`, `std::u8string` и другие C++ types не попадают в C ABI.
- Наличие `char8_t` определяется через `__cpp_char8_t`, а не только через `__cplusplus`.
- C++20 adapters используют `reinterpret_cast<const char*>` без копирования и изменения кодировки.
- `ATHENA_TEXT` добавляет `u8` только в C++ с поддержкой UTF-8 literals. В строгом C99 и MSVC v120 не-ASCII данные передаются через UTF-8 bytes/resources, поскольку эти compilers не поддерживают `u8` literals.
- Обязательны mixed-link tests: C99→C++11, C++11→C++11, C++20→C++11 и implementation-as-C++20.
- UTF-8 tests включают ASCII, Cyrillic, Chinese, Arabic, combining marks, emoji, empty strings, embedded null и malformed sequences.

## 7. Бинарный package

- Self-contained package загружается максимум двумя sequential reads: fixed header и весь payload в финальный aligned buffer.
- Binary-only путь не выполняет HTML/CSS parsing, DOM construction, per-node pointer fixups или initial layout/paint для совпавшего render profile.
- `athena_binary_header_t` остаётся фиксированными 64 bytes. Offsets в payload относительные; serialized pointers отсутствуют.
- Header содержит format/ABI/directory/baker/standards versions, profiles, required/optional feature bitmaps, payload size/alignment и document metadata.
- Unknown optional sections игнорируются. Unknown required features/sections отклоняются до rendering.
- Старые record strides и numeric IDs не меняются. Новые данные добавляются через parallel optional sections и новые operations.
- MAJOR меняется при несовместимом format change, MINOR — при совместимом расширении, PATCH — при исправлении без layout change.
- Runtime migration старых major formats не выполняется; используется offline converter или rebake.
- Render snapshot связан с environment и layout/paint/shaping revisions. При mismatch выбирается другой snapshot, выполняется разрешённый relayout или возвращается profile error.
- Package хранит весь resource dependency graph, включая external resources.
- Resource modes: embedded, external-baked, external-runtime. Runtime HTML/CSS требует optional source loader.
- Два read calls относятся к package. External I/O выполняется отдельными callbacks и не выполняется на render thread.

## 8. Рендеринг, shaders и threading

- Backend получает подготовленный frame packet: passes, batches, streams, atlases, clips, pipeline keys и resource dependencies.
- Paint order сохраняется. Batching учитывает pipeline, atlas, clip и blend boundaries.
- Поддерживаются user render target и Athena-owned offscreen target.
- Simulation публикует immutable frame snapshots. Modern backends используют per-frame/per-thread recording state и fences.
- Render thread не выполняет blocking file I/O или synchronous GPU query waits в обычном frame loop.
- Shaders компилируются offline и встраиваются как aligned byte arrays внутри соответствующих feature guards.
- Непосредственно перед shader blob находятся original source, compiler version, target, flags и source revision.
- Shader generator обновляет source comment, bytes, content ID и lookup entry атомарно. CI проверяет reproducibility и реальное pipeline creation.
- Shader arrays и другие compile-time assets не являются mutable global state.

## 9. Тесты и приложения

- Каждый тест имеет устойчивый номер, отдельную папку `tests/cases/NNNNNN_slug/` и `README.md`.
- README описывает target behavior, spec/reference links, inputs, environment, expected visual/layout results, browser version, pixel tolerance, run commands и pass criteria.
- Test IDs не переиспользуются. Backend variants не дублируют один и тот же behavior test.
- `athena_conformance` поддерживает ordered cases, Left/Right, held-key repeat, Chromium/reference/diff views и automated run.
- `athena_stress` покрывает simulation/render threads, task-system UI calls, multiple sessions и frames in flight.
- `athena_profiler` создаёт heavy HTML/CSS workloads и показывает CPU/GPU overlay в том же окне.
- Tracy — telemetry backend; in-app overlay получает тот же event stream и не требует Tracy server.
- Tracy wrappers используют namespace-scope read-only source locations; function-local `static` запрещён.
- Performance scenarios также получают numbered folders и README.
- WPT/W3C/spec golden/Chromium references фиксируются по версиям. JS-dependent cases получают обоснованный `N/A`, а не скрытый skip.
- Тестовые приложения обязаны запускаться и корректно завершаться перед commit.

## 10. Локальная compiler matrix

Обязательные доступные конфигурации для core:

- VS2013 `D:\Program Files (x86)\Microsoft Visual Studio 12.0`, toolset v120, C++11 subset.
- VS2017, C++11 core; C++20 applications не собираются.
- VS2019, C++11 и C++20.
- VS2022, C++11 и C++20.
- VS2026, C++11 и C++20.
- WSL Ubuntu GCC: C99, C++11, C++20.
- WSL Ubuntu Clang: C99, C++11, C++20.

Правила:

- Warnings как ошибки: `/W4 /WX` и `-Wall -Wextra -Wpedantic -Werror`.
- Core implementation проверяется с disabled exceptions и RTTI там, где compiler поддерживает flags.
- Каждый изменённый target собирается и запускается на всех применимых compilers.
- Недоступный toolchain или dependency явно записывается в verification notes; успешная проверка не заявляется.
- GitHub Actions покрывает hosted Windows/Linux/macOS. Старые MSVC и точные hardware performance tests требуют self-hosted runners.
- Актуальные third-party backends собираются на compilers, поддерживаемых upstream. Core matrix из-за них не сокращается.

## 11. Зависимости

- Core не требует external packages.
- FreeType, HarfBuzz, dav1d, miniaudio, Slug, Tracy и graphics SDK подключаются независимыми feature flags.
- Новая dependency не добавляется неявно. Сначала подтверждаются необходимость, license, compiler support, allocation model и C++11 compatibility adapter.
- Тесты могут использовать dependencies, которые core не требует.
- smol-atlas адаптируется к Athena memory resources с сохранением MIT/Unlicense notice.
- Third-party global state не считается Athena-owned state; его lifecycle и threading documentируются в adapter.

## 12. Commit checklist

Перед каждым `git acp`:

1. Проверить `git diff --check` и отсутствие generated files.
2. Собрать изменённые core targets на VS2013/2017/2019/2022/2026 и WSL GCC/Clang.
3. Собрать C++20 targets на VS2019/2022/2026 и WSL GCC/Clang.
4. Запустить CTest и изменённые приложения; проверить не только exit code, но и ожидаемый output/result.
5. Обновить `TASKS.md`, `HISTORY.md`, test README и versioned contracts.
6. Убедиться, что в коммите нет непроверенного функционального изменения.
