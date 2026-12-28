# Athena — задачи

Статусы: `[pending]` — не начато, `[in progress]` — в работе, `[done]` — реализовано, проверено и опубликовано, `[blocked]` — внешняя блокировка с доказательствами.

Каждый функциональный пункт завершается тестами, документацией, `HISTORY.md`, focused VS2013/VS2026 gate и `git acp`; полная compiler matrix и hosted CI выполняются по cadence из `AGENTS.md` и обязательно перед release.

## Этап 0 — контракт и инфраструктура

- [done] **0.1. Базовый single-header.**
  - C99 declarations, C++11/C++20 implementation, `ATHENA_IMPLEMENTATION`.
  - Human-readable section banners и table of contents.
  - Version/status/feature bitmap/config APIs.
  - Fixed 64-byte binary header с compatibility validation.
  - UTF-8 views и C++20 `char8_t` adapters.
  - Удалить `athena.cpp`.
- [done] **0.2. Правила проекта.**
  - Создать `AGENTS.md` со всеми согласованными ограничениями.
  - Зафиксировать memory types, no-exceptions, no-global-state и commit checklist.
- [done] **0.3. Language interoperability tests.**
  - C99→C++11, C++11→C++11, C++20→C++11, implementation-as-C++20.
  - Отдельные numbered case directories и README для `000001–000004`.
  - Машинный `tests/manifest.txt`.
- [done] **0.4. Standards и test manifests.**
  - Зафиксировать HTML/XHTML profiles и publication URLs.
  - Зафиксировать CSS1/2/2.1 и CSS Level 3 module inventory с revision URLs.
  - Отдельно перечислить Flexbox, Grid, Transforms, Animations, Transitions, Media Queries и RML/RCSS.
  - Описать статусы `PASS/FAIL/N/A`, reference types и требования README.
- [done] **0.5. Три C++20 smoke-приложения.**
  - `athena_conformance`: numbered case listing и Left/Right navigation с repeat.
  - `athena_stress`: deterministic simulation/render/task smoke scenarios.
  - `athena_profiler`: heavy-document placeholder manifest и in-app CPU/GPU panel smoke data.
  - Автоматические non-interactive checks ожидаемого output и exit code.
- [done] **0.6. Offline Visual Studio generators.**
  - `ide/vs/vs13`, `vs17`, `vs19`, `vs22`, `vs26`.
  - Общий native project generator для v120/v141/v142/v143/v145 без зависимости от removed CMake VS2013 generator.
  - Готовые `.sln/.vcxproj` в `ide/vs/vsXX` и versioned generation/verification commands.
  - Проверить committed solutions, генерацию, Rebuild и tests каждой конфигурации.
- [done] **0.7. CI/CD.**
  - Windows/Linux/macOS builds для C99, C++11 и C++20.
  - MSVC/GCC/Clang matrix и warnings-as-errors.
  - Проверка test folders/README/manifest и `git diff --check`.
  - Документировать self-hosted VS2013/VS2017 и hardware performance jobs.
- [done] **0.8. Этап 0 acceptance.**
  - Обновить root README с актуальным integration и build workflow.
  - Проверить все локальные compilers и applications.
  - Проверить отсутствие generated files в Git и опубликовать итоговый commit этапа.

- [done] **0.9. Интернационализация документации.**
  - Перевести root README, `ide/vs/README.md`, `tests/standards/README.md` и все case README на English.
  - Сохранить `AGENTS.md`, `TASKS.md` и `HISTORY.md` на Russian.
  - Обновить обязательные английские README sections в Python/C++ validators.
  - Проверить отсутствие русского текста вне трёх разрешённых файлов и пройти compiler/application matrix.

## Этап 1 — память и containers

- [done] **1.1. Memory resources.** Fixed, monotonic, pool, temporary-buffer и user callbacks; alignment/overflow/OOM tests.
- [done] **1.2. Vector.** C++11 PMR-like resource support, external storage, growth/no-growth и generation-safe indices.
- [done] **1.3. Inplace vector/span/chunks.** Stack storage, fixed strides, 16-bit local indexing и large-array chunking.
- [done] **1.4. Invalidation counters.** Allocation/reallocation/high-water marks без mutable globals.
- [done] **1.5. Stress и compatibility.** Exception-free builds, ASan/UBSan, fixed-pool exhaustion и multiple independent contexts.
- [done] **1.6. Offset allocator.** Адаптировать O(1) подход [sebbbi/OffsetAllocator](https://github.com/sebbbi/OffsetAllocator), pinned `3610a7377088b1e8c8f1525f458c96038a4e6fc0`, MIT notice, Athena resources и 16-bit handles.
  - Исправить off-by-one из PR #10 и clang-cl intrinsic selection из PR #15.
  - Проверить взаимоисключающие bin-search исправления PR #14/#11 тестами `256+68 / allocate(255) / allocate(67)` и fuzz/model comparison; не переносить unverified patch без доказательства invariant.
  - Metadata bound: `2 * max_allocations + 1`, max 32767 live allocations; bin fast path O(1), fragmented fallback только floor bin с best-fit и проверкой `dataSize >= request`.
  - Учесть include guards (#8), safe ownership/move (#5), явную инициализацию (#4); рекурсия, mutable globals, exceptions и скрытые allocations запрещены.
  - Добавить fragmentation, exhaustion, coalescing и generation-validation cases с отдельными README.
- [done] **1.7. Adaptive memory и streaming policy.** Уточнённый контракт: disabled reallocation не запрещает работу с большими документами, а выбирает bounded streaming вместо расширения pools.
  - Compile flags `ATHENA_CPU_STREAMING_ENABLED`/`ATHENA_GPU_STREAMING_ENABLED`, независимые runtime switches, byte budgets, resident windows и explicit resource hints.
  - Growth-only, streaming-only и adaptive modes; deterministic behavior и zero steady-state reallocations после warmup.
  - Собирать per-session high-water marks и sliding-window/EMA occupancy без mutable globals. Учитывать sustained thresholds и hysteresis, а не одиночный frame spike.
  - После warmup ограничивать capacity наблюдаемым working set с capped headroom; запрещать неограниченное geometric growth и growth/eviction flapping.
  - Large/sequential resources направлять в streaming bypass по size/budget/predicted-residency threshold; явные sequential/transient/persistent hints имеют приоритет.
  - Admission control обязан сохранять место для pinned/in-flight data. При невозможности корректно представить операцию в budget возвращать явный status, не переполнять pool.
  - Тесты: fixed-budget oversized input, warmup plateau, spikes, oscillation, huge resource bypass, admission failure и repeatable memory ceiling.
  - [done] **1.7.1. C99 adaptive policy.** Fixed/growth/adaptive decisions, 16-sample window, EMA, sustained hysteresis и pinned reserve.
  - [done] **1.7.2. CPU streaming primitives.** Fixed-layout caller memory, bounded request/payload slots, chunk ranges, generation-cancel, I/O pump и double-buffered scratch.
  - [done] **1.7.3. GPU lifecycle model.** Bounded staging ring, upload packets, fence-delayed reuse, backpressure и tests без synchronous waits; backend integration остаётся в 9.13.
- [done] **1.8. Bounded shared-string storage.** Полностью исключить `std::string` из собственного runtime/offline кода; использовать char arrays/views и stable numeric string IDs. Реализовать compact records, full-byte collision resolution, bounded external chunk directory, explicit leases и streaming без роста cache. Измерить stack lookup против cache, проверить huge strings, duplicate/collision cases, eviction, repeated access и memory ceiling.
  - `std::string`/`path.string()` удалены из applications, tools и tests через bounded text/path helpers с сохранением CLI/rendered output. Добавлен `001158_shared_strings` с C99/C++11/C++20 coverage colliding IDs, deduplication и deterministic package.
  - Sidecar writer переведён на bounded chunks с 32-bit size; 65 400-byte string проходит 8 ranges по 256-byte chunks с lease blocking, 2 045 evictions и fixed 4 400-byte session. Empty sections инициализируют expected offsets корректно.
  - VS2022 CTest проходит 1 180/1 180; committed offline solutions, WSL compilers, Release и ASan/UBSan перед `[done]` и `git acp` завершены успешно.
- [done] **1.9. VS2013-compatible PMR string.** Реализовать `athena::pmr::string` поверх существующих memory resources с C++20-compatible API по форме и поведению безопасных операций `std::pmr::string`, сохраняя C++11/VS2013 implementation и C99 core. Не использовать `std::string`, STL-владение или `std::pmr` внутри Athena; C++20 adapters/differential tests на стороне tests могут сравнивать поведение с `std::pmr::string`.
  - Зафиксировать resource constructors, iterators/access, append/assign/insert/erase/replace, compare/substr/find, capacity/reserve/resize и move/swap semantics. Для fallible operations предоставить `athena_status_t`/checked variants вместо исключений; привычные read-only/lookup overloads сохранить по форме, документировать каждое сознательное API-отличие без скрытых исключений.
  - Сравнить bounded SSO/inline char storage с immutable shared string IDs: обычный mutable string не дедуплицируется автоматически; interning применяется только для повторно используемых immutable keys/names, где полная стоимость hash/collision/lease ниже выгоды. Предоставить explicit shared-string view/conversion без второго владельца и лишнего копирования.
  - Использовать 8-bit tags/local indices, 16-bit bounded indices и 32-bit byte offsets/sizes только там, где требуется; contiguous hot path, caller arena, bounded chunk spill и отсутствие mutable global caches. `ATHENA_STRING_ENABLED` и streaming/reallocation switches имеют независимые compile/runtime controls; fixed mode возвращает OOM или направляет данные в explicit streaming path.
  - Добавить отдельные numbered cases для SSO, large strings, memory exhaustion, resource move/swap, collision-free interning choice, C++20 `std::pmr::string` differential behavior, `char8_t` и VS2013 C++11. Измерить memory/cache effects против views/shared IDs и не утверждать выгоду без результатов.
- [done] **1.10. Полностью потоковый Boost.JSON-compatible JSON.** Адаптировать [Boost.JSON](https://github.com/boostorg/json), pinned revision `926b8eda434bf76d0beb7ab2c49a9102cc60faf9`, [Boost Software License 1.0](https://www.boost.org/LICENSE_1_0.txt) и copyright notices Vinnie Falco/Krystian Stasiowski. Встроенная адаптация не требует Boost в core; external-header adapter получает независимый compile/runtime switch и явную version/provenance policy.
  - Сохранить по форме `parse_options`, `basic_parser` SAX handler и `stream_parser`: `reset`, `write`, `write_some`, `finish`, `done`, `release`, temporary buffer constructors, sticky errors, extra-data handling и повторное использование parser state. Добавить compatible streaming serialization/value access там, где это требуется adopted API; каждое отличие из-за запрета exceptions/STL владения описать и покрыть status-based overloads вместо throwing paths.
  - Любой JSON обрабатывается последовательными chunks, без обязательной загрузки всего документа. Parser использует caller-provided stack `unsigned char temp[N]` для state/SBO/transition scratch и bounded caller resource для spill; скрытый heap fallback, неограниченный depth cache и whole-document temporary запрещены. При исчерпании явного budget возвращается OOM либо используется streaming/spill path без потери корректности.
  - Strings/keys/numbers могут пересекать любую границу buffer: escape/UTF-8/UTF-16/surrogate state и number FSM сохраняются итеративно; SAX части выдаются без сборки гигантской строки. Optional bounded `value` использует linear records/shared или streamed strings с отдельным ownership/lifetime, не заставляя SAX-пользователя материализовать document.
  - Реализовать strict JSON и `allow_comments`, `allow_trailing_commas`, `allow_invalid_utf8`, `allow_invalid_utf16` и precise-number policy совместимые с pinned Boost. Full-precision числа получают bounded token spill и проверенную conversion, а не неограниченное temporary allocation.
  - Cache-friendly token loop: sequential reads, compact state/transition lookup, bounded number SBO, минимум backtracking и pointer fixups, no recursion. Замерять cache misses, input/chunk sizes и parser scratch peak; доказывать поведение тестами, а не предполагать преимущество Boost implementation.
  - Отдельные numbered cases для каждого grammar/options/API behavior, every-byte split и randomized chunks, large/deep JSON, duplicate keys, malformed UTF, number extremes, OOM, reset/reuse, trailing bytes, serialization и independent parser instances. Сравнить results/errors с pinned Boost.JSON в C++20 oracle tests и пройти upstream-applicable/JSONTestSuite cases, VS2013 и sanitizers. Документировать bounded acceptance и лицензии в English docs.
  - [done] **1.10.1. Default-on/opt-out policy.** Все `ATHENA_..._ENABLED` по умолчанию `1`; конкретный `=0` отключает физическую реализацию. `ATHENA_FEATURES_DEFAULT=0` — явный whole-library minimal profile. `athena_config_create()` включает compiled features по умолчанию; targeted disabled tests, minimal implementation, baseline, README и English docs обновлены и проходят compiler matrix.
  - [done] **1.10.2. Build-system bottlenecks.** Объединить пять идентичных default-on implementation libraries, сохранив distinct minimal/disabled/fixed variants. Полный gate выполнять последовательно через `tools/Verify-LocalMatrix.ps1`, WSL default `-j8`, native incremental `/m:4` с explicit `ATHENA_NATIVE_REBUILD=1`. Зафиксировать baseline/after timings и отклонить PCH по фактическому I/O результату на 9p, не уменьшая покрытие.
  - [done] **1.10.3. External Boost header adapter.** Реализовать opt-in external Boost.JSON adapter поверх независимого compile/runtime switch, с явной version/provenance policy и отсутствием скрытой dependency. Проверить включение через user-provided Boost headers, physical opt-out, default core без Boost и behavior parity с embedded parser.
  - Каденс проверки: focused **VS2013/VS2026** на каждом пункте, полная compiler matrix и hosted CI после **10 завершённых пунктов** с момента предыдущей полной проверки и обязательно перед release. `tools/Verify-LocalMatrix.ps1` — focused, `-Full` — полная локальная матрица, `-HostedCI` — hosted workflow по опубликованному SHA. Пункт **1.10.3** — первый в текущей cadence group.
  - Порядок после 4.4: **1.9 → 1.10 → 4.5**, затем остальные этапы по плану.

## Этап 2 — бинарный package и baker

- [done] **2.1. Section directory.** Versioned records, required/optional flags, strides, chunks и relative offsets.
- [done] **2.2. Two-read loader.** Instrumented reader, aligned user memory, zero temporary copies и structural validation.
- [done] **2.3. `athena_bake`.** Deterministic output, source manifest, profiles и source maps только для debug.
- [done] **2.4. Multi-document package.** Shared strings/styles/resources, document manifest и cross-document IDs.
- [done] **2.5. Resource graph.** Embedded, external-baked, external-runtime, content IDs, cycles и callback I/O.
- [done] **2.6. Compatibility suite.** Golden binaries, MAJOR/MINOR/PATCH, unknown flags/sections и offline migration policy.
- [done] **2.7. Semantic image.** Linear DOM, interned strings, CSS tables и lookup acceleration без runtime DOM construction.
- [done] **2.8. CPU streaming.** Chunk directory, bounded resident windows, prefetch/read-ahead, cancellation/generation checks и double-buffered scratch из session budget. I/O выполняется вне render thread; two-read contract относится к self-contained package, а external streamed chunks имеют отдельный instrumented callback contract.
  - Без reallocation использовать preallocated slots и recycling; с reallocation применять adaptive admission/residency policy из 1.7, не увеличивая pools для бесконечного stream.
  - Покрыть cache misses, out-of-order completion, EOF/truncated input, backpressure, large strings/resources и concurrent sessions.
- [done] **2.9. Runtime text compilation и from-memory input.** File и raw memory HTML/CSS (позднее ARCSS) проходят один bounded compile pipeline и превращаются в тот же binary package перед DOM/layout/render. C99 source descriptors содержат char arrays/byte sizes/logical IDs, dependency callbacks и caller-owned memory/output; multi-document input разделяет resources/strings. Реализовать deterministic measure/compile/write, streaming больших inputs, external-resource policy и package output без обязательного файла. Проверить identical file/memory bytes, malformed UTF-8, source lifetime, OOM, cancellation, repeated builds, zero parser/layout в matched binary load и independent sessions.
  - Добавлены `ATHENA_SOURCE_COMPILE_ENABLED`, feature ID 33 и versioned C99 sessions для supported source subset. Raw bytes копируются, canonical documents/sources/references/dependencies не зависят от input order, shared CSS/resources привязаны к document mappings, external-baked/runtime сохраняют отдельный I/O contract.
  - Runtime compiler повторяет offline `000047` package: 3 008 bytes, 23 sections, FNV `0x564C3601`; matched load использует два reads и reference RGBA `0x1840DDC5`. C99/C++11/C++20/disabled/fixed targets добавлены в `001159_from_memory` с English README и `docs/from-memory.md`.
  - Chunked string pool и ATCH поддерживают 65 400-byte text и aggregate pool свыше 65 535 bytes: 8 ranges, 2 045 evictions, fixed 4 400-byte reader session. Исправлены move-only vector relocation, VS2013 records, canonical default remap, external embedding, section alignment и chunk-boundary CSS lookup.
  - При `ATHENA_REALLOCATION_ENABLED=0` прежний `enable_growth` сохраняет `NOT_COMPILED`; новый `enable_bounded_growth` разрешает chunks только для `has_bounded_storage()` resources. Fixed C99/C++20 targets подтверждают ordinary parity и streaming без upstream allocations.
  - Проверены VS2022 Debug/Release (**1 186/1 186**), WSL GCC/Clang Debug/Release (**1 185/1 185**), GCC/Clang ASan+UBSan (**1 185/1 185**), committed solutions VS2013–VS2026 и applications. Offline solutions содержат 58 projects для VS2013/2017 и 89 для VS2019/2022/2026; manifests проходят 1 159 cases и 51 VS2013 test per configuration.

## Этап 3 — первый сквозной rendering slice

- [done] **3.1. Минимальный HTML/CSS.** `html/head/body/div/span/p`, colors, basic block/inline layout и UTF-8 text.
  - Versioned boxes/text runs/glyph records, exact environment profiles и validation-only C99 lookup.
  - Bounded selectors/cascade/inheritance, px/auto/percent-width, padding/margin и deterministic wrapping.
  - Golden rebuild, C99/C++11/C++20 tests, malformed input, committed solutions и compiler/hosted matrix.
- [done] **3.2. Display list и batching.** Rect/text/image primitives, paint order, clips и frame packet.
  - Versioned 32-byte commands, 12-byte batches и 24-byte clips с 16-bit links.
  - Offline resource/image resolution, ordered maximal-run batching и allocation-free C99 validation/views.
  - Golden rebuild, language/compiler matrix, committed solutions и hosted verification.
- [done] **3.3. Reference backend.** Offscreen output/readback и базовый GPU path.
  - C99 render API для готового frame packet, caller-owned reference context/pixels/scratch, native-only D3D11 output, explicit readback и ordered target/context lifetime.
  - Portable RGBA8 rect/text/image rasterization, 5×7 glyph lookup при scale 2, raw 1×1 RGBA resources, alpha blending, parent/nested/zero-area clips и nonempty draw-call statistics.
  - Реальный D3D11 WARP pipeline с precompiled VS/PS arrays, исходным HLSL и offline generator/validator; полный `memcmp` parity с reference в C99/C++20.
  - Numbered cases `000042–000046`, English README, independent text/image packages, decoded PNG golden и partial `tests/standards/coverage.txt`; полное per-feature conformance inventory остаётся в 3.7.
  - Проверить VS2013–VS2026, WSL GCC/Clang, Release, ASan/UBSan, applications, committed solutions, hosted CI и опубликовать через `git acp`.
- [done] **3.4. End-to-end test.** Source → bake → two reads → matched render snapshot → Chromium comparison.
  - Numbered `000047_source_to_pixel` с English README и deterministic solid rect/clip fixture без зависимости от font rasterization. Реальный `athena_bake --paint`, repeated/reverse-order rebuild, два reads, validated frame и reference RGBA8 output.
  - Real Brave 159.1.101.67 через loopback DevTools `Page.captureScreenshot`, isolated profile, 640×480/DPR 1, repository-relative provenance и корректное завершение только тестового browser process.
  - Portable RGB/RGBA PNG codec, decoded pixel comparator, black/magenta diff, hashes и zero tolerance: 0 different pixels, 0 max channel delta, RGBA FNV-1a `0x1840DDC5` у Athena и Brave. Не переносить результат на полный HTML/CSS/text conformance.
  - C99/C++20 consumers, C++20 baker integration, machine-readable browser/comparison manifests, coverage mappings, portable hosted validation, committed solutions, compiler/sanitizer matrix и `git acp` с hosted verification.
  - HTML/CSS source bytes нормализуются in-place к LF перед content IDs/baking; generated-CRLF rebuild обязан совпадать с golden. Binary resources не нормализуются. Hosted MSVC failure diagnostics используют `LastTest.log` annotations без JUnit-version dependency.
- [done] **3.5. Conformance application.** Первый визуальный case, reference/diff views и held-key navigation.
  - `000047_source_to_pixel` через two reads и reference RGBA8, WIC decode pinned Brave, per-pixel black/magenta diff и явные zero-delta stats.
  - Win32 per-instance window без mutable globals и external GUI dependency; Athena/Brave/diff panes, Tab view cycle, Left/Right wrap и 350/90 ms held-key repeat.
  - `--case`, `--view`, `--ppm` и автоматический native window smoke с real HWND и closing. Non-Windows output и mismatch model не выдаются за native GUI coverage.
  - C++20 documentation, committed solutions, VS2022 end-to-end, полная compiler/sanitizer matrix и `git acp` с hosted verification.
- [done] **3.6. Browser-style document zoom.**
  - Per-session `uint16_t` zoom percent с default 100, `ATHENA_ZOOM_ENABLED` и runtime switch; отделить document zoom от OS DPR и других sessions.
  - Проверить и зафиксировать Brave step ladder, Ctrl+plus/minus/0, Ctrl+wheel и held-key repeat. Effective CSS viewport и matched precomputed variants/offline rebake, 100% identity; не подменять browser layout простым растяжением bitmap.
  - Numbered tests независимых sessions, wrapping/clips/images и bounded cache при repeated switching. Сравнить screenshots/pixel-diff с pinned Brave для каждого zoom step и задокументировать browser version, environment и tolerances.
- [done] **3.7. Per-feature conformance registry.**
  - Создан `tests/standards/coverage.txt` со связью standard/revision/feature/property/behavior/case/status/reference: 2 205 baseline mappings плюс 23 focused evidence mappings.
  - Созданы 1 094 feature cases `000062–001155` с append-only IDs, English README, inputs, expected behavior, references, environment и pass criteria. Добавлен infrastructure case `001156_feature_registry`.
  - Добавлены pinned source extractor, behavior-only inventory, deterministic generator, input hashes и standalone C99 runner. Validator отклоняет missing mappings, placeholder PASS и скрытые skips; `N/A` требует машинно читаемой причины и spec evidence. Registry metadata не объявляется полной feature conformance.
  - Conformance application показывает все 1 156 cases через ordered visual/metadata views и held-key navigation. Остались полная compiler/sanitizer matrix, hosted CI и acceptance.

## Этап 4 — HTML/XHTML по профилям

Для каждого profile реализовать tokenizer/tree construction, default behavior, DOM API, bake/runtime behavior и последовательные rendering tests с README.

- [done] **4.1. HTML 1.0 draft.** Historical element inventory и spec-derived goldens.
  - Реализован versioned offline profile для всех 44 элементов `draft-ietf-iiir-html-01` (June 1993, version 1.2): DTD attrs/content/EMPTY, old-style implied `HTML`, Latin-1→UTF-8, raw/preformatted text, unique anchors и navigation records.
  - Реализованы historical display defaults, preformatted/tab layout, intrinsic RGBA4/BMP `IMG`, linear DOM/layout/paint baking и two-read C99 access без runtime rebuilding. Добавлен `ATHENA_HTML10_ENABLED` и optional feature ID 32.
  - Case `001157_html10_draft` содержит English README, deterministic package/PNG/JSON evidence, C99/C++11/C++20 tests, 22 rejection inputs, old-style и two-document navigation. Registry различает HTML1 PASS и незавершённые later profiles.
  - Проверены VS2022 Debug/Release (1 177/1 177 каждый), committed solutions VS2013–VS2026, WSL GCC/Clang Debug/Release (1 176/1 176 каждый) и GCC/Clang ASan+UBSan (1 176/1 176 каждый). Все три applications проходят smoke. Hosted CI проверяется по cadence после 15 задач и перед release.
- [done] **4.2. HTML 2.0.** Forms и базовая document structure.
  - Реализован RFC 1866 profile: exact DOCTYPE variants, document normalization, Latin-1, DTD/content checks, optional/raw tags, iterative linear DOM и optional feature ID 34. Raw-end/document-root boundaries имеют отдельные regressions.
  - C99 `athena_html20_form_encode` формирует initial-state GET/POST в caller buffer без allocations: ACTION→BASE→logical path, nested radio groups, hidden/checked/selected values, MULTIPLE и CR LF/urlencoding.
  - Control layout/rendering поддерживает password bullets, radio state, hidden, empty text, SELECT whitespace и TEXTAREA lines через `ATHENA_LAYOUT_TEXT_CONTROL`. Два spec-derived packages и RGBA/PNG evidence воспроизводятся детерминированно.
  - Case `001160_html20_forms` покрывает 26 rejections, malformed UTF-8, C99/C++11/C++20/disabled и repeated/reordered/CRLF builds. Registry cases `000326–000328` связаны с evidence; navigation и полный later-profile corpus остаются в следующих пунктах.
  - Проверены VS2022 Debug/Release (1 191/1 191 каждый), committed solutions VS2013–VS2026, WSL GCC/Clang Debug/Release (1 190/1 190 каждый) и GCC/Clang ASan+UBSan (1 190/1 190 каждый). Applications, manifests и 5/5 native solutions успешны. Hosted CI проверяется по cadence после 15 задач и перед release.
- [done] **4.3. HTML 3.2.** Tables и legacy presentation behavior.
  - Реализованы все 70 элементов pinned W3C profile: DTD attrs/content, additional Latin-1 entities, raw STYLE/SCRIPT, optional TR/TH/TD, plaintext EOF и iterative linear DOM. Добавлены `ATHENA_HTML32_ENABLED` и optional feature ID 35.
  - Offline table grid использует fixed 256-column occupancy, 16-bit row/column/span, iterative nested tables и sorted binary lookup. Width/height учитывают spans и cellspacing; реализованы TH/cell alignment, vertical alignment, NOWRAP, bottom caption и border/grid.
  - Legacy presentation включает BASEFONT/FONT metrics, body/font colors, image dimensions, BR/HR и APPLET fallback. HTML2 FORM encoder принимает HTML3.2; control validation допускает feature 35.
  - Case `001161_html32_tables` содержит English README, deterministic package/PNG/JSON evidence, C99/C++11/C++20/disabled tests и 26 rejection cases. Registry cases `000330–000332` связаны с evidence.
  - Package — 26 048 bytes / `0xE5AB314F`, RGBA — `0xCF963BE4`; table 512×100, rowspan 38, nested 40×20, bottom caption и nowrap overflow проверены actual boxes/glyphs. Исправлены rowspan occupancy и однократная обработка direct TR; header/wide fixture имеет три колонки, continuation cell разделяет вторую колонку с предыдущей nonspanning cell.
  - Проверены VS2022 Debug/Release (1 196/1 196 каждый), committed solutions VS2013–VS2026, WSL GCC/Clang Debug/Release (1 195/1 195 каждый) и GCC/Clang ASan+UBSan (1 195/1 195 каждый). Applications, manifests и 5/5 native solutions успешны. VS2026 resolver получил проверенный fallback для пропущенной vswhere installation. Hosted CI проверяется по cadence после 15 задач и перед release.
- [done] **4.4. HTML 4.01.** Strict/Transitional/Frameset и quirks-related rules.
  - Добавлены `ATHENA_HTML401_ENABLED`, optional feature ID 36 и exact public identifier selection. Strict покрывает 77 элементов, Transitional — 14 legacy additions, Frameset — FRAME/FRAMESET/NOFRAMES и отдельную root validation.
  - Реализованы required/core/i18n/event attributes, unique IDs, iterative raw/optional parsing, implied TBODY и DTD structure checks. FORM сохраняет caller-output/no-allocation API, document-order OPTGROUP, readonly и исключает disabled controls/options/groups, file и неактивированный BUTTON.
  - Table groups проверяют CAPTION/COL/THEAD/TFOOT/TBODY+, порядок и nonempty rows. Fixed 256-column occupancy исправлен для rowspan; direct TR обрабатывается однократно, каждая section имеет отдельный ID, visual order THEAD→TBODY→TFOOT не меняет preorder DOM и исходный table-flow.
  - Case `001162_html401_profiles` содержит English README, C99/C++11/C++20/disabled tests, 38 rejection inputs и deterministic three-profile package/PNG/JSON evidence. Strict — 24 640 bytes / `0x05E9714F`, RGBA `0xF6702265`; Transitional — 8 512 / `0x4C391442`, RGBA `0x32DB6F45`; Frameset — 2 368 / `0x8CA04F76`, RGBA `0x17C860E5`. Registry cases `000334–000336` связаны с evidence.
  - Исправлены HTML 3.2 rowspan occupancy и duplicate direct-row processing; header/wide fixture использует три колонки и continuation cell проверяет вторую колонку. Обновлённый package — 26 048 bytes / `0xE5AB314F`, RGBA `0xCF963BE4`.
  - Offline solutions содержат 67 projects VS2013/2017 и 104 VS2019/2022/2026, 60 unique VS2013 tests per configuration. Проверены VS2022 Debug/Release (**1 201/1 201**), WSL GCC/Clang Debug/Release и GCC/Clang ASan+UBSan (**1 200/1 200** каждый), все committed native solutions и applications. Manifests — 1 162 cases, 2 236 focused mappings; generator/evidence возвращают zero changed files. Hosted CI проверяется по cadence после 15 задач и перед release.
  - Следующий порядок после публикации: **1.9 PMR string → 1.10 streaming JSON → 4.5 XHTML**.
- [done] **4.5. XHTML 1.0/1.1.** XML parsing, namespaces, well-formedness и XML-specific errors.
  - Добавлены `ATHENA_XHTML_ENABLED`, optional feature ID 41 и profiles 5/6. XHTML 1.0 выбирает Strict/Transitional/Frameset по exact public/system identifiers; XHTML 1.1 использует Strict без legacy Frames. Root `html` обязан содержать `xmlns="http://www.w3.org/1999/xhtml"`, exact XHTML DOCTYPE обязателен до root.
  - Итеративный XML parser с bounded 256-entry stack реализует case-sensitive names/enumerated values, required end tags, quoted/full boolean attributes, `/>` и explicit empty-end forms. HTML error recovery, unquoted/minimized attributes и неправильное nesting отклоняются.
  - Реализованы CDATA для SCRIPT/STYLE, `&apos;`, полный named-entity lookup, lowercase hex references, XML character/line-end/attribute whitespace validation, form-feed rejection и unique `id`. C99 `athena_dom_language` даёт `xml:lang` приоритет над `lang`.
  - Normative Appendix B запрещает вложения `a`, `pre`, `button`, `label`, `form` на всех глубинах. XHTML 1.1 проверяет simple/complex Ruby и positive `rbspan`; direct `TR` не получает implied `TBODY`. Optional DTD attributes и порядок table sections имеют positive/negative coverage.
  - `001168_xhtml_profiles` содержит English README, deterministic binary/RGBA/JSON evidence, C99/C++11/C++20/disabled tests, all 77 Strict elements, XHTML 1.1 Ruby, 60 malformed XML cases и optional-attributes positive case. Пакеты загружаются двумя reads без text parsing/DOM construction.
  - Strict — 25 600 bytes / `0x687490CA`, RGBA `0x0A404765`; Transitional — 7 808 / `0x69B76149`, RGBA `0x1B157F65`; Frameset — 2 368 / `0x4DEB6CF1`, RGBA `0x17C860E5`; XHTML 1.1 — 9 344 / `0x6CDB8243`, RGBA `0x31691CB5`. Полный VS2026 CMake CTest на итоговом дереве — **1 218/1 218**; HTML 4.01 regressions и manifest/evidence guards успешны. Focused VS2013/VS2026 gate завершён за **2:59.535**: VS2013 — **41.324 s**, VS2026 — **29.357 s**, manifest/license — **108.661 s**. Пункт 4.5 — второй в текущей cadence group; полная matrix/hosted CI выполняются после 10 пунктов и перед release.
- [in progress] **4.6. HTML 5.0.** Tokenization, tree construction, semantics, forms и media elements в UI scope.
  - [done] **4.6.1. Tokenizer и tree construction.** `ATHENA_HTML50_ENABLED`, optional feature ID 42 и profile 7. Потоковый tag/attribute tokenizer, RCDATA/RAWTEXT/PLAINTEXT, implied structure, optional ends, direct TBODY, bounded foster insertion и active-formatting reconstruction. Case `001169_html50_parser`: все 101 элементы, implied/recovery/tokens/index, C99/C++11/C++20/disabled, deterministic binary/RGBA и canonical Brave DOM evidence. Uppercase raw-end regression использует stack-canonical name и отдельный повторный Brave capture. Полный VS2026 CMake CTest — **1 223/1 223**; focused gate — **2:42.664**, VS2013 **40.087 s**, VS2026 **24.737 s**, manifest/license **97.700 s**. Полный HTML5/html5lib и UA stylesheet не объявляются завершёнными.
  - [in progress] **4.6.2. Forms и media/resource behavior.** HTML5 initial form state/validation, media element metadata/loading state, resource graph и playback integration в UI scope без смешивания с будущим dav1d stage. Canvas, navigation и fragment parsing получают отдельные executable statuses.
    - [done] **4.6.2.1. Initial form data set.** C99 `athena_html50_form_encode` поверх semantic image/runtime config/caller output: binary `form=` owner, disabled fieldset/first legend, W3C datalist exclusion, initial choices/options, empty file, dirname, hidden `_charset_`, UTF-8 и exact GET/POST urlencoding. Case `001170_html50_forms`: C99/C++11/C++20/disabled, deterministic package **13 440 / `0x54EDCF7C`**, **20 fields**, canonical DOM и пять реальных Brave GET submissions. Полный VS2026 CTest — **1 228/1 228**, manifest — **1 170 cases / 2 238 mappings**. Focused VS2013 — **118.228 s**, VS2026 — **88.641 s**, manifest — **96.724 s**. Полный forms/constraint-validation/rendering PASS не присваивать.
    - [in progress] **4.6.2.2. Input sanitization и constraint validation.** Все HTML5 date/time/number/range/color grammar, min/max/step, required, type/pattern/length validity flags, barred controls и browser differential evidence.
      - [done] **4.6.2.2.1. Advanced value sanitization.** Итеративные date/time grammar, number validation, color normalization и exact scaled-decimal range; legacy `datetime` и HTML5.1 month/week/local используют HTML5.0 text fallback. Case `001171_html50_input_values`: **41 fields**, **33 exact Chromium matches**, **8 documented deltas**, C99/C++11/C++20, deterministic **9 856 / `0xE10D068E`**, 64-byte normalization, до 9 fractional digits и explicit intermediate overflow. Полный CTest — **1 232/1 232**; focused gate — **5:13.896**, VS2013 **129.111 s**, VS2026 **89.191 s**, manifest **95.439 s**.
      - [done] **4.6.2.2.2. Constraint validation.** `ATHENA_HTML50_FORM_VALIDITY_*` bit flags, required/valueMissing, type/pattern/length, min/max/step, barred/disabled states и form-level bounded invalid-control iteration с Brave differential.
        - [done] **4.6.2.2.2.1. Basic constraints и form validation.** C99 control state/form validation, required/radio/select/textarea, readonly/hidden/disabled/datalist, email/URL, number/date/time и initial dirty-length. Case `001172_html50_constraints`: **38 states**, **16 invalid IDs**, tree-order filtering, size query/capacity OOM и C99/C++11/C++20/disabled. Package **11 200 / `0xA208CAD4`**. `datalist` сохраняет `valueMissing` при `willValidate=false` без включения в invalid list. Полный CTest — **1 237/1 237**; focused gate — **5:46.515**, VS2013 **145.159 s**, VS2026 **101.501 s**, manifest **99.528 s**.
        - [done] **4.6.2.2.2.2. Extended constraint grammar.** Pattern использует bounded Thompson NFA без recursion/backtracking: максимум 64 states/ranges/terms/fragments, groups/alternation/quantifiers/escapes/Unicode и multiple email. Case `001173_html50_pattern`: **39 states**, **15 invalid IDs**, **4 unsupported constructs**, **0 Chromium/DOM differences**, C99/C++11/C++20/disabled и deterministic **9 664 / `0x33D0DBBF`**. Dirty value/checkedness, custom validity и mutable length constraints перенесены в 4.10; month/week/datetime-local — в 4.7. Полный CTest — **1 242/1 242**; focused gate — **6:43.903**, VS2013 **170.664 s**, VS2026 **122.229 s**, manifest **110.842 s**.
    - [done] **4.6.2.3. Activated forms и control rendering.** Submitter/image coordinates, mutable state boundary, non-UTF-8 encodings, plugin/keygen statuses и actual control layout/paint/browser comparisons.
      - [done] **4.6.2.3.1. Activated submission и encodings.** Versioned C99 descriptor, submit/button/image fields и coordinates, formaction/formmethod overrides, UTF-8/windows-1252 percent encoding и real Brave GET/POST differentials без изменения прежнего ABI. Case `001174_html50_activated_forms`: **9 submissions**, **10 request records**, **0 differences**, deterministic **8 064 / `0xB94A7F5C`**, C99/C++11/C++20/disabled. Полный CTest — **1 247/1 247**; focused gate — **5:57.279**, VS2013 **143.097 s**, VS2026 **117.496 s**, manifest **96.565 s**.
      - [done] **4.6.2.3.2. Mutable state boundary и unsupported statuses.** Sorted caller-owned snapshots без DOM mutation, binary lookup, value/checked/selected overrides, plugin/keygen statuses и generation-safe ownership. Case `001175_html50_form_snapshots`: **3 submissions**, **4 request records**, **0 differences**, deterministic **6 272 / `0xBCF341D7`**, C99/C++11/C++20/disabled. Полный CTest — **1 252/1 252**; focused gate — **8:44.704**, VS2013 **325.208 s**, VS2026 **105.193 s**, manifest **94.140 s**.
      - [done] **4.6.2.3.3. Actual control layout/paint.** Optional feature 43 и `athena_html50_controls_open`: text/password, choices, select/textarea, buttons/image, absolute geometry и linear glyphs/batches. Case `001176_html50_controls`: **11 DOMRect/state records**, **0 differences**, **19 commands**, **13 draw calls**, RGBA **`0xED077C05`**, package **7 360 / `0x6605AB34`**. C99/C++11/C++20/disabled/D3D11/deterministic bake, полный CTest **1 258/1 258**, focused gate **10:30.144**, полная matrix **11:43.450**.
    - [done] **4.6.2.4. Media/resource behavior.** Optional feature 44 и 16-byte versioned sessions, ordered SOURCE/direct-src selection, embedded/external-baked/runtime reads, declared bounds, cancellation, dependency graph и caller I/O. Case `001177_html50_media`: **4 matching Brave URLs**, **1 documented missing-resource delta**, **0 unexpected differences**, deterministic **3 456 / `0xA7E58B95`**, C99/C++11/C++20/disabled/deterministic bake. Полный CTest **1 263/1 263**, focused gate **5:50.549**, Clang Debug и ASan+UBSan **1 262/1 262** каждый. Playback/decode остаются на отдельном dav1d этапе.
  - [done] **4.6.3. Extended tokenization corpus.** Применимые html5lib/WPT tokenizer/tree cases, expanded adoption agency, fragment parsing и browser comparisons с фактическими environment/tolerances. Первый срез — html5lib `test1.test`/`test2.test` из `c5495c539ca8a79c3c5107f5f14010bcff9a35d5`, далее WPT `adoption01.dat`/`adoption02.dat` и fragment resources из `4ad746aa56904f76f7ae069c404c66de1e30564d`.
    - [done] **4.6.3.1. Upstream tokenizer differential.** Offline `--html5-tokenize --stdin` использует тот же `html5_next`: Data/Script states, comments, DOCTYPE public/system/correctness, tags/attributes, PI, named/numeric references и coalescing. Case `001178_html50_tokenizer`: **114 exact comparisons**, **0 differences**, **1 explicit literal-NUL limitation**, прежние HTML5 package/RGBA goldens неизменны. C99 ABI/binary format не изменены; `ATHENA_HTML50_ENABLED=0` возвращает `NOT_COMPILED`. Полный CTest **1 264/1 264**, focused gate **2:24.930**, Clang Debug/ASan **1 263/1 263** каждый.
    - [done] **4.6.3.2. Expanded adoption agency.** WPT `adoption01.dat`/`adoption02.dat`, active formatting clones, linear DOM rebalancing и canonical Brave DOM differentials.
      - [done] **4.6.3.2.1. Basic adoption slice.** Exact-node close, no-furthest close, furthest-block tracking, clone chains, bookmarks, inner-loop removal после третьей итерации и subsequent text placement. Case `001179_html50_adoption`: **13 supported comparisons**, **0 differences**, **7 pending**, **2 excluded**; full corpus остаётся `IMPLEMENTING`.
      - [done] **4.6.3.2.2. Advanced nesting, foster and nobr.** Deep special-block layering, foster parenting, repeated paragraphs, address/style и marquee recovery. Реализованы outer loop 8, Noah's Ark clause, scoped closing, duplicate `a`/`nobr`, active markers и общий preorder foster/adoption path. Case расширен до **20 supported comparisons / 0 DOM differences / 0 pending / 2 excluded** с проверкой physical preorder, links и subtree ranges. SVG/foreign content и fragments остаются отдельными этапами.
    - [done] **4.6.3.3. Fragment parsing и extended tree cases.** Offline `--html5-fragment html|body|div|table`, synthetic context removal и iterative index remapping. Case `001180_html50_fragments`: **19 supported comparisons / 0 DOM differences**, physical preorder/subtree checks, `adoption01#18`; остальные **63 insertion-mode cases** явно `IMPLEMENTING` для расширенного corpus 4.11. C99 ABI/binary format не изменены.
- [done] **4.7. HTML 5.1.** Default-on `ATHENA_HTML51_ENABLED`, optional feature 45/profile 8 и независимый runtime switch. Month/week/datetime-local sanitization, legacy datetime fallback, bounded scalar min/max/default/fractional/any steps и invalid boundary fallbacks. Case `001181_html51_temporal`: **38 exact Brave values/validity/GET comparisons**, **12 invalid controls**, compile-disabled library, deterministic/reordered/CRLF bake. Полный VS2026 CTest — **1 270/1 270**; full HTML5.1 не объявляется.
- [done] **4.8. HTML 5.2.** Default-on `ATHENA_HTML52_ENABLED`, optional feature 46/profile 9 и независимый runtime switch. `dialog` open→block/closed→display:none, removed `keygen` исключён из associated controls и form encoding. Case `001182_html52_delta`: canonical DOM **0 differences**, exact Brave dialog display/rects и `visible=present` GET, Athena open/closed layout text, compile-disabled и deterministic bake. Полный VS2026 CTest — **1 274/1 274**; full HTML5.2 не объявляется.
- [done] **4.9. HTML 5.3.** W3C Working Draft 4 October 2018. Default-on `ATHENA_HTML53_ENABLED`, opt-in `html53-delta`/feature 47/profile 10 и независимый runtime switch. Removed object/applet исключены из form data; international email validity с non-ASCII local rejection и bounded stack IDNA/punycode domain conversion. Case `001183_html53_delta`: **11 exact values/validity/GET**, **9 invalid**, canonical DOM **0 differences**, compile-disabled/deterministic bake и byte-identical legacy packages. Полный VS2026 CTest — **1 278/1 278**; full HTML5.3 не объявляется.
- [done] **4.10. DOM mutations.** Default-on `ATHENA_DOM_MUTATIONS_ENABLED`, feature 48 и независимые runtime switches. Caller-owned linear visible/detached arena, generation-safe handles, bounded reserve с explicit budget, dirty ranges и synchronous events. Mutable values/checkedness/selectedness, custom validity, user-edit length constraints, live `form=` и dynamic tables. Case `001184_dom_mutations`: **11 Brave records**, exact CRLF GET, C99/compile-disabled/no-reallocation/C++20 bake, preorder/external-owner regressions. Полный VS2026 CTest — **1 283/1 283**; Clang Debug и ASan+UBSan — **1 282/1 282** каждый. Полный DOM, JavaScript events и dynamic CSS/layout не объявляются.
- [in progress] **4.11. Test corpora.** html5lib tests, applicable WPT и spec goldens без скрытых skips.
  - [done] **4.11.1. Select/frameset fragment insertion modes.** `001180_html50_fragments` расширен cases `tests_innerHTML_1#75–78/#80`: `input` suppression в `select`, existing raw-text/context-end behavior и frameset frame. **24 supported / 0 differences / 58 pending**, binary format не изменён. Полный VS2026 CTest — **1 283/1 283**, Clang Debug и ASan+UBSan — **1 282/1 282** каждый.
  - [done] **4.11.2. Caption fragment insertion mode.** Cases `#20–35`: bounded table-structure suppression в caption, сохранение nested table и inline spans. **40 supported / 0 differences / 42 pending**, binary format не изменён. Полный VS2026 CTest — **1 283/1 283**, Clang Debug и ASan+UBSan — **1 282/1 282** каждый. Colgroup перенесён в 4.11.3.
  - [done] **4.11.3. Colgroup/table-body/row/cell fragment insertion modes.** Cases `#36–74`: synthetic table context, scoped close, nested real table и foster/implicit rows. **79 supported / 0 differences / 3 pending** (`html#8/#79` comments, `html#81` empty document), binary format не изменён. Полный VS2026 CTest — **1 283/1 283**, Clang Debug и ASan+UBSan — **1 282/1 282** каждый. Evidence writers изолированы по platform/PID.
  - [done] **4.11.4. Empty HTML fragment.** `html#81`: implied `head/body` через existing bounded ensure helpers и корректная обработка empty `#data` в corpus reader. **80 supported / 0 differences / 2 pending**, binary format не изменён. Полный VS2026 CTest — **1 283/1 283**, Clang Debug и ASan+UBSan — **1 282/1 282** каждый.
  - [done] **4.11.5. Frameset-root fragment.** `html#8`: `head + frameset` вместо implied body, `span`/non-whitespace suppression. **81 supported / 0 differences / 1 pending** (`html#79` comment), binary format не изменён. Полный VS2026 CTest — **1 283/1 283**, Clang Debug и ASan+UBSan — **1 282/1 282** каждый. Adoption evidence writers изолированы по platform/PID.
  - [done] **4.11.6. Versioned comment nodes.** Feature 49 и DOM section v2 только для `html5-comments`; raw after-body comment, runtime/compile switches и `athena_semantic_open_config`. `001185_html50_comments`: C99, compile-disabled, deterministic bake и exact Brave DOM. Fragment corpus — **82 supported / 0 pending / 1 excluded**. Полный VS2026 CTest — **1 287/1 287**, Clang Debug и ASan+UBSan — **1 286/1 286** каждый.
  - [done] **4.11.7. Extended html5lib tree-construction corpus.** `001186_html50_tree`: pinned WPT `tests1.dat`, **112 inputs = 51 supported / 41 pending / 20 excluded**. Differential runner проверяет exact DOM, canonical attributes, physical preorder и повторный deterministic bake; manifest guards успешны. Полный VS2026 CTest — **1 288/1 288**. Полный HTML5 tree-construction PASS не объявляется.
  - [done] **4.11.8. EOF document structure и image alias.** Full-document HTML5 получает implied `head/body` при EOF; premature `</body>`/`</html>` до body игнорируются, completed documents не получают второй root. `image` канонизируется в `img`. `001186` — **64 supported / 28 pending / 20 excluded**, два exact Brave DOM fixtures; прежние HTML5 package regressions — **5/5**, полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.9. Processing boundary, after-head recovery и frameset root.** `<?` на EOF обрабатывается как processing token; after-head metadata использует existing head, `</p>` в head игнорируется; full-document frameset не получает implied body. `001186` — **68 supported / 24 pending / 20 excluded**, три exact Brave fixtures, HTML5/tokenizer/fragment regressions — **8/8**, полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.10. Heading/list scopes, inline end-tags и frame void.** Heading autoclose, scoped list-item closing, inline special-node barriers и frame void реализованы через bounded lookup/stack. `001186` — **74 supported / 18 pending / 20 excluded**, четыре exact Brave fixtures, прежние HTML5/tokenizer/fragment regressions — **8/8**. Browser metadata hashes используют canonical LF и проверены на CRLF/LF; полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.11. Table colgroup recovery и after-body end tags.** Enclosing table используется для cell/section transitions, implied colgroup и existing body восстанавливаются через bounded links; stray `</br>` использует foster path, premature `</html>` помещает metadata в body. `001186` — **80 supported / 12 pending / 20 excluded**, семь exact Brave fixtures, regressions — **8/8**, полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.12. Nested select recovery.** Nested select закрывает текущий select без создания узла; active formatting восстанавливается перед option/optgroup, `optgroup`/`option` исключены из normative special-list. `001186` — **82 supported / 10 pending / 20 excluded**, восемь exact Brave fixtures, regressions — **8/8**, полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.13. Table active-formatting markers.** `</table>` очищает active formatting до последнего marker только при последующих active entries; fostered-marquee behavior сохранён. `001186` — **83 supported / 9 pending / 20 excluded**, девять exact Brave fixtures, regressions — **8/8**, полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.14. Extended nested adoption.** `equal_literal(..., true)` выполняет ASCII fold обоих operands, `html5_named` case-insensitive. Uppercase DIV/I/P `tests1#71–76` совпадают, **89 supported / 3 pending / 20 excluded**, десять exact Brave fixtures, regressions — **8/8**, полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.15. Scoped block closing и table-owned markers.** Block end tags используют scoped close; cell marker связан с owning table и remapped при foster/adoption moves. `001186` — **91 supported / 1 pending / 20 excluded** (`#31` отдельно), двенадцать exact Brave fixtures, regressions — **8/8**, полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.16. Nested table anchors with trailing formatting.** Fostered duplicate anchor удаляется из open stack после owning table close, но остаётся в active list для reconstruction; ordinary trailing text `#79` сохранён. `001186` — **92 supported / 0 pending / 20 excluded**, тринадцать exact Brave fixtures, regressions — **8/8**, полный VS2026 CTest — **1 288/1 288**.
  - [done] **4.11.17. Full-document comments и DOCTYPE representation.** Feature 50 и DOM v3: simple DOCTYPE, PI targets/data, before/after-body comments и implied document structure. Все **112/112 tests1 inputs** и **14 Brave fixtures** совпадают. `001187` проверяет C99, runtime switches и compile-disabled variant; новые targets — **4/4**, regressions — **8/8**. Полная native/WSL matrix успешна: **1 292/1 292** и **1 291/1 291** per configuration. Старые packages и C99 ABI сохранены.
  - [done] **4.11.18. Additional upstream tree corpora.** `tests2.dat` добавлен: **175 inputs = 157 supported / 18 pending / 0 excluded**. Все 112 inputs `tests1.dat` остаются exact. Inventory, source hashes и deterministic bake проверены; полный HTML5 не объявляется. Focused gate — **3:15.718**; полный VS2026 CTest — **1 292/1 292**, **24.80 s**. Manifests — **1 187 cases / 2 292 mappings**, evidence `--check` — **0 changed**.
  - [done] **4.11.19. Frameset, after-body и malformed recovery.** Все 18 `tests2` cases реализованы через bounded flags/stack/relocation: frameset suppression, existing html/body restoration, root attributes, doctype dedup, scoped list closing, raw-end delimiters, fostered plaintext и malformed nodes. **175/175 exact comparisons**, **0 pending/excluded**, **21 Brave DOM fixtures / 0 differences**. Двенадцать semantic goldens обновлены для trailing whitespace без изменения non-whitespace DOM. Полный VS2026 CTest — **1 292/1 292**, **17.68 s**; focused gate — **2:38.759**, manifests — **1 187 cases / 2 292 mappings**.
  - [done] **4.11.20. Additional WPT tree corpus `tests3.dat`.** Добавлены pinned **24 inputs**: **199/199 exact comparisons / 0 pending/excluded**, прежние 175 сохранены. Исправлены after-head restored metadata и physical preorder, numeric leading LF и quirks-mode `p/table`. Три новых Brave fixture подтверждают behavior; всего **24 Brave DOM documents / 0 differences**. Regressions — **4/4**, focused gate — **2:37.313**, полный VS2026 CTest — **1 292/1 292**, **17.96 s**. Manifests — **1 187 cases / 2 292 mappings**, evidence — **0 changed**.
  - [pending] **4.11.21. Fragment corpus `tests4.dat`.** Добавить **9 inputs** в `001180_html50_fragments`: div/textarea/style/plaintext/html/head/title/script contexts, direct text, raw-text tokenization и comment text. Pinned **1 308 bytes**, SHA-256 `792f9bb43b2b233a43b126d456550d17beb533ce0af4a4d24e34f09a68fd44e5`. Не смешивать fragment records с 199 full-document inputs.

## Этап 5 — CSS по профилям и манифесту

Каждое property/behavior проходит parser → cascade → bake → layout → paint → Chromium/spec comparison. Для каждого модуля сначала фиксируются exact spec revision и feature IDs.

- [pending] **5.1. CSS1.** Все properties, selectors, cascade, inheritance, units и legacy behavior.
- [pending] **5.2. CSS2.0.** Полный profile и отличия от CSS2.1.
- [pending] **5.3. CSS2.1.** Box model, positioning, floats, tables, generated content и полный W3C suite.
- [pending] **5.4. CSS Syntax/Values/Naming.** Tokenization, grammar, units, custom identifiers и error recovery.
- [pending] **5.5. Cascade/Selectors/Conditional.** Origin, specificity, important, matching, media/supports и invalidation.
- [pending] **5.6. Color/Backgrounds/Borders.** Color spaces профиля, images, gradients, corners и shadows.
- [pending] **5.7. Fonts/Text/Text Decor.** Font selection, shaping inputs, spacing, line breaking и decorations.
- [pending] **5.8. Box/Display/Inline/Positioning/Overflow.** Layout algorithms и fragmentation в выбранном UI scope.
- [pending] **5.9. Tables/Lists/Counters/Content.** Все display types и generated behavior.
- [pending] **5.10. Writing Modes/Ruby/Logical properties.** Direction, vertical modes и complex scripts.
- [pending] **5.11. Flexbox.** Main/cross sizing, wrapping, alignment и min/max constraints.
- [pending] **5.12. Grid.** Tracks, placement, spanning, alignment и intrinsic sizing.
- [pending] **5.13. Transforms/Animations/Transitions.** 2D transforms, timing, interpolation и dirty paint paths.
- [pending] **5.14. Media Queries и остальные Level 3 modules.** Реализовать инвентарь из standards manifest без неучтённых модулей.
- [pending] **5.15. Render snapshot variants.** Viewport/DPR/media/font profiles и compact state deltas.

## Этап 6 — RML/RCSS

- [pending] **6.1. RML.** Documents, templates, includes, controls и events.
- [pending] **6.2. RCSS.** Отличия от CSS2/CSS3 и property index.
- [pending] **6.3. Decorators/font effects.** Images, ninepatch, gradients, shader hooks, outline/glow/shadow/blur.
- [pending] **6.4. RmlUi conformance.** Сравнение behavior с pinned RmlUi и отдельные README cases.

## Этап 7 — Текст и атласы

- [pending] **7.1. Embedded text shaping без HarfBuzz.** Реализовать собственный bounded OpenType shaper: cmap, script/item boundaries, GSUB/GPOS, mark positioning, glyph runs и callback boundary для user font rasterizers. Использовать versioned compact tables, stack/arena scratch и lookup без unbounded caches; HarfBuzz не подключать. Сверить результаты с pinned font/spec/Chromium fixtures, включая complex scripts и malformed fonts.
- [pending] **7.2. Unicode behavior.** UTF-8, BiDi, line breaking, combining marks и malformed input.
- [pending] **7.3. FreeType.** User-provided backend, rasterization и bounded glyph atlases.
- [pending] **7.4. Slug.** Offline curve/band generation, GPU shaders и FreeType-independent path.
- [pending] **7.5. smol-atlas.** Allocator-compatible adaptation, removal/reuse и pressure tests.
- [pending] **7.6. Text rendering comparisons.** Fixed fonts, Chromium screenshots и backend parity.

## Этап 8 — SVG и GPU Lottie

- [pending] **8.1. SVG core.** Paths, shapes, transforms, use/symbol и external references.
- [pending] **8.2. SVG painting.** Gradients, patterns, markers, clipping, masking и text.
- [pending] **8.3. SVG filters/animation.** Offscreen passes и declarative animation.
- [pending] **8.4. SVG tests.** SVG 1.1/2 W3C/WPT suites и Chromium comparison.
- [pending] **8.5. Lottie schema/runtime.** Layers, keyframes, shapes, masks/mattes, gradients и feature manifest.
- [pending] **8.6. GPU vector path.** No per-frame CPU tessellation; shaders для всех поддерживаемых API families.
- [pending] **8.7. Lottie expressions.** Baked values и user callbacks без обязательного JS.
- [pending] **8.8. Lottie comparisons.** Fixed-time frames против pinned `lottie-web`.

## Этап 9 — Render backends и threading

Для каждого backend: precompiled shaders, real pipeline creation, direct/offscreen targets, batching, GPU resource lifetime, screenshots и README.

- [pending] **9.0. External GAPI integration config.** Versioned/size-tagged C99 backend descriptors и ownership/capability bit flags для import existing device/context/queues/command objects/swapchain/render targets/fences либо Athena-owned creation. Охватить D3D9/10/11/12, Vulkan, NRI, BGFX, Sokol, GL2/3, wgpu, Metal/MoltenVK; форматы/color space/frame count/queue sync/callbacks явны. Borrowed handles не освобождаются, caller objects не пересоздаются. Проверить foreign engine integration, отсутствие лишних device/queue, direct/offscreen output, destruction order и incompatible descriptor errors.
- [pending] **9.1. D3D11 reference backend.** Базовый offscreen WARP path и CPU parity реализованы в 3.3; полный backend включает direct-target интеграции, mapped allocations/streaming, atlases, extended pipelines и threading tests.
- [pending] **9.2. D3D9 и D3D10.** Shader models, atlas-page batching и capability fallbacks.
- [pending] **9.3. D3D12.** Heaps, command lists, fences и parallel recording.
- [pending] **9.4. Vulkan 1.0.** Обязательный baseline без extensions: render passes/subpasses, core pipeline barriers, descriptor/offset rendering, query pools, frames in flight и command tasks. Для tile-based mobile GPU использовать core transient/lazily allocated attachments, clear/dont-care, subpass locality и минимизацию memory traffic. Buffer device address/synchronization2 оформить optional capability variants; проверить NVIDIA/AMD/Intel и доступные mobile/tile reference environments, direct/offscreen parity и Vulkan validation.
- [pending] **9.5. NRI.** Native wrappers, explicit barriers и backend parity.
- [pending] **9.6. BGFX.** Supported upstream compiler matrix и shader variants.
- [pending] **9.7. Sokol.** `sokol-shdc` variants и capability-dependent profiling.
- [pending] **9.8. Stress application.** Simulation/render threads, UI tasks, multiple sessions и TSan coverage.
- [pending] **9.9. Profiling.** Async CPU/GPU events, in-app overlay и Tracy adapters без blocking GPU reads.
- [pending] **9.10. OpenGL 2 compatibility.** Generated [glad](https://github.com/dav1dde/glad) compatibility profile без extensions, embedded loader/code внутри `athena.h`, user-supplied GL loader и явный `ATHENA_OPENGL_EXTERNAL_GLAD` adapter для пользовательского glad. Проверить context creation, direct/offscreen targets и shader byte arrays.
- [pending] **9.11. OpenGL 3 compatibility.** Отдельный generated glad 3.x compatibility profile, тот же unified frame packet и external-loader/external-glad contracts; core profile не подменяет требуемый compatibility mode.
- [pending] **9.12. wgpu backend.** Version-pinned wgpu-native adapter, surfaces/offscreen textures, frames in flight, async queue/fence ownership и platform CI; compile/runtime feature flags и C99 boundary без C++ types.
- [pending] **9.13. GPU streaming.** Bounded atlas/page residency, prioritized visible/prefetch sets, staging ring и chunked uploads. CPU/GPU budgets раздельны.
  - Reuse slots без realloc; adaptive mode из 1.7 ограничивает capacity и направляет oversized/transient resources в streaming path.
  - Eviction/reuse только после GPU fence; no synchronous waits в обычном frame loop, no reuse in-flight bytes, backpressure при заполненном staging ring.
  - Проверить large textures/atlases, frame latency, fragmentation, partial uploads, cancellation, memory ceiling и отсутствие steady-state growth на всех applicable backends.
- [pending] **9.14. Mapped heaps и offset allocations.** `athena_gpu_allocation_t` с offset/size, CPU pointer, 64-bit GPU address и generation. Один mapped vertex/index/args region на draw packet через `offset_allocator`, adaptive budget и fence ownership; no steady-state reallocations или staging copies на поддерживаемых API.
- [pending] **9.15. Typed shader/root-args ABI.** Shared C++/Slang structs с 64-bit pointers и 32-bit offset variants, arrays/nested structs/pointer arithmetic и vertex/index fetch без vertex layout где поддерживается. Root args содержат pointers/indices/constants, минимальные API root signatures и pipeline keys только shader/blend/formats/depth.
- [pending] **9.16. Bindless resources и fallbacks.** Application-owned descriptor/atlas/sampler indices как material data, без per-material descriptor rebuild. D3D12 VA и Vulkan buffer device address по capability; D3D11/older GL/BGFX/Sokol/wgpu — documented offsets, atlases, lookups и native objects только внутри adapters.
- [pending] **9.17. Work-based global barriers.** Stage/access bit flags для producing/consuming work без public resource lists. D3D12 enhanced/global barriers, optional Vulkan synchronization2 и Vulkan 1.0 core fallback, persistent GENERAL offscreen images и явный presentation-only boundary. Проверить capability fallbacks, batching, invariants и real pipelines.
- [pending] **9.18. Apple и mobile backends.** Metal для macOS/iOS/iPadOS, MoltenVK adapter поверх Vulkan profile и Legacy OpenGL compatibility для применимых Apple OS versions. Versioned platform surfaces, external device/queue ownership, precompiled shader libraries, offscreen/direct targets и tile-memory policy. Проверить real/simulator UI input, resize/DPR/orientation, screenshots/reference parity и platform CI/hardware matrix.
- [pending] **9.19. Extensible image codecs.** C99 registration формата по имени с bounded interned numeric ID и decode/upload callbacks; package хранит ID/provenance/resource mode, не function pointers. Caller предоставляет memory/scratch/output lifetime и может зарегистрировать KTX/KTX2 или произвольный codec без изменения Athena. Добавить bounded embedded PNG/JPEG/BMP и другие основные profile adapters с permissive license, attribution/source URL, allocation hooks и external-include override. Проверить malformed/truncated files, dimensions/overflow, color/alpha, atlas/upload, duplicate registration, independent sessions и Brave/reference pixels.
- [pending] **9.20. CSS3 GPU stress scenes.** Отдельные нагруженные fixtures для animated transforms, opacity, blend modes, large blur/filter chains, clipping/masking, offscreen surfaces и hundreds/thousands elements. Precomputed timing/dirty variants, bounded render targets и минимальные passes/draw calls. Снимать CPU/GPU timings и screenshots с pinned Brave/backend parity; не объявлять support свойства до отдельного conformance case.

## Этап 10 — Video и audio

- [pending] **10.1. Dav1d.** AV1 IVF/Annex B, frame queue, play/pause/seek и timestamps.
- [pending] **10.2. GPU video.** YUV upload/conversion и video texture commands.
- [pending] **10.3. Miniaudio.** WAV/FLAC/MP3, PCM output и bounded audio queues.
- [pending] **10.4. External media API.** Demux, Opus/Vorbis/AAC, FMOD/Wwise и user clocks.
- [pending] **10.5. A/V sync/tests.** Long playback, drift, seek, external resources и deterministic frame checks.

## Этап 11 — Полное acceptance и оптимизация

- [pending] **11.1. Все conformance cases.** PASS/FAIL/N/A отчёты без скрытых exclusions.
- [pending] **11.2. Backend parity.** Систематические screenshot/layout comparisons.
- [pending] **11.3. Memory budgets.** Bytes/node/style/package, peak memory и zero steady-state allocations.
- [pending] **11.4. Load performance.** Два reads, zero parser/DOM/fixup/layout counters для matched snapshot.
- [pending] **11.5. Render performance.** Draw calls, batches, CPU/GPU percentiles и platform-specific baselines.
- [pending] **11.6. Heavy profiler document.** Все load/invalidation/resource/threading scenarios и README.
- [pending] **11.7. Финальная матрица.** VS2013–VS2026, WSL GCC/Clang, hosted CI и self-hosted/hardware jobs.

## Этап 12 — ARCSS, материалы, Slang и scripting (будущий задел)

Требования фиксируются сейчас без объявления реализации. Архитектура обязана расширяться versioned sections/lookups без breaking changes в существующем package/C99 ABI.

- [pending] **12.1. ARCSS и material model.** Ввести `.arcss` (Athena Rendering CSS) и CSS property `athena-rendering: url(...)`, а также последующие custom properties с префиксом `athena-`. Учесть OpenPBR как источник идей material model, но сохранить UI-specific passes: draw/dispatch, rasterizer/blend/depth/scissor, attachments, offscreen targets, compute симуляции и post-processing. Пользователь описывает material/effect без C++ и изменений Athena.
- [pending] **12.2. Versioned render operation IR.** Линейные records для passes, dependencies, draw/dispatch, root/material arguments, resource bindings и work-based barriers. Все links — 16-bit IDs/indices, offsets — 32-bit; никаких serialized pointers или рекурсивных traversals. Внутренние unified GAPI operations переводят IR в native вызовы выбранного backend с lookup tables, batching и явными capabilities/fallbacks.
- [pending] **12.3. Slang offline compiler и variants.** Пользователь пишет shaders только на Slang. Offline compiler с pinned version/flags/content hashes создаёт требуемые native variants для каждого supported GAPI, включая SPIR-V и platform-specific representations. Shader source, diagnostics и blobs сопровождаются provenance; runtime compilation для matched binary snapshot не выполняется.
- [pending] **12.4. Bake/runtime artifact policy.** Пакет может содержать все необходимые shader/pipeline variants или ссылаться на versioned external artifacts по явному resource mode. Policy выбирается пользователем при bake; загрузчик проверяет profile/capabilities/hash и возвращает явный status при отсутствии подходящего variant. Text-source runtime compilation ограничивается независимым feature/runtime switch и bounded caller-owned caches.
- [pending] **12.5. Update scheduling и data/callback IDs.** `.arcss` описывает dirty/event/frame/timed update frequencies, frame phases, CPU data declarations и material arguments. Runtime callback registration принадлежит context/session и использует vectors/lookup tables: имена интернируются при registration/bake, package хранит только numeric IDs. Function pointers, script handles и mutable globals не сериализуются. C++ callbacks и выбранный scripting language получают единый versioned C99 boundary без exceptions/RTTI в ABI.
- [pending] **12.6. Scripting и расширяемость.** Подготовить adapter model для JS и пользовательских script engines: explicit init/shutdown, context-owned VMs, bounded queues/memory, no blocking I/O на render thread, numeric function/material IDs и versioned bytecode/source resources. Реализация конкретного engine выбирается отдельным поздним этапом после conformance core; наличие JS пока не объявляется.
- [pending] **12.7. ARCSS tests.** Отдельная numbered папка и English README для каждого property/pass/material behavior: source/Slang, binary artifacts, capabilities, unsupported variants, callback IDs, scheduling, resource lifetime и CPU/GPU parity. Сравнивать deterministic output с reference backend и native GAPI, без ложных browser/material conformance claims.

## Этап 13 — Unified input и простая интеграция

- [pending] **13.1. Input-independent core.** Versioned C99 normalized event records с kind/state/modifier bit flags, 16-bit key/button/device IDs, float pointer/wheel values и external timestamps. `athena_input_push` или equivalent single ingress принимает keyboard, mouse, touch, pen, gamepad, IME и пользовательские устройства без native window/GLFW/SDL. Runtime callback registration принадлежит context и поддерживает poll/push источники; приложение может вообще отключить input без unused code/dependencies.
- [pending] **13.2. Bounded routing.** Caller-owned event ring, coalescing pointer moves, overflow/backpressure status, deterministic ordering, focus/hover/capture, held-key repeat и text composition. Длинные IME/custom payloads используют bounded string streaming; очередь не растёт. Проверить event storms, focus loss, multiple sessions, timestamps, malformed sequences, callback reentrancy rules и memory ceiling.
- [pending] **13.3. Native и framework adapters.** Независимые compile/runtime flags для Win32, X11, Wayland, Cocoa и последующих mobile platforms; GLFW, SDL2, SDL3 подключаются только пользователем через visible headers и его dependencies. Каждый adapter транслирует events в общий ingress, не владеет чужим window и не создаёт global callbacks. Проверить real window smoke, raw messages, DPI/keyboard layouts, shutdown и отсутствие framework headers в default integration.
- [pending] **13.4. Minimal-integration suite.** Отдельные numbered consumer cases: один header + implementation macro, минимальный init/open/render path, caller package memory, custom input callback, existing engine memory resource, simulation/render/task threads и clean shutdown. C99/C++11/C++20 consumers, no exceptions/RTTI, no STL strings и одинаковый binary output. README показывает кратчайший корректный код и ошибки конфигурации.
- [pending] **13.5. Nontrivial host integration.** Проверить встраивание в engine-like и enterprise-like fixture с собственными allocators, task scheduler, render device, resource I/O, logging, clocks и несколькими Athena contexts. Отдельно проверить restricted/embedded build без desktop APIs, static allocation и явные budgets; console-platform SDK adapters и hardware claims только при наличии соответствующего SDK/device.

## Этап 14 — Embedded DevTools

- [pending] **14.1. Brave DevTools behavior inventory.** Зафиксировать pinned Brave/Chromium version, docking/resize/focus/keyboard behavior, Elements panels и device toolbar через реальные screenshots/interactions. Составить полный panel inventory; первый delivery scope — Elements, Styles, Computed, Layout и device emulation. Console ожидает scripting; остальные панели получают явные statuses/dependencies, а не скрытые omissions.
- [pending] **14.2. Self-hosted DevTools package.** Встроить human-readable source HTML/CSS и precomputed versioned binary package как read-only arrays в `athena.h`; offline generator проверяет reproducibility. DevTools рендерится собственным Athena backend в отдельной session и работает в любом user document/offscreen target. `ATHENA_DEVTOOLS_ENABLED`, runtime enable, Ctrl+Shift+I, open/close/toggle API и bounded per-session UI state независимы.
- [pending] **14.3. Elements и style inspection.** Linear selected-node path, expandable tree, breadcrumbs, DOM attributes, box highlight и поиск через lookup без рекурсии. Styles показывает origins/specificity/inheritance и позволяет включать/выключать declarations; Computed и Layout показывают фактические values/box geometry. Mutations проходят versioned dirty/rebake/update pipeline и не изменяют read-only loaded package.
- [pending] **14.4. Device toolbar.** Responsive/fixed device presets, viewport width/height, zoom/DPR, orientation, touch/pointer emulation и user-defined presets через bounded records. Effective CSS viewport не смешивается с OS DPR/document zoom; выбирается matched snapshot или явный compile/rebake. Проверить media queries, clipping, screenshots и repeated switching на reference devices.
- [pending] **14.5. DevTools conformance.** Для каждого panel/action отдельная numbered папка и English README с Brave reference, screenshots, keyboard/mouse flows, docking/resize, independent document sessions и runtime-disabled behavior. Pixel-diff фиксирует pinned fonts/theme/environment; функциональные assertions проверяют selection/style toggles/computed geometry. Console tests добавляются после script adapter из этапа 12.

## Этап 15 — Dependencies, media и ресурсные adapters

- [pending] **15.1. Dependency policy matrix.** В English docs перечислить bundled/adapted Offset Allocator, Boost.JSON (revision/API/no-allocation adaptation из 1.10), smol-atlas, glad 2/3 и shader blobs; собственные SVG/Lottie/shaping; external FreeType, Slug, GLFW/SDL, GAPI SDK/NRI/BGFX/Sokol/wgpu/script engines. Для dav1d, miniaudio, Tracy и codecs зафиксировать size/lifecycle/compiler review и явный embedded/external выбор. Каждый bundled adapter получает opt-out/external include override, pinned revision, license notice/source URL и allocation hooks.
- [pending] **15.2. Lightweight image embedding.** Интегрировать выбранные permissive basic codecs через context-owned memory без global allocator, включая PNG/JPEG/BMP и documented profile limits. Пользовательская версия подключается до `athena.h` через feature-specific external macro; duplicate symbols и global state исключаются adapter tests. Arbitrary image registration использует 9.19.
- [pending] **15.3. Media dependency adapters.** dav1d/miniaudio/Tracy получают compile/runtime switches, caller context/callback ownership, bounded queues и external-header mode. Embedded variants принимаются только после измерения single-header compile/memory cost; matched binaries ссылаются на versioned resources/artifacts без скрытой runtime dependency.

## Этап 16 — Воспроизводимые benchmarks и конкурентный анализ

- [pending] **16.1. Benchmark harness.** Общие versioned HTML/CSS/RML fixtures и equivalent supported workloads для Athena, RmlUi, webview, saucer, webui и CEF. Зафиксировать source revisions, build flags, browser/runtime versions, fonts/resources, viewport/DPR, OS/hardware/driver, power mode и warmup. Замерять load/bake, steady/dirty frames, navigation/zoom/input, large resources и heavy CSS3 stress.
- [pending] **16.2. CPU/GPU/memory methodology.** Process peak RSS/private bytes и Athena pool high-water раздельно; CPU percentiles/frame phases, real async GPU timestamps, draw calls/passes/batches, cold/warm load и steady-state allocations. Несколько независимых runs, median/P95/P99, variance, raw machine-readable results и in-app timelines. Исключить synchronous readback из измеряемого steady-state path.
- [pending] **16.3. Fair capability matrix.** Учитывать различия browser engine/UI library и supported feature sets без выдачи несопоставимых сценариев за победу. Unsupported/unavailable configurations получают явный N/A с причиной; failures и отрицательные результаты сохраняются. Сравнивать integration calls/code size, binary/package size, dependency footprint и compile time на одинаковых fixtures.
- [pending] **16.4. Публикация результатов.** Генерировать plots/tables из raw results и помещать проверенные сравнения в root English README со ссылками на reproduction commands/provenance. Выводы для embedded/PC/Xbox/PlayStation/Nintendo Switch основываются только на реальных memory/feature/hardware данных; нельзя заранее объявлять Athena быстрее конкурентов. Повторять baseline при изменении hot path и регистрировать regressions в HISTORY.

## Этап 17 — Расширенный acceptance

- [pending] **17.1. Integration evidence.** Все minimal/host/native/framework adapter examples собираются и запускаются в применимой compiler/OS matrix; no-input/no-window/no-reallocation profiles доказывают отсутствие неиспользуемых dependencies и bounded memory.
- [pending] **17.2. DevTools acceptance.** Полный заявленный Elements/device-toolbar scope работает из коробки в reference и native backends, включая Ctrl+Shift+I и browser-matched interactions; console активируется только с реализованным scripting.
- [pending] **17.3. Platform и performance evidence.** Vulkan 1.0/mobile tile paths, Apple adapters и external GAPI ownership проверены на доступных реальных environments; console results явно отделены от desktop simulation. Все benchmark claims в README воспроизводимы по pinned artifacts и не содержат непроверенных сравнений.

## Этап 18 — Cache audit, WASM и GitHub Pages

- [pending] **18.1. Измеряемый cache audit `athena.h`.** Последовательно проверить все секции на data layout, working-set size, pointer chasing, linear/SoA access, lookup cost, stack-vs-cache и code bloat. Для hot paths измерить cache misses и время до/после рефакторинга на pinned fixtures с compiler/sanitizer matrix; сохранить raw results, regression limits и обоснование каждого изменения.
- [pending] **18.2. WASM-сборка и локальная галерея.** Собрать Athena через pinned Emscripten/WASM и reference RGBA8→Canvas без изменения core C99/C++11 ABI. Все tests из ordered manifest получают веб-представление: visual cases используют precomputed versioned packages/variants, остальные показывают исполняемые проверки или явные registry metadata views с фактическим статусом. Left/Right и held-key 350/90 ms повторяют native navigation.
- [pending] **18.3. Athena DevTools через Debug UI.** Добавить в галерею доступную отдельную кнопку/control для Athena DevTools, поскольку Ctrl+Shift+I зарезервирован browser DevTools. Использовать тот же versioned embedded assets и per-session state; проверить Elements/Styles/Computed/Layout, resize и keyboard/mouse interactions в Brave.
- [pending] **18.4. GitHub Pages deployment.** Добавить воспроизводимый `gh-pages` workflow с pinned toolchain, генерацией всех fixtures/packages, проверкой WASM/assets и deployment. После фактической публикации добавить `https://wh1t3lord.github.io/athena/` в English README; до deploy ссылку не объявлять работающей.
- [pending] **18.5. Brave и responsive acceptance.** Открыть фактическую Pages-страницу в Brave, проверить screenshots, console errors, navigation, held repeat, Debug UI и resize. Использовать DPR 1 и отдельный relayout для `320×568`, `360×800`, `375×812`, `390×844`, `414×896`, `768×1024`, `1024×768`, `1280×720`, `1366×768`, `1440×900`, `1920×1080`, `2560×1440`; bitmap scaling не заменяет layout. Сравнить pixels/controls/DevTools с зафиксированными tolerances и сохранить evidence.
