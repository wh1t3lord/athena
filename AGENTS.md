# Athena — правила разработки

## 1. Порядок и публикация

- Работа идёт последовательно по `TASKS.md`; `HISTORY.md` пополняется фактическими результатами после каждого проверенного пункта. Поддержка объявляется только после тестов.
- Обычный gate: focused **VS2013 и VS2026**, applications и manifests. Полная матрица с sanitizers и hosted CI обязательна после **10 завершённых пунктов** с прошлой полной проверки и перед release по опубликованному SHA. Другие compilers не запускаются на каждом промежуточном пункте.
- Фоновые compiler jobs запускаются с `disable_timeout` на стабильном snapshot. Исходники и тесты до их завершения не редактируются; документацию можно обновлять. Parallel evidence writers используют platform/PID work dirs, не общий `case.athb`.
- Не публиковать не компилирующиеся, падающие или непроверенные изменения. После исправления повторить затронутые тесты и приложения.
- Перед `git acp`: `git diff --check`, manifests, изменённые targets/applications, отсутствие artifacts, обновлённые `TASKS.md`/`HISTORY.md` и документация.
- Build output, logs, screenshots кроме committed goldens, crash dumps и кэши не коммитятся. `.obj`, executables, PDB и другие artifacts находятся только под `build/`; artifacts в корне удаляются перед commit.
- Hosted failure анализируется и исправляется с повторным запуском; infrastructure cancellation не выдаётся за compiler/test failure. Очередь runner не останавливает зелёную локальную работу.

## 2. Языки, ABI и файл

- `athena.h` — единственный файл библиотеки; `athena.cpp` не восстанавливать. `ATHENA_IMPLEMENTATION` определяется ровно в одном C++ translation unit.
- В начале `athena.h` обязателен Apache-2.0 header с `Copyright (c) 2026 wh1t3lord`, ссылкой на `LICENSE` и `SPDX-License-Identifier: Apache-2.0`; email не указывать.
- Public declarations совместимы с C99, implementation — с C++11 и C++20. Applications/consumer tests используют C++20 там, где toolchain поддерживает; VS2013/2017 проверяют C++11 core.
- MSVC v120 использует `ATHENA_NOEXCEPT=throw()`, `ATHENA_ALIGNAS=__declspec(align)` и `ATHENA_ALIGNOF=__alignof`; остальные C++ modes — `noexcept`, `alignas`, `alignof`. C99 использует compiler attributes через те же macros. Limits в v120 задаются 32-bit enum constants, а не `static constexpr` data members.
- C ABI не содержит STL/C++ objects, exceptions, RTTI или C++ destructors. Собственные `try`, `catch`, `throw` и RTTI запрещены; ошибки возвращаются через `athena_status_t`, отсутствие feature — `ATHENA_STATUS_NOT_COMPILED`.
- Все `ATHENA_..._ENABLED` по умолчанию равны **1** (`ATHENA_FEATURES_DEFAULT=1`). Отключение выполняется через конкретный `=0` согласованно во всех translation units. `ATHENA_FEATURES_DEFAULT=0` — явный whole-library opt-out для minimal/embedded profile, а не обычный default.
- Каждая compile-time возможность имеет независимый runtime switch. `athena_config_create()` включает compiled features, `athena_config_set_feature(..., 0)` отключает выбранную. Compile flag убирает код физически; runtime flag не меняет ABI и не вызывает скрытый рост памяти.
- `README.md`, public comments и вся документация — на English. Только `AGENTS.md`, `TASKS.md`, `HISTORY.md` — на Russian.
- `athena.h` редактируется напрямую: usage example, table of contents без line numbers, крупные секции с multiline banners, стабильные section IDs, Doxygen ownership/lifetime/threading/errors/version, формат `.clang-format`, warnings как errors.

## 3. UTF-8 и строки

- C API принимает UTF-8 через `athena_text_view_t {const char*, uint32_t byte_size}`. `char8_t`/STL не попадают в C ABI; `__cpp_char8_t` определяет C++20 adapter и `reinterpret_cast<const char*>` без копии.
- `ATHENA_TEXT` добавляет `u8` только при поддержке literals. Для strict C99/MSVC v120 non-ASCII передаются UTF-8 byte arrays/resources.
- Обязательны C99→C++11, C++11→C++11, C++20→C++11 и implementation-as-C++20 mixed-link tests; ASCII, Cyrillic, Chinese, Arabic, combining, emoji, empty, embedded NUL и malformed UTF-8.
- `std::string`, `std::to_string`, `std::stoul` и `path.string()` запрещены в apps/tools/tests. Текст хранится как char arrays/views и compact pooled records; C++ adapters лишь преобразуют указатели внешних строк без владения.
- String interning не создаёт unbounded cache: stable numeric IDs, compact string/chunk records, bounded lookup, full-byte collision checks и явные leases. External string chunks имеют sidecar directory, streaming/residency budgets и eviction только после release. Lookup на stack, если она дешевле cache.
- `001158_shared_strings` проверяет colliding IDs, huge 65 400-byte string, repeated ranges, fixed session memory и linear-vs-binary lookup. Sidecar writer использует bounded chunks с 32-bit size, empty sections начинают validation со своего offset.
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
- Исчерпание fixed pool сначала использует разрешённый streaming/admission path. При невозможности операции в budget — debug assert и `ATHENA_STATUS_OUT_OF_MEMORY`; повреждённое состояние не используется.
- Offset Allocator: pinned sebbbi/OffsetAllocator, MIT; PR fixes требуют regression/model tests, round-down PR #14 запрещён. O(1) bins, floor-bin best-fit с `dataSize >= request`; metadata `2 * max_allocations + 1`, max 32767 allocations/65535 nodes, без recursion/allocations.
- `ATHENA_CONTAINER_COUNTERS_ENABLED` и runtime `enable_counters` управляют opt-in per-container tracking; counters принадлежат container/resource и переносятся при move/swap.
- `athena::pmr::string` — C++11/VS2013 и C++20-compatible API поверх Athena resources; `std::string`/`std::pmr` запрещены. Mutable storage — bounded SSO/contiguous/chunk без automatic dedup; shared IDs только при доказанной выгоде. Ошибки возвращаются status без exceptions.
- JSON: pinned Boost.JSON `926b8eda434bf76d0beb7ab2c49a9102cc60faf9`, BSL-1.0. `basic/stream_parser` сохраняет `reset/write/write_some/finish/done/release`; status API, chunked input и caller stack scratch обязательны. Hidden heap/whole-document temporary запрещены; OOM/depth/token/output ownership явны.
- `check_json_oracle.py` проверяет exact Boost revisions, bitwise numbers, chunk invariance и duplicate-key DOM отдельно от SAX; anomaly требует exact case, upstream evidence и counter. Core не зависит от Boost/сети. External adapter требует user header до `athena.h` и feature flag, `src.hpp` включается один раз, feature 40 и Boost ownership проверяются отдельными runtime/reset/error tests.

## 5. Глобальное состояние и потоки

- Mutable namespace-scope variables, function-local `static`, singleton contexts, global pools/caches/callbacks запрещены. `static` функции внутренней компоновки разрешены; mutable data — только в caller-owned context/session/render/profiler/task state.
- Read-only `constexpr` lookup/version/shader arrays разрешены; нельзя изменять их через `const_cast`. Несколько Athena contexts независимы.
- Simulation публикует immutable frame snapshots. Modern backends используют per-frame/per-thread recording state, generation-safe resource ownership и fences; shared mutable state защищается явным protocol, а не глобальным lock.

## 6. Binary package и baker

- Self-contained package загружается максимум двумя sequential reads: fixed header и весь payload в финальный aligned caller buffer. Binary-only matched profile не выполняет parsing, DOM/layout/paint construction, pointer fixups или initial allocations.
- `athena_binary_header_t` — 64 bytes; offsets относительные, serialized pointers отсутствуют. Section record — 24 bytes с собственной версией; directory максимум 65535 bytes/2730 sections. Header хранит format/ABI/directory/baker/standards versions, profiles, required/optional feature bitmaps, payload size/alignment и metadata.
- Валидация проверяет magic/version/stride/count/alignment/ranges/chunks/duplicates. Unknown optional sections игнорируются; unknown required sections/features отклоняются до rendering. Короткие reads, OOM и malformed payload останавливают загрузку до использования данных.
- Старые IDs/strides не меняются. Новые данные — parallel optional sections/operations; capabilities и поведение — bit flags вместо взаимоисключающих enum, где допускаются комбинации. Feature IDs >=64 используют versioned extension config/section 54; исходные four-word arrays/header ABI не расширять. MAJOR — breaking format, MINOR — compatible extension, PATCH — fix без layout change; старые major конвертируются offline.
- Baker compile/runtime flags независимы. Canonical sorted input, aligned measure/write, LF HTML/CSS и unchanged binary resources дают repeated/reordered/CRLF-identical goldens. Writer — без allocations/temporary payload. `case.txt`, input HTML/CSS/DAT/MD, golden JSON/manifests и `expected-*.h` имеют `.gitattributes` `text eol=lf`; golden `*.rgba` помечаются `binary`, FNV текстового evidence считается от canonical LF.
- Multi-document packages используют shared interned sources/resources и canonical binary lookups. Resource modes: metadata, embedded, external-baked, external-runtime. Content IDs/FNV — change detection, не security.
- Source/stream sidecars versioned и deterministic. External I/O имеет отдельный instrumented callback contract; two-read относится только к self-contained package. Package хранит полный dependency graph, external resources не теряются.
- Semantic DOM/CSS, basic layout, paint, zoom variants — versioned linear sections с direct views. Текущие grammar/raster profiles ограничены и описаны в docs; они не выдаются за полный browser/font/image conformance.
- Zoom: feature ID 30, per-session `uint16_t` percent/default 100, independent compile/runtime flags, effective CSS viewport, до 18 non-default variants, optional sections 29–37. 100% identity, no bitmap-stretch substitute, no mutable global/cache/layout on lookup. BMP feature ID 31 — bounded 58-byte 24-bit 1×1 profile; raw RGBA4 остаётся byte-exact.
- Legacy HTML: profiles 1–4/features 32/34/35/36 выбираются exact DTD/public IDs. Latin-1→UTF-8, iterative bounded DOM/tables, implied nodes, FORM owner/state и caller-output encoding. PASS только по profile. Docs `html-{1.0,2.0,3.2,4.01}.md`, cases `001157`, `001160–001162`.
- From-memory: feature 33 компилирует raw HTML/CSS в тот же ATHB до load; file/memory используют один pipeline, canonical source remap и stable chunks. Caller arena, bounded flatten/stream output и resident budget разделяются; runtime parsing на matched load запрещён. Limits — `docs/from-memory.md`.
- XHTML: optional feature 41, profiles 5/6, exact public/system IDs и XHTML namespace. Iterative strict XML parser отклоняет HTML recovery, malformed names/attrs/entities; CDATA/Ruby/direct-TR rules проверяются четырьмя packages и RGBA/DOM evidence. Contract — `docs/xhtml.md`, case `001168`.
- HTML5 parser/tokenizer: feature 42/profile 7, bounded stacks и canonical Brave DOM. `--html5-tokenize --stdin` использует тот же `html5_next`: `001178`=114 exact+1 NUL limit. Полный parser PASS не заявлять.
- HTML5 forms/constraints: feature 42/profile 7, owner lookup, caller output и no network; initial options, disabled fieldset/first legend, CRLF, GET/POST, submit overrides и snapshots. Temporal — feature 45; bounded Windows-1252/NCR и NFA <=64 states/ranges/terms/fragments, malformed игнорируется. Cases `001170–001175`; полный validation PASS не заявлять.
- Corpora: `001189`=DOCTYPE; `001190–001212`=23 focused CSS1 cases, `001213`=acceptance; `tests24#3`=Chromium delta. HTML5 PASS не заявлять.
- CSS2 selectors: feature 73/section 63, 12-byte attribute/language records, independent compile/runtime switches. `001214` — 44 colors, 192 total geometry components, 44 normalized glyph-Y across idle/hover/focus; полный CSS2 PASS не заявлять.
- CSS2 origins: feature 74/section 64, 16-byte winning origin/declaration/specificity records. Порядок UA<user<author<author!important<user!important<UA!important вычисляется при bake; `001215` — 5 author exact + 4 spec-golden ranks. Полный CSS2 PASS не заявлять.
- CSS2 text: feature 75/sections 65/66, 8-byte style и 16-byte shadow records. `001216` — 65 computed exact + 20 revision deltas, 72 geometry, 19 glyph-Y; максимум две тени, 3×3 blur approximation и whole-word override не выдаются за Gaussian blur/UAX#9. Полный CSS2 PASS не заявлять.
- CSS2 positioning: feature 76/sections 67/68, 28-byte position и 8-byte stacking records. `001217` — 179 computed exact + 1 visibility delta, 84 geometry, 12 stacking/6 clips. Flat stable z-order не выдаётся за полный nested stacking; scrollbar UI и полный CSS2 PASS не заявляются.
- CSS2 sizing: feature 77/section 69, 18-byte four-dimension records с kind lookup. `001218` — 80 computed exact, 96 geometry, 22 glyph-Y; min>max отдаёт приоритет min, auto-height percentage с undefined containing height явно ограничен. Полный CSS2 PASS не заявлять.
- HTML5.1–5.3: features 45/46/47, independent compile/runtime switches. `001181–001183` — temporal, dialog/keygen, object/IDNA exact Brave deltas. Полные profiles PASS не объявлять.
- DOM mutations: feature 48, caller arena с fixed limits, linear visible preorder + detached subtrees и generation slots; structural links/ranges без recursion. Reserve — allocator/`max_memory_bytes` + compile/runtime reallocation; fixed OOM, compile-off `NOT_COMPILED`. `USER_EDIT` отделён от programmatic length, custom validity переживает reset, dynamic `form=` использует live ID. Callbacks — не JS bubbling, reentrant mutation — `BUSY`. `001184` — 11 Brave records, forms/tables; dynamic CSS/layout PASS не заявлять.
- HTML5 controls/media: features 43/44, independent switches и manifest directives. Linear controls/glyphs/batches; 16-byte media sessions, source fallback и bounded caller I/O. Basic 5x7/metadata; full UA/playback PASS не заявлять. Cases `001176/001177`.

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
- `tests/standards/coverage.txt` связывает standard/revision/feature/property/behavior/case/status/reference. Module inventory не равен coverage; placeholder PASS и скрытые skips запрещены. `N/A` требует machine-readable reason/spec evidence. Каждый upstream input распределяется по supported/pending/excluded.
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

- Core: VS2013 v120 (`D:\Program Files (x86)\Microsoft Visual Studio 12.0`), VS2017/2019/2022/2026; WSL GCC/Clang, C99/C++11/C++20. Applications C++20 — VS2019+ и современные GCC/Clang. При отсутствии VS2026 в `vswhere` использовать проверенный `18\Community`/`18\BuildTools` MSBuild fallback и выводить путь.
- `/W4 /WX` и `-Wall -Wextra -Wpedantic -Werror`; core собирается с disabled exceptions/RTTI где поддерживается. Каждый изменённый target проверяется на всех применимых compilers.
- GCC/Clang `ATHENA_ENABLE_SANITIZERS=ON`, ASan/UBSan, `-fno-sanitize-recover=all`, `ASAN_OPTIONS=detect_leaks=1`, `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`. Stress включает TSan там, где доступен.
- Недоступные toolchain/dependency/hardware фиксируются в verification notes и не выдаются за PASS. GitHub Actions покрывает Windows/Linux/macOS; старые MSVC и hardware performance требуют self-hosted runners.
- Gates: `tools/Verify-LocalMatrix.ps1`, полный `-Full`, hosted `-HostedCI` после публикации. Native/WSL/Release/manifest не запускать параллельно на `/mnt/d` (9p). Default-on — одна full library, variants отдельны. WSL `-j8` через `tools/verify_wsl.sh` (`ATHENA_WSL_JOBS`), native `/m:4`; `ATHENA_NATIVE_REBUILD=1` только для full rebuild. PCH на 9p не добавлять без измеренного выигрыша.

## 11. Зависимости и лицензии

- Core по умолчанию не требует external packages. Явно согласованы embedded/adapted: Offset Allocator, pinned Boost.JSON с BSL-1.0, smol-atlas, generated glad 2/3 compatibility и offline shader blobs. SVG/Lottie/text shaping — собственная реализация Athena; HarfBuzz не используется.
- User-provided через независимые flags/includes: FreeType, Slug, GLFW, SDL2, SDL3, graphics SDK/API loaders, wgpu-native, NRI, BGFX, Sokol и выбранные script engines. Их types не попадают в общий C ABI.
- dav1d, miniaudio, Tracy и новые lightweight codecs имеют явно задокументированный embedded/external adapter policy до интеграции. Каждый embedded adapter имеет opt-out/external-include override; user version подключается до `athena.h`, а bundled code не объявляет конфликтующие symbols/dependencies.
- Новая dependency требует pinned source/revision, license/attribution URL, compiler/allocation/threading review и C++11-compatible boundary. Third-party global state не считается Athena-owned, но lifecycle/threading документируются.
- Авторство и исходные URLs сохраняются в header/notice, bundled source не удаляет upstream license. Обновление dependency не меняет binary/C ABI без versioned extension.

## 12. Cache audit и WebAssembly acceptance

- Cache audit `athena.h` выполняется по секциям с измерениями working set, времени и cache misses до/после на одинаковых fixtures. Оптимизации layout/lookup/stack-vs-cache подтверждаются raw results, полной применимой matrix и отсутствием regressions; количественные claims требуют среды и методики измерения.
- WASM использует pinned Emscripten и reference RGBA8→Canvas, сохраняя single-header C99/C++11 core. Ordered web gallery показывает все visual cases через versioned precomputed packages/variants и остальные cases с фактическим executable/metadata status. Навигация Left/Right и held-key 350/90 ms совпадает с native.
- Отдельный Debug UI control вызывает Athena DevTools без перехвата browser Ctrl+Shift+I. GitHub Pages публикуется через pinned reproducible workflow; `https://wh1t3lord.github.io/athena/` добавляется в README как доступная ссылка только после фактического deploy и проверки в Brave.
- Responsive acceptance выполняет настоящий relayout при DPR 1 на всех 12 разрешениях из `TASKS.md` 18.5, включая `320×568` и `2560×1440`. Bitmap scaling не заменяет layout; screenshots, controls, Athena DevTools, browser console и tolerances проверяются после каждого resize.
