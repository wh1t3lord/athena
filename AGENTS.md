# Athena — правила разработки

## 1. Порядок и публикация

- Работа идёт последовательно по `TASKS.md`; `HISTORY.md` пополняется фактическими результатами после каждого проверенного пункта. Поддержка объявляется только после тестов.
- Основная итерация сначала проходит VS2022 build/tests/applications. Промежуточный `git acp` допускается после этого gate; полная применимая локальная матрица обязательна перед `[done]`, hosted CI проверяется по cadence из следующего правила и перед release.
- Фоновые compiler jobs запускаются на стабильном source snapshot. Исходники библиотеки и тестов до завершения таких jobs не редактируются; документацию можно обновлять параллельно.
- Приоритет верификации: сначала доступные локальные compilers, applications, sanitizers и goldens. Hosted CI проверяется после каждых **15 завершённых задач/этапов** и перед release по точному опубликованному SHA. Очередь hosted runner не останавливает последовательную локальную работу при зелёной локальной матрице и отсутствии известных CI failures. Любой hosted failure анализируется и исправляется с последующим повторным запуском; infrastructure cancellation не выдаётся за compiler/test failure.
- Не публиковать не компилирующиеся, падающие или непроверенные изменения. После исправления повторить затронутые тесты и приложения.
- Build output, logs, screenshots кроме committed goldens, crash dumps и кэши не коммитятся. `.obj`, executables, PDB и другие artifacts находятся только под `build/`; artifacts в корне удаляются перед commit.
- Перед `git acp`: проверить `git diff --check`, manifests, отсутствие artifacts, запустить изменённые targets/applications, обновить `TASKS.md`/`HISTORY.md` и документацию.

## 2. Языки, ABI и файл

- `athena.h` — единственный файл библиотеки; `athena.cpp` не восстанавливать. `ATHENA_IMPLEMENTATION` определяется ровно в одном C++ translation unit.
- Public declarations совместимы с C99, implementation — с C++11 и C++20. Applications/consumer tests используют C++20 там, где toolchain поддерживает; VS2013/2017 проверяют C++11 core.
- MSVC v120 использует `ATHENA_NOEXCEPT=throw()`, `ATHENA_ALIGNAS=__declspec(align)` и `ATHENA_ALIGNOF=__alignof`; остальные C++ modes — `noexcept`, `alignas`, `alignof`. C99 использует compiler attributes через те же macros.
- C ABI не содержит STL/C++ objects, exceptions, RTTI или C++ destructors. Собственные `try`, `catch`, `throw` и RTTI запрещены; ошибки возвращаются через `athena_status_t`, отсутствие feature — `ATHENA_STATUS_NOT_COMPILED`.
- `std::string` в собственном коде не использовать. Текст хранится как `char` arrays/views и compact pooled records; C++ adapters лишь преобразуют указатели внешних строк без владения. Переход существующего offline/runtime кода на этот контракт фиксируется в `TASKS.md`.
- Исчерпание fixed pool сначала использует разрешённый streaming/admission path. При невозможности операции в budget — debug assert и `ATHENA_STATUS_OUT_OF_MEMORY`; повреждённое состояние не используется.
- Каждая compile-time возможность имеет независимый runtime switch в config. Compile flag убирает код физически; runtime flag не меняет ABI и не вызывает скрытый рост памяти.
- `README.md`, public comments и вся документация — на English. Только `AGENTS.md`, `TASKS.md`, `HISTORY.md` — на Russian.
- `athena.h` редактируется напрямую: usage example, table of contents без line numbers, крупные секции с обрамляющими multiline banners, стабильные section IDs, Doxygen ownership/lifetime/threading/errors/version, формат `.clang-format`, warnings как errors.

## 3. UTF-8 и строки

- C API принимает UTF-8 через `athena_text_view_t {const char*, uint32_t byte_size}`. `char8_t`/STL не попадают в C ABI; `__cpp_char8_t` определяет C++20 adapter и `reinterpret_cast<const char*>` без копии.
- `ATHENA_TEXT` добавляет `u8` только при поддержке literals. Для strict C99/MSVC v120 non-ASCII передаются UTF-8 byte arrays/resources.
- Обязательны C99→C++11, C++11→C++11, C++20→C++11 и implementation-as-C++20 mixed-link tests; ASCII, Cyrillic, Chinese, Arabic, combining, emoji, empty, embedded NUL и malformed UTF-8.
- String interning не создаёт unbounded cache: stable numeric IDs, compact string/chunk records, bounded lookup, full-byte collision checks и явные leases. External string chunks имеют sidecar directory, streaming/residency budgets и eviction только после release. Lookup на stack, если она дешевле cache.
- `std::string`, `std::to_string`, `std::stoul` и `path.string()` запрещены в apps/tools/tests; используются bounded char arrays/views и native path handles. `001158_shared_strings` проверяет colliding IDs, huge 65 400-byte string, repeated ranges, fixed session memory и linear-vs-binary lookup. Sidecar writer использует bounded chunks с 32-bit size, empty sections начинают validation со своего offset.
- Runtime text/HTML/CSS/ARCSS сначала компилируется в тот же versioned binary IR/package; render работает с binary representation. From-memory и file input используют один pipeline, caller memory остаётся у caller, источники не обязаны жить после compile, если package self-contained.

## 4. Память и контейнеры

- IDs, индексы, counts и flags преимущественно `uint8_t/int8_t/uint16_t/int16_t`; `uint32_t` — byte sizes/offsets, `size_t` — системная memory/I/O граница, `uint64_t` — timestamps/GPU addresses/fences и обязательные native APIs. Координаты/transforms/vertices — `float`, цвета — RGBA8.
- Данные линейны и cache-friendly: vectors, static arrays, SoA, spans, lookup tables, preorder/subtree ranges. Большие массивы делятся на chunks с 16-bit local indices. Собственные tree traversals без рекурсии; hot path без linked lists/unordered maps.
- Небольшие временные расчёты — на stack; большие scratch buffers — в session/context arena. Скрытые allocations и unbounded caches запрещены; каждый cache имеет явный budget/policy и сравнивается с прямым вычислением.
- `inplace_vector` не выделяет heap; `span` не владеет; `chunked_vector` сохраняет stable chunks и `{chunk_index, local_index}`. Inline alignment — bounded specializations 1–128 bytes для VS2013; chunk append использует 16-bit cursor.
- При `ATHENA_REALLOCATION_ENABLED=0` прежний `enable_growth` возвращает `NOT_COMPILED`. `enable_bounded_growth` — отдельный opt-in только для `has_bounded_storage()` resources (fixed/pool/monotonic без upstream); heap-backed resources запрещены. Source compiler использует только второй API для fixed arena.
- `ATHENA_REALLOCATION_ENABLED` физически включает growth; runtime bitmap управляет поведением. Disabled growth означает bounded streaming, не отказ от больших документов.
- Adaptive residency использует caller-owned C99 state, high-water/EMA, максимум 16 samples, sustained thresholds/hysteresis/capped headroom и large/sequential bypass. Warmup steady-state не растёт; `admit` не выделяет память скрытно; pinned/in-flight reserve не вытесняется.
- CPU/GPU streams имеют byte budgets, admission/backpressure, generation-safe cancellation и zero steady-state growth. I/O pump явно выполняется на I/O thread; render thread не ждёт file I/O или synchronous GPU query. GPU slot reuse только после fence; cancel во время I/O/write не освобождает занятые bytes.
- Offset Allocator адаптирован из pinned sebbbi/OffsetAllocator с MIT notice. PR fixes подтверждены regression/model tests; round-down PR #14 запрещён. Bin fast path O(1), fallback сканирует floor bin с best-fit/`dataSize >= request`; metadata `2 * max_allocations + 1`, max 32767 live allocations/65535 nodes, operations без рекурсии и allocations.
- `ATHENA_CONTAINER_COUNTERS_ENABLED` и runtime `enable_counters` управляют opt-in per-container tracking; counters принадлежат container/resource и переносятся при move/swap.

## 5. Глобальное состояние и потоки

- Mutable namespace-scope variables, function-local `static`, singleton contexts, global pools/caches/callbacks запрещены. `static` функции внутренней компоновки разрешены; mutable data — только в caller-owned context/session/render/profiler/task state.
- Read-only `constexpr` lookup/version/shader arrays разрешены; нельзя изменять их через `const_cast`. Несколько Athena contexts независимы.
- Simulation публикует immutable frame snapshots. Modern backends используют per-frame/per-thread recording state, generation-safe resource ownership и fences; shared mutable state защищается явным protocol, а не глобальным lock.

## 6. Binary package и baker

- Self-contained package загружается максимум двумя sequential reads: fixed header и весь payload в финальный aligned caller buffer. Binary-only matched profile не выполняет parsing, DOM/layout/paint construction, pointer fixups или initial allocations.
- `athena_binary_header_t` — 64 bytes; offsets относительные, serialized pointers отсутствуют. Section record — 24 bytes с собственной версией; directory максимум 65535 bytes/2730 sections. Header хранит format/ABI/directory/baker/standards versions, profiles, required/optional feature bitmaps, payload size/alignment и metadata.
- Валидация проверяет magic/version/stride/count/alignment/ranges/chunks/duplicates. Unknown optional sections игнорируются; unknown required sections/features отклоняются до rendering. Короткие reads, OOM и malformed payload останавливают загрузку до использования данных.
- Старые IDs/strides не меняются. Новые данные — parallel optional sections/operations; capabilities и поведение — bit flags вместо взаимоисключающих enum, где допускаются комбинации. MAJOR — breaking format, MINOR — compatible extension, PATCH — fix без layout change; старые major конвертируются offline.
- `ATHENA_BAKER_ENABLED` и `ATHENA_BAKE_RUNTIME_WRITE` независимы. Canonical sorted input, aligned measure/write, deterministic LF normalization HTML/CSS, unchanged binary resources, repeated/reverse-order/CRLF byte-identical goldens. Writer не выделяет память и не копирует payload временно. `case.txt` и generated input HTML/CSS имеют обязательные `.gitattributes` rules `text eol=lf`; binary resources этими rules не затрагиваются.
- Multi-document packages используют shared interned sources/resources и canonical binary lookups. Resource modes: metadata, embedded, external-baked, external-runtime. Content IDs/FNV — change detection, не security.
- Source/stream sidecars versioned и deterministic. External I/O имеет отдельный instrumented callback contract; two-read относится только к self-contained package. Package хранит полный dependency graph, external resources не теряются.
- Semantic DOM/CSS, basic layout, paint, zoom variants — versioned linear sections с direct views. Текущие grammar/raster profiles ограничены и описаны в docs; они не выдаются за полный browser/font/image conformance.
- Zoom: feature ID 30, per-session `uint16_t` percent/default 100, independent compile/runtime flags, effective CSS viewport, до 18 non-default variants, optional sections 29–37. 100% identity, no bitmap-stretch substitute, no mutable global/cache/layout on lookup. BMP feature ID 31 — bounded 58-byte 24-bit 1×1 profile; raw RGBA4 остаётся byte-exact.
- HTML 1.0: `ATHENA_HTML10_ENABLED`, optional feature ID 32 и profile 1 выбираются только при offline bake. Pinned `draft-ietf-iiir-html-01` (June 1993, version 1.2) задаёт 44 элемента, DTD attrs/content/EMPTY, old-style implied `HTML`, Latin-1→UTF-8 и preformatted rules. `IMG` использует declared resource с intrinsic RGBA4/BMP 1×1; navigation — explicit baked reference records. Evidence и PASS разделяются по profile; HTML1 PASS не распространяется на later revisions. Поведение и limits зафиксированы в `docs/html-1.0.md` и case `001157`.
- From-memory: `ATHENA_SOURCE_COMPILE_ENABLED`, feature ID 33 и versioned C99 session копируют raw HTML/CSS bytes в caller arena и создают тот же ATHB без runtime parser на load. Canonical remap обязателен для default document/source IDs; shared source допускается только при полном совпадении path/kind/mode/size/bytes. External-baked/runtime не встраиваются debug flags. String pool — stable chunks; streamed output пишется напрямую в ATCH, ordinary package использует bounded flatten. Compile arena и resident stream budget не смешивать. Текущий grammar subset и statuses описаны в `docs/from-memory.md`; полный HTML5/CSS3 не объявлять.
- HTML 2.0: `ATHENA_HTML20_ENABLED`, optional feature ID 34 и profile 2 выбираются при offline bake. Pinned RFC 1866 (November 1995) задаёт document normalization, Level 1/Strict DTD variants, Latin-1, raw/optional tags и FORM initial state. C99 `athena_html20_form_encode` использует caller output без allocations; ACTION→BASE→logical path, nested radio groups, selected options и `%HH`/CR LF проверены. `ATHENA_LAYOUT_TEXT_CONTROL` разрешён только INPUT/SELECT с HTML2 feature bit; RGBA8 — `0xRRGGBBAA`. Evidence и limits — `docs/html-2.0.md`, case `001160`.
- HTML 3.2: `ATHENA_HTML32_ENABLED`, optional feature ID 35 и profile 3 расширяют общий parser на 70 элементов: DTD/content/attribute lookup, additional Latin-1 entities, raw STYLE/SCRIPT, optional TR/TH/TD и plaintext EOF. Table grid вычисляется offline с fixed 256-column occupancy, 16-bit node/row/column/span, iterative nested tables и sorted binary lookup. Width/height учитывают colspan/rowspan и cellspacing; TH/cell alignment, vertical alignment, NOWRAP, bottom caption и BASEFONT/FONT проверены actual boxes/glyphs. HTML2 FORM encoder принимает HTML2/3.2. Evidence и limits — `docs/html-3.2.md`, case `001161`.

## 7. Rendering и GAPI integration

- Backend получает prepared frame packet: ordered passes/batches/streams/atlases/clips/pipeline keys/dependencies. Paint order сохраняется, batches объединяются по совместимым pipeline/atlas/clip/blend/barrier boundaries. Поддерживаются user render target и Athena-owned offscreen texture.
- `ATHENA_BACKEND_REFERENCE_ENABLED`/`ATHENA_BACKEND_D3D11_ENABLED` и runtime flags независимы. Reference RGBA8 и D3D11 fixture обязаны побайтово совпадать; target/context release освобождает native resources, lifetime явный.
- Graphics integration config имеет version/size, backend ID, capability/ownership bit flags и backend-specific C99 descriptor. Caller может импортировать existing device/context/queues/command objects/swapchain/targets/fences либо запросить Athena-owned creation. Athena не пересоздаёт caller objects и не освобождает borrowed handles.
- Descriptor охватывает applicable D3D9/10/11/12, Vulkan, NRI, BGFX, Sokol, GL2/3, wgpu, Metal/MoltenVK: native handles скрыты за C ABI, очереди/семафоры/fence values, formats, color space, frame count и callbacks явны. Capability query выбирает supported path до создания resources; unavailable requested feature возвращает `UNSUPPORTED_FEATURE`.
- Public GPU resource model — allocation `{uint32_t offset,size; CPU pointer; uint64_t GPU address; uint16_t generation}`, а не универсальный public buffer type. Vertex/index/args одного packet занимают contiguous mapped heap region через offset allocator; generation/fence запрещает reuse during CPU write/GPU flight.
- Typed pointers/root args/bindless/persistent map имеют compile/runtime switches и capability query. Native path использует shared C++/Slang ABI и GPU VA; root args — pointer/offset на struct с pointers/indices/constants. Application владеет descriptor/sampler indices как material data.
- Pipeline key содержит shader/blend/attachment formats/depth behavior; viewport/scissor/depth state отдельны. Resource binding и vertex layout не входят в key там, где GAPI позволяет. Public barriers описывают producing/consuming stage/access bit flags без resource lists; adapter переводит их в native synchronization.
- D3D11/older GL/BGFX/Sokol/wgpu fallback использует offsets/atlases/lookups и API-required native bindings внутри adapter, без фальшивых typed GPU pointers. Non-coherent flush/invalidate явный.
- Vulkan baseline — 1.0 без обязательных extensions: render passes/subpasses, core pipeline barriers, descriptor/offset path, clear/dont-care и transient/lazily allocated attachments по capabilities для tile GPUs. Buffer device address/synchronization2 и другие расширения — optional versioned capability variants, не требование baseline. Metal/MoltenVK и Apple legacy GL получают platform adapters и parity tests.
- Shaders компилируются offline с pinned compiler/target/flags/source revision, встраиваются aligned byte arrays под feature guards; непосредственно перед blob — исходный shader text и provenance. Runtime compilation matched binary запрещён. Generator атомарно обновляет source/bytes/content ID/lookup, CI проверяет reproducibility и real pipeline creation.
- Embedded glad содержит generated OpenGL 2/3 compatibility profiles без extensions. `ATHENA_OPENGL_EXTERNAL_GLAD` позволяет подключить user glad до `athena.h`; loader callback и external declarations выбираются независимо, context/proc state принадлежит render context.

## 8. Input и DevTools

- Core не требует window/input library. Единый bounded C99 input ingress принимает versioned normalized events от arbitrary devices; platform adapters только транслируют native events в него. Context владеет queue/focus/capture/routing, никаких global callbacks.
- Native Win32/X11/Wayland/Cocoa и user-provided GLFW/SDL2/SDL3 adapters opt-in, compile/runtime flags независимы. Custom callback/push API работает без раскрытия native handles и поддерживает keyboard/mouse/touch/gamepad/IME/unknown devices, coalescing/backpressure и timestamp ordering.
- DevTools вызывается per-session Ctrl+Shift+I и рендерится Athena из versioned embedded HTML/CSS/binary assets через тот же backend/input. UI state принадлежит DevTools session; `ATHENA_DEVTOOLS_ENABLED` и runtime switch независимы.
- Brave DevTools — pinned visual/behavior reference. Elements/Styles/Computed/Layout и device toolbar получают отдельные feature tests; выключение CSS/редактирование dirty package проходит тот же bake/variant pipeline. Console появляется только вместе с scripting. Остальные панели фиксируются в inventory и не скрываются.

## 9. Тесты и доказательства

- Каждый behavior/property/element получает устойчивый уникальный номер и `tests/cases/NNNNNN_slug/README.md` на English: target, exact spec/reference, inputs, environment, expected behavior/layout, browser version, tolerance, run commands и pass criteria. IDs не переиспользуются, один behavior не дублируется под backend variants.
- `tests/standards/coverage.txt` связывает standard/revision/feature/property/behavior/case/status/reference. Module inventory не равен coverage; placeholder PASS и скрытые skips запрещены. `N/A` требует machine-readable reason/spec evidence.
- `tools/spec_inventory.py` извлекает records из pinned sources и проверяет reviewed counts/behavior-only whitelist. Cache находится только в `build/spec-sources`; `.url` sidecar обязателен для точной offline provenance. `tools/generate_feature_registry.py --check` обязан давать zero changed files.
- Feature IDs append-only с `000062`; существующие IDs/directories не перенумеровываются и не переиспользуются. Каждый generated case содержит English README, `case.txt`, input HTML/CSS и FNV-1a hashes. `PASS` требует evidence; `IMPLEMENTING` и metadata PASS не являются feature conformance.
- `athena_feature_registry_smoke --all tests standards/feature-cases.txt` проверяет весь registry последовательно через bounded C99 stack buffers. Пути относительные, traversal/oversized/duplicate/malformed records и PASS без evidence отклоняются.
- Pinned Brave/WPT/W3C/RmlUi/source revisions фиксируются. Изменение input/layout/raster/environment требует нового real browser capture; decoded RGBA pixels сравниваются, нельзя подменять Brave pixels результатом Athena.
- `tools/capture_brave.py` использует loopback DevTools, explicit viewport/DPR/isolated build profile и завершает только созданный browser. `tools/png_rgba.py` валидирует PNG и нормализует RGBA; diff/tolerance машинно проверяются.
- `athena_conformance` показывает весь ordered manifest через visual `000047–000058` и явно помеченные registry metadata/input views для остальных cases. Left/Right и 350/90 ms repeat работают по полному списку. Automated HWND smoke проверяет `000047`, `000051`, `000062`; zoom shortcuts проверяются реальными input transitions. Non-Windows output не выдаётся за native GUI coverage.
- `athena_stress` проверяет simulation/render/task-system calls/multiple sessions/frames in flight. `athena_profiler` строит heavy HTML/CSS scenarios и показывает CPU/GPU timelines в том же окне; Tracy — optional telemetry, не обязательный внешний viewer.
- Performance comparisons публикуют workload/revisions/dependencies/compiler flags/hardware/OS/warmup/sample count/percentiles/peak RSS/GPU timing method/raw data/plots. Результаты не подгоняются под победу Athena; unsupported/unmeasured явно маркируется.
- До commit приложения реально запускаются и корректно завершаются. Hosted CI проверяет goldens без повторного browser dependency; hardware comparisons требуют измеримой среды.

## 10. Compiler matrix

- Core: VS2013 v120 (`D:\Program Files (x86)\Microsoft Visual Studio 12.0`), VS2017, VS2019, VS2022, VS2026; WSL Ubuntu GCC и Clang, C99/C++11/C++20. C++20 applications на VS2019+ и поддерживаемых GCC/Clang. Если `vswhere` не перечисляет VS2026, `Invoke-NativeVerify.ps1` использует проверенный стандартный `18\Community` или `18\BuildTools` `MSBuild\Current\Bin\MSBuild.exe` fallback и выводит выбранный путь.
- `/W4 /WX` и `-Wall -Wextra -Wpedantic -Werror`; core собирается с disabled exceptions/RTTI где поддерживается. Каждый изменённый target проверяется на всех применимых compilers.
- GCC/Clang `ATHENA_ENABLE_SANITIZERS=ON`, ASan/UBSan, `-fno-sanitize-recover=all`, `ASAN_OPTIONS=detect_leaks=1`, `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`. Stress включает TSan там, где доступен.
- Недоступные toolchain/dependency/hardware фиксируются в verification notes и не выдаются за PASS. GitHub Actions покрывает Windows/Linux/macOS; старые MSVC и hardware performance требуют self-hosted runners.
- Перед `[done]`: VS2013–VS2026 core, VS2019+ C++20, WSL GCC/Clang Debug/Release, sanitizers, applications и committed offline solutions. Hosted CI проверяется после каждых 15 завершённых задач/этапов и обязательно перед release по точному полному SHA.

## 11. Зависимости и лицензии

- Core по умолчанию не требует external packages. Явно согласованы embedded/adapted: Offset Allocator, smol-atlas, generated glad 2/3 compatibility и offline shader blobs. SVG/Lottie/text shaping — собственная реализация Athena; HarfBuzz не используется.
- User-provided через независимые flags/includes: FreeType, Slug, GLFW, SDL2, SDL3, graphics SDK/API loaders, wgpu-native, NRI, BGFX, Sokol и выбранные script engines. Их types не попадают в общий C ABI.
- dav1d, miniaudio, Tracy и новые lightweight codecs имеют явно задокументированный embedded/external adapter policy до интеграции. Каждый embedded adapter имеет opt-out/external-include override; user version подключается до `athena.h`, а bundled code не объявляет конфликтующие symbols/dependencies.
- Новая dependency требует pinned source/revision, license/attribution URL, compiler/allocation/threading review и C++11-compatible boundary. Third-party global state не считается Athena-owned, но lifecycle/threading документируются.
- Авторство и исходные URLs сохраняются в header/notice, bundled source не удаляет upstream license. Обновление dependency не меняет binary/C ABI без versioned extension.
