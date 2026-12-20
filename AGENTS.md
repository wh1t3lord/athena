# Athena — правила разработки

## 1. Статус и порядок работы

- Работа выполняется последовательно по `TASKS.md`.
- `HISTORY.md` пополняется после каждого завершённого и проверенного пункта.
- Поддержка стандарта, backend или другой возможности объявляется только после реализации и прохождения её тестов.
- Основная итерация сначала собирается и тестируется на VS2022. Промежуточный `git acp` допускается после успешных VS2022 build/tests и проверки applications; полная матрица обязательна перед отметкой пункта `[done]` и acceptance. Не компилирующиеся или падающие изменения не сдаются.
- Сгенерированные build output, logs, screenshots и crash dumps не коммитятся. Объектные файлы, executables, PDB и прочие artifacts размещаются только под `build/`; `.obj` и другие build artifacts в корне репозитория запрещены и удаляются перед commit.

## 2. Языки и ABI

- `athena.h` — единственный файл библиотеки. `athena.cpp` удалён и не восстанавливается.
- Публичные объявления совместимы с C99.
- Реализация использует C++11 и обязана компилироваться также как C++20.
- `ATHENA_IMPLEMENTATION` определяется ровно в одном C++ translation unit.
- Для MSVC v120 используются `ATHENA_NOEXCEPT` (`throw()`), `ATHENA_ALIGNAS` (`__declspec(align)`) и `ATHENA_ALIGNOF` (`__alignof`), для остальных C++ compilers — `noexcept`, `alignas` и `alignof`.
- Strict C99 использует `__declspec(align)` на MSVC и `__attribute__((aligned))` на GCC/Clang через `ATHENA_ALIGNAS`; `ATHENA_ALIGNOF` доступен во всех поддерживаемых language modes.
- `athena_conformance`, `athena_stress`, `athena_profiler` и consumer tests используют C++20. MSVC C++20 targets включают `/Zc:__cplusplus` для корректных language-version checks.
- C++20 applications собираются только на поддерживающих их toolchain. VS2013/VS2017 проверяют C++11 core.
- C ABI не содержит STL types, C++ objects, exceptions или ownership через C++ destructors.
- Исключения, `try`, `catch` и RTTI в собственном коде запрещены.
- Ошибки возвращаются через `athena_status_t`. Отсутствие скомпилированной возможности возвращает `ATHENA_STATUS_NOT_COMPILED`.
- При исчерпании fixed pool сначала используется разрешённый streaming/admission path. Если операцию нельзя выполнить в заданном budget, в debug срабатывает assert, caller получает `ATHENA_STATUS_OUT_OF_MEMORY`; повреждённое состояние не используется.

## 3. Память и данные

- Индексы, IDs, небольшие counts и flags используют `uint8_t`, `int8_t`, `uint16_t` или `int16_t`.
- `uint32_t` допускается для byte sizes и file offsets; `size_t` — на системной границе памяти/I/O.
- `uint64_t` допускается для timestamps, GPU fences и обязательных внешних API.
- Координаты, transforms и vertices используют `float`. Цвета хранятся как RGBA8.
- Большие массивы делятся на chunks с локальными 16-bit indices.
- `inplace_vector` не выделяет heap memory; `span` не владеет данными; `chunked_vector` сохраняет stable chunk pointers и использует `{chunk_index, local_index}` вместо 32-bit flat element index.
- Inline storage выбирает alignment через bounded compile-time specializations 1–128 bytes для совместимости с VS2013. Chunk append использует 16-bit cursor и амортизированную O(1) вставку; `clear` сбрасывает cursor для reuse.
- Offset Allocator адаптируется из pinned upstream с MIT notice. PR fixes сначала подтверждаются regression/model tests: metadata off-by-one, bin-fit invariants, coalescing, clang-cl и ownership.
- `ATHENA_OFFSET_ALLOCATOR_ENABLED` и runtime `init`/`set_enabled` управляют feature независимо. Metadata выделяется один раз; `2 * max_allocations + 1` nodes покрывает worst-case live/free alternation, max 32767 live allocations и 65535 metadata nodes.
- Bin fast path O(1); fragmented fallback сканирует только floor bin, проверяет `dataSize >= request` и выбирает best fit. Он ограничен metadata budget и не допускает undersized allocation. Round-down patch из PR #14 запрещён.
- Recycled nodes очищают bin/neighbor links и size, но сохраняют generation history. `validate()` и exact largest-free diagnostics не выделяют память и не используют рекурсию.
- Disabled reallocation выбирает bounded streaming, а не отказ от oversized documents. Enabled reallocation использует adaptive residency: per-session high-water/EMA, sustained thresholds, hysteresis, capped headroom и large/sequential streaming bypass.
- Adaptive policy — fixed-size caller-owned C99 state без allocations. Window максимум 16 samples, ring operations используют configured window size. Occupancy приходит через `frame`; `admit` меняет только logical growth target и не выполняет скрытое pool growth.
- Pinned/in-flight bytes учитываются из отдельного reserve и не вытесняются. Persistent hints подавляют size bypass; sequential/transient и oversized requests используют bounded stream chunks. Growth требует sustained pressure и warmup, steady-state не растёт.
- CPU/GPU streams имеют явные byte budgets, admission control, backpressure и zero steady-state growth. Pinned/in-flight data не вытесняется; GPU slots переиспользуются только после fence, без synchronous waits в frame loop.
- CPU stream получает один aligned fixed-layout caller buffer. Requests проходят atomic states `ALLOCATING/PENDING/READING/READY/IN_USE`; payload живёт до `release_request`.
- `pump_io` вызывается явно на I/O thread и не ожидает на render thread. Cancel во время reading не освобождает slot до возврата callback. Перед stream release caller завершает I/O и views.
- Scratch double buffering допускает writer и reader на разных buffers; lock mask атомарно исключает одновременный write/read одного buffer. Range BUSY не продвигает offset/remaining.
- Streaming compile/runtime flags независимы от growth flags. При невозможности выполнить операцию в budget возвращается явный status; hidden allocation или unbounded queue запрещены.
- `upload_begin`, `next_packet` и `submit` сериализуются producer-ом для каждого request; `cancel` и `poll` могут выполняться на других потоках. Staging pointer валиден только до соответствующего fence; resident readiness требует последнего submitted fence.
- При `staged > 0` cancel не освобождает staging до `submit`/fence после завершения записи. Cancelled `submit` возвращает `CANCELLED` и только отмечает staging для reclaim, без GPU command. Немедленный reclaim разрешён при `staged == 0` или ready resource.
- GPU lifecycle model возвращает metadata и upload packets, не вызывая driver. Реальные backend queue/fence интеграции обязательны в 9.13. Stats считаются по фактическим размерам resident/staging pools.
- DOM, layout, paint и dependency graphs линейны и cache-friendly. Собственные tree traversals рекурсию не используют.
- Данные организуются через vectors, static-size arrays, SoA, spans и lookup tables. Hot path не использует linked lists или unordered maps.
- Небольшие temporary calculations используют stack. Большие scratch buffers принадлежат session/context arena.
- Скрытые allocations и unbounded caches запрещены. Каждый cache имеет явный budget и runtime policy.
- `ATHENA_REALLOCATION_ENABLED` управляет физическим наличием growth-кода; runtime bitmap управляет его использованием.
- `ATHENA_CONTAINER_COUNTERS_ENABLED` добавляет opt-in per-container invalidation/peak tracking; runtime `enable_counters` управляет сбором. Relocation count и resource allocation statistics доступны всегда. Counters принадлежат container/resource, move/swap переносят их вместе с ownership.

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
- `reserved[0]` хранит directory bytes; `reserved[1]` остаётся zero. Section records имеют 24 bytes и собственную `ATHENA_PACKAGE_SECTION_VERSION`. Format MINOR 1 добавляет directory без изменения header size. Directory ограничен 65 535 bytes / 2 730 sections (`ATHENA_PACKAGE_MAX_SECTIONS`); превышение возвращает `ATHENA_STATUS_UNSUPPORTED_FORMAT` вместо усечения.
- Section validation проверяет stride/count/alignment/range/chunks и duplicate IDs. Unknown required sections/features отклоняются, unknown optional sections игнорируются без остановки загрузки.
- `athena_package_load` выполняет header read и payload read в финальный aligned caller buffer. Короткие reads, bad header, OOM и alignment errors останавливаются до следующего допустимого шага. Package возвращает фактическое число read calls.
- Header содержит format/ABI/directory/baker/standards versions, profiles, required/optional feature bitmaps, payload size/alignment и document metadata.
- Unknown optional sections игнорируются. Unknown required features/sections отклоняются до rendering.
- Старые record strides и numeric IDs не меняются. Новые данные добавляются через parallel optional sections и новые operations.
- MAJOR меняется при несовместимом format change, MINOR — при совместимом расширении, PATCH — при исправлении без layout change.
- Runtime migration старых major formats не выполняется; используется offline converter или rebake.
- `ATHENA_BAKER_ENABLED` и `ATHENA_BAKE_RUNTIME_WRITE` управляют writer независимо. Inputs заранее сортируются по unique section ID; `athena_bake_measure` вычисляет canonical aligned layout, а `athena_bake_write` линейно заполняет caller buffer без allocations и temporary payload copies.
- Source manifest/source strings/source data/source maps используют optional section IDs 7–10, 20-byte source records и 24-byte map records. Logical paths нормализуются к relative UTF-8 с `/`; absolute paths и parent traversal не сериализуются. FNV-1a content ID предназначен для deterministic change detection, не для security.
- Перед content ID и baking HTML/CSS нормализуются in-place к LF: CRLF и bare CR преобразуются в LF без allocations. Binary resources не изменяются. Repeated, reverse-order и CRLF-input rebuild обязаны давать byte-identical package независимо от checkout EOL policy.
- `athena_bake` — C++20 offline CLI с явным memory resource, максимум 256 global sources и 4096 document-source mappings/references. Single-document input получает implicit scope; multi-document input использует `document`, `default-document`, `reference`. Debug source maps включаются отдельным flag; runtime-source embedding имеет независимый flag. Semantic HTML/CSS parsing включается через `--semantic`; bounded grammar и limits документируются в `docs/semantic-image.md`.
- Documents/document references/document sources используют optional IDs 11–13, 20-byte document records и 8-byte mappings/references. IDs, source indices и slots — 16-bit; records canonical сортируются по document ID/kind/path и source/target ID. Shared styles/resources имеют один global source record и один payload/map, повторные document mappings не дублируют bytes.
- `athena_package_document_find` и `athena_package_document_navigate` используют binary lookup по canonical records. `athena_package_document_sources` возвращает bounded direct subview и отклоняет forged/stale ranges. Document names intern в общий source string pool.
- Resource records используют existing section 4, dependencies ID 14 и content lookup ID 15: 28/8/4 bytes соответственно. Resource index/source index — 16-bit; path offset разрешается через source manifest и не дублируется в resource record. Content lookup entries сортируются по content ID/resource index для binary search.
- Resource modes: metadata, embedded, external-baked, external-runtime. Embedded bytes доступны через direct view; raw byte pools допускают arbitrary compact stride. External-baked sidecar начинается с 16-byte `ATHR` header и deterministic payload; resource data offsets абсолютные в sidecar. External-runtime не требует файла на bake machine, а `size=<N>` задаёт допустимый callback range без чтения содержимого.
- `depends` canonical сортирует и объединяет edges по source/target, `USES` и `PREFETCH` являются bit flags. Cycle detection использует iterative Kahn algorithm без рекурсии и bounded arrays. Self/missing/duplicate-mode/cyclic inputs отклоняются до output.
- `athena_resource_read` вызывается только на выбранном caller I/O thread и проверяет identity/path/ranges/read count. Self-contained package сохраняет two-read contract, external I/O имеет отдельный callback contract.
- `ATHENA_SEMANTIC_ENABLED` и `athena_bake --semantic` управляют semantic image независимо; feature ID 25 требует package loader. Старые packages не получают новые sections или feature bits и сохраняют byte-identical output.
- Semantic sections 16–22 дополняют DOM/CSS/strings IDs 1–3. Interned strings имеют 8-byte records, DOM nodes 24, attributes/declarations/lookups 8, rules/selector parts 16, ID lookups 4, class IDs 2. Serialized pointers отсутствуют; links и IDs — 16-bit, pool offsets — 32-bit.
- `athena_semantic_open` один раз проверяет строки, document/source links, preorder parent/child/sibling ranges, CSS ranges и sorted lookup tables. Runtime traversal ищет через binary lookup и возвращает direct views без allocations, parsing, pointer fixups или рекурсии.
- Offline semantic parser использует итеративный stack глубиной 256 и bounded vectors. Максимум 65 535 records/table и 65 535 pooled string bytes в этом этапе; превышение возвращает явный status, большие резидентные windows относятся к streaming stage.
- Semantic CSS содержит source rules/selectors/declarations, а не полный cascade/computed styles. Ограниченный cascade и layout выполняются offline в basic layout profile. Полный HTML tree construction, CSS conformance и paint не объявляются реализованными до соответствующих этапов.
- Semantic golden `000034_semantic_image` зафиксирован на 2 624 bytes, FNV-1a `0x9AD323B7`; rebuild проверяет повторный и reverse-order input.
- `ATHENA_SEMANTIC_STREAM_ENABLED` требует semantic, CPU streaming и package loader; feature ID 26 и `athena_bake --semantic-stream` независимы. `--chunk-bytes` выбирает bounded chunk size, inline output остаётся совместимым.
- ATCH sidecar имеет 16-byte header и 16-byte directory records с absolute offsets. External section offsets не являются main-payload pointers; `athena_package_section_view` возвращает `UNSUPPORTED_FEATURE`, writer сохраняет external offsets и не требует inline data.
- Stream sessions используют caller-owned fixed layout и fixed-slot enqueue. Leases запрещают eviction/cancel занятых records; свободные slots используются до LRU eviction. Каждый slot имеет независимую nonzero 16-bit generation, меняющуюся при reset/reuse.
- Raw string chunks используют compact stride и deterministic zero padding, не меняя interned lengths. Range reads возвращают только requested bytes; один active range на session, `BUSY` до release view, `END_OF_STREAM` после последнего release.
- `athena_semantic_stream_pump_io` вызывается только на выбранном I/O thread. Acquire/prefetch/release/range/cancel сериализуются producer-ом; cancelled in-flight memory не переиспользуется до выхода callback. Отсутствие compiled support возвращает `ATHENA_STATUS_NOT_COMPILED`.
- Stream golden `000036_semantic_stream`: main 1 024 bytes/FNV-1a `0xA6ACFF83`, sidecar 1 886 bytes/FNV-1a `0xE1BF0E30`, 15 chunks. CLI проверяет repeated/reverse-order rebuild и удаление stale sidecar.
- `ATHENA_LAYOUT_ENABLED` требует semantic/package loader; feature bit 27 и `athena_bake --layout` независимы. Basic layout sections 5/24/25/26 имеют strides 72/28/16/16 bytes и собственную layout version. Profile содержит viewport/base font; mismatch возвращается до использования image.
- Layout boxes хранятся в preorder; DOM/parent/subtree/text/glyph indices — 16-bit, координаты float, colors RGBA8. Runtime open/lookup только валидируют ranges/environment и возвращают copies/direct views; runtime layout, shaping, allocations, pointer fixups и рекурсия запрещены.
- Offline cascade поддерживает только документированный `ATHENA_LAYOUT_PROFILE_BASIC`: block/inline/none, bounded selectors, px/auto/percent-width, colors, padding/margin и UTF-8 deterministic advance. Fixed glyph advance не является font shaping; browser/pixel conformance относится к 3.3–3.4 и последующим профилям.
- Layout golden `000038_layout_image` зафиксирован на 4 928 bytes/FNV-1a `0xC45F0AC3`, 6 boxes/23 text runs/66 glyphs, viewport 640×480 и base font 16. Rebuild проверяет repeated/reverse-order inputs; прежние golden не меняются.
- `ATHENA_PAINT_ENABLED` требует layout/semantic/package loader; feature bit 28 и `athena_bake --paint` независимы. Paint sections 6/27/28 имеют strides 32/12/24 bytes. Command хранит kind-dependent source/box/clip 16-bit links, float geometry и RGBA8 color; frame embeds validated layout image.
- Batches — maximal consecutive runs по pipeline/atlas/clip/blend без изменения paint order. Atlas page в этом этапе равен resource index. Каждая команда покрыта ровно один раз; соседние batches с одинаковым ключом отклоняются.
- `background-image: url(...)` разрешается offline в resource graph. Clip parent — ближайший clipped ancestor, его rect пересекается с child и может иметь zero size. Runtime open/lookup не выполняет painting, batching, allocations, external I/O или рекурсию; direct glyph/resource views привязаны к package lifetime.
- Paint golden `000040_paint_frame`: 5 504 bytes/FNV-1a `0x79B5E5E0`, 15 commands/7 batches/2 clips. Repeated/reverse-order rebuild обязателен; layout/semantic/stream/compatibility golden не изменяются.
- Render snapshot связан с environment и layout/paint/shaping revisions. При mismatch выбирается другой snapshot, выполняется разрешённый relayout или возвращается profile error.
- Package хранит весь resource dependency graph, включая external resources.
- Resource modes: embedded, external-baked, external-runtime. Runtime HTML/CSS требует optional source loader.
- Два read calls относятся к self-contained package. External/streamed chunks используют отдельные instrumented callbacks, prefetch/cancellation и bounded resident windows; I/O не выполняется на render thread.

## 8. Рендеринг, shaders и threading

- Backend получает подготовленный frame packet: passes, batches, streams, atlases, clips, pipeline keys и resource dependencies.
- Paint order сохраняется. Batching учитывает pipeline, atlas, clip и blend boundaries.
- Поддерживаются user render target и Athena-owned offscreen target.
- C99 render API получает готовый `athena_paint_frame_t` без runtime DOM/layout/display-list construction. `ATHENA_BACKEND_REFERENCE_ENABLED` и `ATHENA_BACKEND_D3D11_ENABLED` компилируются независимо; backend и D3D11 runtime bit flags выбираются через `athena_render_config_t`.
- Reference context/pixels/scratch принадлежат caller. Native-only D3D11 target допускает `pixels == 0`, `pixels_size == 0`; readback такого target возвращает явную ошибку. Перед release context все targets освобождаются; одновременный second target возвращает `BUSY`.
- Текущий reference slice использует RGBA8, rect/text/image, 5×7 glyph lookup при scale 2 и 1×1 raw RGBA resources ровно 4 bytes. Это bounded implementation, не полный browser/font/image profile. `draw_call_count` учитывает только nonempty clips и emitted geometry; `batch_count` сохраняет все baked batches.
- D3D11 базовый path создаёт реальный WARP pipeline и обязан побайтово совпадать с reference fixture. Native handles освобождаются через target/context release, caller pixel bytes остаются валидными.
- Simulation публикует immutable frame snapshots. Modern backends используют per-frame/per-thread recording state и fences.
- Render thread не выполняет blocking file I/O или synchronous GPU query waits в обычном frame loop.
- Shaders компилируются offline и встраиваются как aligned byte arrays внутри соответствующих feature guards.
- Непосредственно перед shader blob находятся original source, compiler version, target, flags и source revision.
- Shader generator обновляет source comment, bytes, content ID и lookup entry атомарно. CI проверяет reproducibility и реальное pipeline creation.
- D3D11 shader source находится в `tools/shaders/athena_render.hlsl`; `tools/embed_d3d_shaders.py --write` атомарно обновляет ограниченный marker-block в `athena.h`. `--require-fxc` воспроизводит VS/PS через pinned Windows SDK `10.0.26100.0` x64 `fxc /nologo /O3 /WX`, profiles `vs_4_0/ps_4_0`; runtime shader compilation запрещён.
- Shader arrays и другие compile-time assets не являются mutable global state.
- Embedded glad содержит только generated OpenGL 2/3 compatibility profiles без extensions. `ATHENA_OPENGL_EXTERNAL_GLAD` отключает embedded declarations и подключает user-provided glad до `athena.h`; runtime loader callback и external glad выбираются независимо.
- OpenGL context/proc-address state принадлежит render context. wgpu-native adapter скрывает C++ types за C99 API и явно владеет surfaces, queues и synchronization objects.
- Публичная resource model — allocations, а не отдельные buffer types. `athena_gpu_allocation_t` содержит `uint32_t offset/size`, mapped CPU pointer, `uint64_t` GPU address и 16-bit generation. `uint64_t` допускается только для native GPU addresses и fences.
- Vertex/index/args одного draw packet размещаются в одном contiguous mapped heap region через `offset_allocator`; CPU пишет напрямую, GPU читает по адресам/offsets. Нет CPU→GPU staging copy там, где API допускает mapped heaps.
- Heap metadata отделены от GPU heap; budget определяется adaptive policy. Allocations имеют generation/fence ownership и не переиспользуются во время CPU write или GPU in-flight.
- `ATHENA_GPU_POINTER_ENABLED`, `ATHENA_BINDLESS_ENABLED` и `ATHENA_PERSISTENT_MAP_ENABLED` имеют compile/runtime switches и capability query. Запрошенная unavailable feature возвращает `ATHENA_STATUS_UNSUPPORTED_FEATURE`; `AUTO` выбирает документированный fallback.
- Native typed-pointer path использует GPU virtual addresses и общие C++/Slang declarations: arbitrary structs, arrays, nested pointers и pointer arithmetic. Vertex/index shader fetch работает по pointers без vertex-layout declaration там, где GAPI это допускает.
- Root args — GPU pointer/offset на shared structure с pointers, texture/sampler indices и constants. Минимальные API root signatures не меняются per material; resource-binding и vertex layouts не входят в pipeline key.
- Pipeline key содержит только shader ID, blend, attachment formats и depth/stencil behavior. Viewport, scissor и depth/stencil state выставляются отдельно. Batching учитывает paint order, pipeline/atlas/clip и barrier boundaries.
- Application владеет descriptor/atlas/sampler indices и передаёт их как material data. Bindless path не пересобирает descriptors per material; texture/sampler indices являются обычными 16-bit fields в shared args.
- Fallback для D3D11/D3D10/D3D9/OpenGL/BGFX/Sokol/wgpu использует offsets, atlases, lookup tables и native API buffers внутри backend. Typed pointer ABI не эмулируется ложными GPU addresses; API-required layouts/bind groups остаются внутри соответствующего adapter.
- D3D12 использует placed resources и GPU VA; Vulkan — buffer device address. Persistently mapped memory используется по capability; non-coherent flush/invalidate выполняются явно.
- D3D11/older APIs получают offsets и structured/constant lookup или atlas emulation; OpenGL 2/3 остаются в core/compatibility без extensions. BGFX/Sokol/wgpu используют свои native update/map/bind-group модели внутри adapter.
- Public barriers описывают producing/consuming work через stage/access bit flags, не resource list или image layouts. D3D12 использует enhanced barriers по capability или global UAV barriers, Vulkan — `synchronization2` global memory barriers. Offscreen images остаются GENERAL на протяжении rendering; неизбежный presentation boundary документируется отдельно.
- Shader/shared-structure ABI имеет одинаковые C++/Slang declarations, offsets/alignment checks, source comment, target flags, revision и reproducible offline bytes. Shader pointer/offset paths являются отдельными variants, а не несовместимым layout.
- Heap, descriptor indices, barrier state и per-frame allocations принадлежат render context и frame/thread state. Нет global pools, layouts или mutable pipeline registries.

## 9. Тесты и приложения

- Каждый тест имеет устойчивый номер, отдельную папку `tests/cases/NNNNNN_slug/` и `README.md`.
- README описывает target behavior, spec/reference links, inputs, environment, expected visual/layout results, browser version, pixel tolerance, run commands и pass criteria.
- Test IDs не переиспользуются. Backend variants не дублируют один и тот же behavior test.
- Каждый HTML element/behavior и каждое CSS property/behavior получает отдельную numbered папку `tests/cases/NNNNNN_slug/` с English README, exact spec revision, inputs, expected behavior, references и pass criteria. Module inventory сам по себе не является доказательством покрытия.
- `tests/standards/coverage.txt` связывает `standard/revision/feature/property/behavior/case/status/reference`. Каждая requested feature обязана иметь mapping; placeholder или незапущенный test не считается PASS. Boundary variants документируются внутри своего feature case, а не подменяются одним общим smoke test.
- `N/A` требует машинно читаемой причины и spec evidence. Визуальные cases сравниваются с pinned Brave `BRAVE_LOCAL`/`BRAVE_RELEASE` из `tests/standards/references.txt`; screenshots и pixel-diff фиксируются вместе с environment/tolerance. Нельзя помечать coverage завершённым при незаполненных mappings или скрытых skips.
- `tools/capture_brave.py` использует stdlib и loopback DevTools `Page.captureScreenshot` с явными viewport/DPR и isolated profile в `build/`; завершается только созданный инструментом browser process. В committed provenance попадают repository-relative paths, browser version, capture method, dimensions и hashes, а не machine-specific profile paths.
- `tools/png_rgba.py` проверяет PNG chunks/CRC/filters и нормализует RGB8/RGBA8 к opaque RGBA. Browser comparisons используют decoded pixels, а не compressed file bytes; black/magenta diff, channel deltas и tolerance машинно проверяются. `000047_source_to_pixel` фиксирует zero-diff только для solid rect/clip fixture и не является полным browser/font conformance.
- Для visual PASS требуется реальный browser capture при изменении input/layout/raster/environment, а hosted CI проверяет committed browser/diff goldens без подмены browser-generated pixels синтетическим изображением.
- `athena_conformance` поддерживает ordered cases, Left/Right, held-key repeat, Chromium/reference/diff views и automated run.
- Визуальный `000047` использует bake-enabled implementation, two reads и reference RGBA8. Win32 state принадлежит window instance через `GWLP_USERDATA`; WIC, GDI и window lifetime явные. Native smoke создаёт реальный HWND, проверяет navigation/view changes и закрывается автоматически. Non-Windows fallback обязан явно указывать отсутствие native window coverage.
- Visual window не перезапускает browser и не подменяет Brave image результатом Athena. Tab меняет left view, Right pane остаётся Brave, black diff означает совпадение, magenta — mismatch. `--view`/`--ppm` требуют `--case`, generated output размещается в `build/`.
- Document zoom реализуется в 3.6 как per-session percent `uint16_t`, default 100, с `ATHENA_ZOOM_ENABLED` и независимым runtime switch. Zoom не хранится в globals и не смешивается с OS DPR. Пороги и step ladder фиксируются по pinned Brave, включая Ctrl+plus/minus/0, Ctrl+wheel и held-key repeat.
- Zoom меняет effective CSS viewport и требует matched precomputed snapshot variant или явного offline rebake; 100% identity обязателен. Скрытый runtime layout или простое растяжение готового bitmap вместо browser-style layout не допускаются. Координаты float остаются только на layout/render boundary, caches имеют per-session budgets.
- Zoom tests сравнивают Athena с pinned Brave по versioned steps, viewport/DPR/font environment, wrapping, clips, images и repeated navigation. README фиксирует actual Brave version, run commands и pixel tolerance; screenshots/diff обязательны после появления reference backend.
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
- `ATHENA_ENABLE_SANITIZERS=ON` включает ASan/UBSan на GCC/Clang и `-fno-sanitize-recover=all`; CTest запускается с leak detection и `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`.
- Manifest validator проверяет exception constructs, mutable static declarations и наличие sanitizer hooks; это source guard, дополняющий реальные compiler/runtime tests.
- Каждый изменённый target собирается и запускается на всех применимых compilers.
- Недоступный toolchain или dependency явно записывается в verification notes; успешная проверка не заявляется.
- GitHub Actions покрывает hosted Windows/Linux/macOS. Старые MSVC и точные hardware performance tests требуют self-hosted runners.
- Актуальные third-party backends собираются на compilers, поддерживаемых upstream. Core matrix из-за них не сокращается.

## 11. Зависимости

- Core не требует external packages.
- FreeType, HarfBuzz, dav1d, miniaudio, Slug, Tracy, glad, wgpu-native и graphics SDK подключаются независимыми feature flags.
- Новая dependency не добавляется неявно. Сначала подтверждаются необходимость, license, compiler support, allocation model и C++11 compatibility adapter.
- Тесты могут использовать dependencies, которые core не требует.
- smol-atlas адаптируется к Athena memory resources с сохранением MIT/Unlicense notice.
- Third-party global state не считается Athena-owned state; его lifecycle и threading documentируются в adapter.

## 12. Commit checklist

Перед промежуточным `git acp`:

1. Проверить `git diff --check`, отсутствие generated files и build artifacts в корне.
2. Собрать изменённые core/C++20 targets и applications на VS2022; запустить их и проверить ожидаемый output/result.
3. Обновить `TASKS.md`, `HISTORY.md`, test README и versioned contracts.
4. Убедиться, что в коммите нет непроверенного функционального изменения или падения приложения.

Перед отметкой пункта `[done]` и acceptance:

1. Собрать изменённые core targets на VS2013/2017/2019/2022/2026 и WSL GCC/Clang.
2. Собрать C++20 targets на VS2019/2022/2026 и WSL GCC/Clang, выполнить полный CTest, sanitizers и приложения.
3. Проверить hosted CI по точному опубликованному SHA; недоступную проверку явно зафиксировать и не выдавать за успех.
