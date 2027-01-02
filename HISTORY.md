# Athena — история выполненной работы

## 2027-01-01 — Этап 5.10.3.2: CSS Logical Level 1 margins, padding and insets

1. **Section 113 и 14-byte longhand records.**
   - `athena_css3_logical_edge_t` содержит preorder node, winning declaration index, signed Q4 length/percentage components, logical property, kind, writing mode, direction, shorthand source и reserved byte. Records отсортированы по node/property и валидируются перед indexed/binary lookup без allocations.
   - Реализованы все **19 properties**: margin longhands и `margin-block`/`margin-inline`, padding longhands и `padding-block`/`padding-inline`, inset longhands и `inset-block`/`inset-inline`/`inset`. Compile/runtime switches feature 109 остаются независимыми; compile-off возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Source shorthand сохраняется в каждом longhand record, поэтому logical shorthand, physical shorthand и longhands участвуют в одном cascade без потери origin/importance/order. Physical `margin-left:20px` побеждает logical declaration, а logical `!important` сохраняет 12px.

2. **LTR/RTL и Writing Modes.**
   - Horizontal LTR/RTL, vertical-lr и vertical-rl преобразуют logical edges в physical top/right/bottom/left после всех declarations. `direction` валидируется по public enum `LTR=1`, `RTL=2`; первоначальный validator ошибочно отклонял RTL и был исправлен вместе с test expectations.
   - Shorthands раскрываются во время bake, включая physical four-value `inset`. Auto, percentages, mixed calc, initial/unset, inheritance и invalid suppression используют общий bounded parser.
   - Q4 lengths, percentages, auto flags и float padding/margin arrays участвуют в синхронном axis swap. Это устранило перепутанные width/height и padding insets: vertical case — **32×56**, vertical-rl RTL — **26×47**.
   - Добавлена Logical1-only flow Y-correction: следующий sibling начинается после фактического transformed block-size, а не horizontal proxy. Прежний Writing Modes X-correction и его packages не меняются; отдельный regression `Writing3 rl` исправлен и снова проходит.

3. **Core package и exact records.**
   - Case `001262_css3_logical_edges`: **9 600 bytes / 32 sections**, FNV-1a `0x3FC28ED1`, **66 records**, zero text runs/glyphs. Horizontal margin/padding geometry — `(4,8,72,38)` с margins `(8,6,12,4)`. Два sequential reads.
   - Все 66 records проверены по значениям, kinds, writing modes, directions и shorthand sources. Auto, percentage, parent/child inheritance и physical/logical cascade проверяются C99 executable, а malformed records возвращают `UNSUPPORTED_FORMAT`.
   - Общий MSVC dispatcher получил отдельную bounded lookup для 19 logical names, устранив compiler nesting limit без static/global variables.

4. **Pixel package, Brave и D3D11.**
   - Отдельный zero-margin block-flow fixture содержит **4 288 bytes / 32 sections**, FNV-1a `0x987CA7E5`, **12 padding records**, 3 commands и zero glyphs. Geometry: horizontal `(0,0,72,38)`, vertical `(0,38,32,56)`, RTL `(0,94,26,47)`. RGBA FNV-1a — `0xD6599D61`.
   - Brave **159.1.101.68**, 640×480/DPR 1, surface capture подтверждает три display/computed/rectangle results и **0 / 307 200 differing pixels**. D3D11 WARP/reference RGBA совпадает байт-в-байт. Threshold — `differing_pixels * 1000 <= total_pixels` (0.1%).
   - Repeated/reversed/CRLF bakes побайтово одинаковы; два negative manifests отклоняются. `tools/logical1_edges_evidence.py` проверяет все records, geometry, deterministic builds и renderer parity.

5. **Previous-stage compatibility и registry.**
   - `001261_css3_logical_size` получил новую пустую optional section 113: теперь **30 sections**, FNV-1a `0xB14F1067`. Dimensions geometry и RGBA `0xBF9617C5` сохранены; evidence/docs обновлены вместе с validator.
   - Все 19 edge properties связаны с executable evidence для `CSS_LOGICAL_1`; четыре inset longhands также связаны с `CSS_POSITION_3`. Registry — **1 099 cases / 180 PASS** без дубликатов, общий manifest — **1 262 cases**, coverage — **2 370 mappings**.
   - Полный VS2026 CTest на итоговом дереве — **1 533/1 533**, **49.00 s**. Manifest validator, feature generator и оба logical evidence checks успешны; `git diff --check` и root artifact check проходят.

6. **Solutions, documentation и следующий этап.**
   - Добавлены C99 binary/layout, compile-disabled, pixel, D3D11 и corpus targets. Offline solutions получили append-only GUID `0245–0248`, **340/340/407/407/407 projects** и **272 native tests**.
   - Добавлены English case README, `docs/css-logical-1.md`, root README и IDE documentation. `AGENTS.md` — **32 652 bytes**, диапазон features/sections 85–109/79–113.
   - Committed VS2026 native verifier завершился `Native solution verification passed: vs26`: solution собран без warnings/errors, все logical-edge executables, conformance **1 262 cases**, stress и profiler успешны.
   - Logical borders, radii, float/clear, text-align, caption-side, complete Logical 1/full WPT и general browser-identical rendering не объявляются. До полной матрицы остаётся **92 пункта**. Следующий этап — **5.10.3.3 Logical borders и remaining properties**.

## 2027-01-01 — Этап 5.10.3.1: CSS Logical Level 1 dimensions

1. **Feature 109 и compact versioned records.**
   - Добавлены default-on `ATHENA_LOGICAL1_ENABLED`, extended feature 109 и independent runtime switch. Compile-off APIs возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`.
   - Section 112 содержит 12-byte `athena_css3_logical_size_t`: preorder node, declaration index, signed Q4 length/percentage components, property, kind, writing mode и reserved byte. Records сортируются по node/property и валидируются перед indexed/binary lookup без allocations.
   - Реализованы `block-size`, `inline-size`, `min-block-size`, `min-inline-size`, `max-block-size`, `max-inline-size`: lengths, percentages, mixed `calc()`, zero percentages, auto/none, inheritance, initial/unset, invalid suppression и min/max clamps. Q4 overflow отклоняется общим checked parser.

2. **Writing Modes и physical cascade.**
   - Horizontal mapping назначает inline size в width, block size — в height. Vertical mapping назначает inline size в physical height, block size — в physical width. Существующие Writing Modes pre/post transforms сохраняют корректные итоговые dimensions и flow positions.
   - Logical declarations заполняют существующие Sizing3 preferred/constraint fields во время bake. Matched binary load выполняет два sequential reads и не делает remapping/layout или hidden cache.
   - Physical/logical priorities сравниваются после всех declarations через origin/importance/specificity/order и declaration indices. Поздний physical `width:80px` побеждает logical `inline-size:48px`, а logical `!important` побеждает поздний normal `width:96px`.
   - Регрессия выявила фактический constraint order `[min-width,max-width,min-height,max-height]`: первый mapping ошибочно помещал `max-inline-size:112px` в `min-height`, давая height=112 вместо 32. Axis/category formula и declaration slots исправлены; vertical transform не требует дополнительного поворота logical dimensions.

3. **Binary package и executable evidence.**
   - Case `001261_css3_logical_size`: **6 016 bytes / 30 sections**, FNV-1a `0xB14F1067`, **26 records / 12 boxes / 4 commands**, zero text runs/glyphs. Reference RGBA FNV-1a — `0xBF9617C5`.
   - Horizontal box — 64×32 at `(0,0)`, min/max — 96×32 at `(0,32)`, logical important — 32×16 at `(0,64)`, inherited parent/child — 72×20 at `(0,80)`, physical cascade — 80×16 at `(0,100)`, vertical — 24×48 at `(0,116)`.
   - `tools/logical1_evidence.py` проверяет все 26 records, declaration links, Q4 kinds, Writing Modes, six exact rectangles, repeated/reversed/CRLF determinism и два negative manifests. Resource input состоит только из HTML/CSS, без font dependencies.

4. **Brave и D3D11 comparison.**
   - Brave **159.1.101.68**, 640×480/DPR 1, surface capture подтверждает пять display/computed/rectangle results и **0 / 307 200 differing pixels** для четырёх цветных dimension boxes. D3D11 WARP/reference RGBA совпадает байт-в-байт. Threshold — `differing_pixels * 1000 <= total_pixels` (0.1%).
   - Fixture сначала содержал inline-baseline различия. Block-based ordering устранил зависимость от descent без изменения browser pixels или скрытия geometry mismatch. Итоговые Athena/Brave coordinates совпадают полностью.

5. **Registry, solutions и documentation.**
   - Все six dimension properties связаны с executable evidence одновременно для `CSS_SIZING_3` и `CSS_LOGICAL_1`. Registry сохраняет **1 099 cases** без дубликатов и теперь содержит **161 PASS**; общий manifest — **1 261 case**, coverage — **2 370 mappings**.
   - Добавлены C99 binary/layout, compile-disabled, pixel, D3D11 и corpus targets. Offline solutions получили append-only GUID `0240–0244`, **336/336/403/403/403 projects** и **268 native tests**. Все five solutions и native runners обновлены.
   - Добавлены English case README, `docs/css-logical-1.md`, root README и IDE documentation. `AGENTS.md` содержит обновлённый диапазон features/sections 85–109/79–112 и имеет размер **32 652 bytes**.
   - Полный VS2026 CTest на итоговом дереве — **1 528/1 528**, **56.40 s**. Manifest validator, feature generator `--check`, logical evidence `--check` и `git diff --check` успешны; root `.obj` отсутствуют.
   - Committed VS2026 native verifier завершился `Native solution verification passed: vs26`: solution собран без warnings/errors, все logical executables, conformance **1 261 case**, stress и profiler успешны.

6. **Scope и следующий пункт.**
   - Этот этап покрывает только six dimension properties. Logical margins, padding, insets, borders/radii, float/clear, text-align, caption-side, complete Logical 1/full WPT и general browser-identical rendering не объявляются.
   - По правилу 100 пунктов полная compiler/sanitizer/hosted matrix не запускалась. До неё остаётся **93 пункта**. Следующий этап — **5.10.3.2 Logical margins, padding и insets**.

## 2027-01-01 — Этап 5.10.2: CSS Ruby Level 1

1. **Feature 108 и versioned 20-byte records.**
   - Добавлены default-on `ATHENA_RUBY1_ENABLED`, extended feature 108 и independent runtime switch. Compile-off APIs возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`.
   - Section 111 содержит 20-byte `athena_css3_ruby_t`: preorder node, шесть optional declaration indices для display/position/merge/align/overhang/span, compact position/merge/align/role/span/overhang fields. Records строго отсортированы; indexed и binary node lookup валидируют stride/version, roles, flags, spans и declaration ranges без allocations.
   - Реализованы `over`, `under`, `alternate`, `inter-character`, `separate`, `merge`, `auto`, четыре `ruby-align` значения, `ruby-overhang: auto/spaces`, `ruby-span: none/attr(name)` и bounded XHTML-compatible `rbspan` fallback.

2. **Нормативный inventory и append-only registry.**
   - В `tests/standards/css.txt` добавлен `CSS_RUBY_1` с pinned `css-ruby-1/Overview.bs` revision `fbcb8f4a4c3f7dbd37fece6253854d61ec59d34a`. Inventory теперь содержит **751 CSS property records / 445 unique properties**; модуль включает display и пять Ruby-specific properties.
   - `tools/generate_feature_registry.py` связывает все шесть properties с `001255_css3_ruby/golden/ruby-v1.json`. Добавлены generated cases `001256–001260`; registry содержит **1 099 cases / 155 PASS**, общий manifest — **1 260 cases**, coverage — **2 370 mappings**.
   - Первая генерация выявила latent collision: registry maximum не учитывал focused IDs. Теперь `assign_cases` сканирует общий `tests/cases` namespace, а validator отклоняет duplicate IDs между focused/generated cases и требует строгое append-only увеличение. Ошибочные неопубликованные directories удалены, существующие IDs и inputs не переиспользованы.

3. **Bounded pairing и layout без рекурсии/heap cache.**
   - Post-layout pass использует stack arrays максимум на **32 parts и 16 columns** на container и linear preorder lookup. Explicit `rb/rt` и implicit raw-text bases обрабатываются одним pipeline; nested-container descendants исключаются из outer pairing.
   - Separate columns получают max(base, annotation) measure; spanning annotation распределяет дополнительную ширину между bases без совмещения их координат. Merged annotations сохраняют source order и один block-axis level; `auto` выбирает separate при достаточной ширине и merge при переполнении.
   - `over/under/alternate` образуют outward stacks без отрицательного Y у первой строки; horizontal inter-character annotations идут после bases и получают минимум base height. Base/annotation boxes покрывают computed columns, а `start/center/space-between/space-around` распределяют content/glyphs внутри них.
   - Исправлены исходные ошибки: контейнеры больше не выстраиваются по одному на строку, merge/span bases не совпадают, merged annotations не получают разные alternate levels, over-аннотации не уходят выше viewport.

4. **Binary packages и deterministic evidence.**
   - Specification package `001255_css3_ruby/golden/ruby-v1.athb`: **39 552 bytes / 28 sections**, FNV-1a `0x2BF7606A`, **43 records / 45 boxes / 31 runs / 51 glyphs / 62 commands / 62 batches**. Loading использует два sequential reads.
   - Implicit-base package `pixel-v1.athb`: **25 856 bytes / 28 sections**, FNV-1a `0xEA5C7113`, 6 boxes, 4 runs, 12 glyphs и 8 commands; RGBA FNV-1a — `0xF0825BC5`.
   - `tools/ruby1_evidence.py` проверяет repeated/reversed/CRLF determinism обоих packages, два negative manifests, roles/declarations, 40 explicit box rectangles, все 51 spec glyph positions и 12 implicit glyph positions. Resource stylesheet `ahem.css` остаётся binary unchanged, а HTML/primary CSS нормализуются к LF.

5. **Brave, rendering и binary compatibility.**
   - Brave **159.1.101.68**, 640×480/DPR 1, surface capture подтверждает четыре computed styles, четыре rectangles и **0 / 307 200 differing pixels** для двух implicit-base containers с over annotations. D3D11 WARP/reference RGBA совпадает байт-в-байт. Threshold — `differing_pixels * 1000 <= total_pixels` (0.1%).
   - Отдельный capability capture документирует Chromium deltas: explicit `rb` вычисляется как `inline`, `under` присутствует в computed style, но физическая аннотация в fixture остаётся сверху, computed `ruby-merge` отсутствует. Эти paths проверяются specification-oriented binary/layout assertions и не выдаются за browser-identical.
   - Найденный zero-height annotation clip устранён только в Ruby profile: solid layers не создают родительский clip, скрывающий аннотацию. Первая общая правка изменила clip IDs в шести прежних corpus suites; она была сужена до Ruby, поэтому Background3/Borders3/Lists3/Content3/TableDisplay/Writing3 packages и goldens сохранены. Все семь соответствующих corpus tests успешны.

6. **Tests, solutions и documentation.**
   - Добавлены C99 binary/layout, compile-disabled, pixel, D3D11 и corpus targets. Offline solutions получили append-only GUID `023B–023F`, **331/331/398/398/398 projects** и **264 native tests**; `ide/vs/vs13/verify.bat` и общий native verifier содержат все четыре Ruby executable tests.
   - Добавлены English case README, `docs/css-ruby-1.md`, root README, IDE docs и `tools/ruby1_evidence.py`. `AGENTS.md` имеет размер **32 652 bytes** и обновлённый диапазон features/sections 85–108/79–111.
   - Полный VS2026 CTest на финальном дереве — **1 523/1 523**, **48.45 s**, включая прежние suites, пять новых registry invocations и Ruby C99/compile-off/pixel/D3D11/corpus.
   - Committed VS2026 native verifier завершился `Native solution verification passed: vs26`: solution собран без warnings/errors, все Ruby executables, conformance **1 260 cases**, stress и profiler успешны.
   - Manifest validator — **1 260 cases**, **2 370 mappings**, registry **1 099 / 155 PASS**, solutions **5/5**, native registration **264**. `git diff --check`, feature generator `--check` и Ruby evidence `--check` успешны; root `.obj` отсутствуют.

7. **Scope и следующий пункт.**
   - Nested Ruby pairing, general line breaking/reflow, vertical-rl inter-character glyph shaping, adjacent-text overhang shaping, complete Ruby 1/full WPT и general browser-identical text rasterization не объявляются.
   - По правилу 100 пунктов полная compiler/sanitizer/hosted matrix не запускалась. До неё остаётся **94 пункта**. Следующий этап — **5.10.3 CSS Logical Properties Level 1**.

## 2027-01-01 — Этап 5.10.1: CSS Writing Modes Level 3

1. **Feature 107 и compact versioned ABI.**
   - Добавлены default-on `ATHENA_WRITING3_ENABLED`, extended feature 107 и independent runtime switch. Compile-off APIs возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`.
   - Section 110 содержит 16-byte `athena_css3_writing_mode_t`: preorder node, четыре optional declaration indices, writing mode, text orientation, combination, glyph orientation, direction и bidi state. Records строго отсортированы и валидируются перед indexed/binary node lookup без allocations.
   - `ATHENA_LAYOUT_TEXT_VERTICAL` и vertical/upright/sideways/combined glyph flags добавлены через append-only bit masks; размеры layout records и старые section IDs не изменились.

2. **Grammar, inheritance и bidi compatibility.**
   - Реализованы `horizontal-tb`, `vertical-rl`, `vertical-lr`, `mixed`, `upright`, `sideways`, `none/all`, SVG legacy `auto/0deg/90deg/0/90`, inherit/initial/unset/priority и invalid-declaration preservation.
   - `direction` и `unicode-bidi` подключены к Writing3; добавлены `bidi-override`, `isolate`, `isolate-override`, `plaintext`. Старый CSS2 binary validator сохраняет прежний `override` limit, а Writing3 принимает расширенный диапазон.
   - Исправлено наследование всех writing fields через parent computed style и их reset в CSS `all`; declaration indices остаются 16-bit.

3. **Linear vertical layout.**
   - Выполняются bounded physical-size swap и один post-layout pass по preorder boxes/texts/glyphs. `vertical-lr` двигает blocks слева направо, `vertical-rl` — справа налево; inline-block origins получают line-flow correction без второго layout engine или скрытого cache.
   - `direction` меняет inline glyph order, но не смещает block backgrounds. Upright получает full-em advance, sideways — horizontal advance, mixed использует bounded ASCII/other rule, combined text занимает одну character-unit position. Font kerning выбирает vertical axis.
   - Regression tests сначала выявили неправильное наследование, pre-swap origin второго vertical root и ошибочное RTL-смещение block background. Все три причины устранены; browser oracle не редактировался.

4. **Package и exact executable evidence.**
   - Case `001254_css3_writing`: **6 336 bytes / 27 sections**, FNV-1a `0xA3A95824`, 13 records, 10 boxes, 6 text runs, 12 glyphs и 12 commands. RGBA — `0xB494C5C5`; два sequential reads.
   - `tools/writing3_evidence.py` проверяет repeated/reversed/CRLF determinism, два negative manifests, sorted records, malformed writing/bidi values, exact codepoints/positions/flags и block geometry.
   - Left root занимает x=0/16/32, right root — x=80/64/48 с 16×32 columns. Combined glyphs совпадают по позиции, RTL glyphs идут bottom-to-top при неподвижном block background.

5. **Brave и D3D11 comparison.**
   - Brave **159.1.101.68** подтверждает 8 display/rectangle/direction results и **0 / 307 200 differing pixels** для шести цветных columns. D3D11 WARP/reference RGBA совпадает байт-в-байт. Threshold — `differing_pixels * 1000 <= total_pixels` (0.1%).
   - Text сделан transparent в pixel fixture: exact glyph positions/flags проверяются отдельно в C99. Full UAX#50, complex font shaping, rotated contours, Level 4 `digits`/sideways writing modes, vertical table/Flex/Ruby layout и browser-identical text rasterization не заявляются.

6. **Solutions, registry и текущие gates.**
   - Добавлены disabled library, C99 binary/glyph, compile-off, pixel и D3D11 targets плюс corpus; offline GUID `0236–023A`, **326/326/393/393/393 projects**, **260 native tests**.
   - Добавлены English case README, `docs/css-writing-3.md`, root README и IDE documentation. `AGENTS.md` — **32 663 bytes** и содержит feature/section диапазон 85–107/79–110, focused-only-VS2026 gate и полный запрет static/global variables; последовательный audit вынесен в pending **1.11**.
   - Все шесть Writing Modes properties получили registry evidence; registry — **150 PASS**, manifests — **1 254 cases**, solutions **5/5**, feature generator/evidence — zero changed files.
   - Полный VS2026 CTest на финальном дереве — **1 513/1 513**, **97.54 s**, включая старый CSS2 suite, Writing3 C99/compile-off/pixel/D3D11 и corpus tests. Последний inline-root guard ограничивает flow correction только inline-level vertical roots; обычные vertical block siblings не получают horizontal correction.
   - Committed VS2026 native verifier на финальном дереве завершился `Native solution verification passed: vs26`, включая все Writing3 executables и applications.
   - Финальный VS2013 `Debug/Release × Win32/x64` gate — **260 unique tests** плюс два shared disabled calls в каждой конфигурации, все успешны. Дальнейшие обычные gates используют только VS2026; VS2013 переходит исключительно в полную matrix после 100 пунктов и перед release. До полной матрицы остаётся **95 пунктов**. Следующий пункт — **5.10.2 CSS Ruby Level 1**.

## 2027-01-01 — Этап 5.9.3: Table display acceptance

1. **Additive Display3/CSS2-table profile.**
   - `css2-table` теперь принимается в CSS3 manifest наряду с CSS2/CSS2.1. Builder активирует тот же bounded table engine по independent feature bit 78; Display3 сохраняет feature 100. Новых feature IDs, record ABI changes или section IDs нет.
   - Shared package загружается двумя sequential reads и использует существующие compile/runtime switches. Оба существующих compile-disabled executables отклоняют его корректно.

2. **Исправление internal column records.**
   - Regression выявил, что legacy conversion сначала проверял zero display и превращал `table-column-group`/`table-column` в `DISPLAY_NONE`, теряя internal kinds 5/6.
   - Table internal kind теперь определяется до generic box suppression. Layout по-прежнему не создаёт column boxes, а Display3 records сохраняют `ATHENA_CSS3_DISPLAY_INTERNAL` и правильные kinds.
   - Все 42 table mappings проверены: table/inline-table используют outer/inner values, а row/header/footer/column groups, rows, cells и captions — internal values.

3. **Cross-profile layout и binary evidence.**
   - `001253_css3_table_display` содержит **49 Display3 records**, **42 CSS2-table records**, 43 boxes, 20 text runs/glyphs, 132 commands и 40 draw calls. Package — **17 600 bytes / 26 sections**, FNV-1a `0x5647CC21`.
   - Шестнадцать sections побайтово совпадают с CSS2 golden: DOM nodes, strings/table, attributes, selector lookup, boxes, text runs, glyphs, profile, commands, batches, clips и table records. Это доказывает shared layout/paint behavior без повторного record-only PASS.
   - `tools/table_display_evidence.py` проверяет repeated/reversed/CRLF determinism, physical preorder, two negative manifests и все mappings.

4. **Fixed-table pixel acceptance.**
   - Отдельный fixture содержит fixed 320px table, caption и header/body/footer groups по две 160px cells. Footer расположен в source перед body, но визуальные rows идут в порядке header/body/footer.
   - Pixel package — **7 360 bytes / 27 sections**, FNV-1a `0xF3FFC525`, 16 boxes, 7 glyphs, 14 commands/draw calls, RGBA `0x7C05B5C5`.
   - Brave **159.1.101.68** подтверждает 14 display values и 8 rectangles; caption/header/body/footer начинаются на y=0/16/32/48. Результат — **0 / 307 200 differing pixels**, D3D11 WARP/reference RGBA совпадает байт-в-байт. Threshold остаётся 0.1%; font raster/browser-identical rendering не заявляются.

5. **Tests, solutions и documentation.**
   - Добавлены cross-profile C99, pixel и D3D11 targets, corpus и два shared compile-disabled test invocations. Offline solutions получили GUID `0233–0235`, **321/321/388/388/388 projects** и **256 unique native tests** плюс два disabled shared calls.
   - Добавлены English case README, `docs/css-table-display.md`, root README, IDE documentation и обновлённый CSS2 table profile contract. `AGENTS.md` — **32 399 bytes**, включает additive `css2-table` и case `001253`.
   - Focused Display3/Table CTest — **10/10**. Полный VS2026 CTest — **1 508/1 508**, **66.30 s**.
   - VS2013 `Debug/Release × Win32/x64` — **256 unique tests** плюс два shared disabled calls в каждой конфигурации; все успешны. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`.
   - Manifest validator — **1 253 cases**, registry **144 PASS**, **2 364 focused mappings**, **2 205 baseline mappings**, solutions **5/5**, native registration **256**. Feature registry и table evidence возвращают zero changed files.
   - Generic table generation for arbitrary elements, contextual internal blockification, full intrinsic column sizing, complete Display3/full WPT/browser-identical rendering не объявляются. По правилу 100 пунктов полная matrix/hosted CI не запускается; после публикации 5.9.3 остаётся **96 пунктов**. Следующий пункт — **5.10 Writing Modes/Ruby/Logical properties**.

## 2027-01-01 — Этап 5.9.2: CSS Content Level 3

1. **Feature 106 и линейное binary representation.**
   - Добавлены default-on `ATHENA_CONTENT3_ENABLED`, extended feature 106 и independent runtime switch. Compile-off C99 APIs возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`.
   - Section 107 содержит 16-byte `athena_css3_named_string_t` с node/declaration/name IDs, UTF-8 offset/size, assignment node и bit flags. Section 108 содержит 16-byte `athena_css3_content_t` с kind/name и 16-bit text/glyph ranges. Section 109 содержит общий bounded UTF-8 pool. Все записи линейны, preorder и не требуют allocations при lookup.
   - C99 APIs предоставляют indexed named-string/content access, latest-assignment lookup и borrowed UTF-8 view. Validation проверяет section versions/strides, declaration/name/node indices, assignment order, scope и pool bounds.

2. **String-set, content() и generated layout.**
   - Реализованы named assignments из literals, `attr()`, counters, `contents`, `content(text|before|after|first-letter)` и `string(name)` с `first`, `last`, `first-except`; `start` в текущем non-paged flow использует first assignment. Expansion depth ограничен 8, UTF-8 pool — 65 535 bytes.
   - Named lookup работает в document preorder, включая последующие sibling elements. Prepass интернирования копирует исходное значение в bounded scratch перед ростом string pool, исключая dangling references при reallocation.
   - `content(marker)`, page-aware start/entry/exit и bookmark properties не заявляются как поддержанные.

3. **Generated ownership и исправление лишней строки.**
   - Каждая видимая `string()`/`content()` operation теперь завершает собственный generated run и получает точные text/glyph ranges. Финальный flush generated value выполняется до обработки следующего DOM text node.
   - Regression показал, что `MetaI` из `#intro::after` ранее оставался в scratch и выводился следующим whitespace node на `y=32`. Теперь оба run принадлежат `#intro` на `y=16`, `#second` расположен на `y=32`, `#output` — на `y=48`; лишняя 16px line устранена.
   - C99 tests проверяют 15 text runs, 92 exact codepoints, семь operation kinds/ranges, четыре block rectangles и отсутствие generated text у whitespace node 11.

4. **Package и deterministic evidence.**
   - `001252_css3_content` содержит English README/case manifest, inputs, два negative manifests, golden package/RGBA и `tools/content3_evidence.py`. Package — **7 808 bytes / 33 sections**, FNV-1a `0xB6F84621`; RGBA — `0xABF5BDC5`.
   - Хранятся три named strings, семь operations, 37 UTF-8 bytes и 92 glyphs. Loading выполняет два sequential reads. Repeated bake, reversed source order и CRLF inputs дают побайтово одинаковый package; invalid profile и duplicate directive отклоняются.
   - Registry mappings для `CSS_CONTENT_3/content` и `CSS_CONTENT_3/string-set` ссылаются на executable `content-v1.json`; `tools/generate_feature_registry.py --check` возвращает zero changed files.

5. **Brave и renderer comparison.**
   - Реальный Brave **159.1.101.68**, 640×480/DPR 1, surface capture подтверждает четыре full-width block backgrounds и **0 / 307 200 differing pixels**. D3D11 WARP/reference RGBA совпадает байт-в-байт. Общий threshold — `differing_pixels * 1000 <= total_pixels` (0.1%).
   - Pixel fixture использует transparent text и проверяет geometry; exact codepoints и generated ownership проверяются отдельно. Font shaping/raster parity и browser-identical rendering не заявляются.
   - В capture зафиксированы две Chromium deltas: `string()` вне page-margin boxes вычисляется как `none`, а `content()` в `content` declaration отклоняется. Поэтому specification behavior доказывается exact binary/glyph tests, а browser raster oracle — block geometry. Первый headless capture без surface вернул прозрачный регион и был заменён штатным surface capture, без редактирования pixels.

6. **Solutions, registry и документация.**
   - Добавлены C99/C++11/disabled/pixel/D3D11 targets и corpus test; offline solutions получили append-only GUID `022E–0232`, **318/318/385/385/385 projects** и **253 native tests**. `ide/vs/vs13/verify.bat` и общий native verifier включают все четыре новых executable tests.
   - Добавлены `docs/css-content-3.md`, root README и IDE documentation. `AGENTS.md` сокращён до **32 388 bytes** и включает новый feature/section диапазон. Полный CSS Content 3, full W3C suite и page-aware generated behavior не объявляются завершёнными.

7. **Проверенные gates.**
   - Полный VS2026 CTest — **1 502/1 502**, **53.68 s**, включая Content3 compile/runtime, exact binary/glyph, pixel, D3D11 и corpus tests.
   - VS2013 `Debug/Release × Win32/x64` — **253 tests** в каждой конфигурации; все успешны, включая Content3 C99/compile-off/pixel и D3D11/reference parity. Лог завершился `VS2013 four-configuration verification passed`.
   - Committed VS2026 native verifier — **253 core tests** и applications; лог завершился `Native solution verification passed: vs26`.
   - Manifest validator — **1 252 cases**, **2 364 focused mappings**, **2 205 baseline mappings**, registry **144 PASS**, solutions **5/5**, native runner registration **253**. `tools/content3_evidence.py --check` и feature registry `--check` успешны.
   - По правилу 100 пунктов полная compiler/sanitizer/hosted matrix не запускается; после публикации 5.9.2 остаётся **97 пунктов**. Следующий пункт — **5.9.3 Table display acceptance**.

## 2027-01-01 — Этап 5.9.1: CSS Lists and Counter Styles Level 3

1. **Feature 105 и compact versioned records.**
   - Добавлены default-on `ATHENA_LISTS3_ENABLED`, extended feature 105 и independent runtime switch. Compile-off APIs возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`.
   - Section 105 содержит 32-byte `athena_css3_counter_style_t` с name/declaration/extends IDs, linear symbol range, affix IDs, signed range, pad/fallback, system, bit flags и 16-bit FNV-1a hash. Section 106 содержит 8-byte `athena_css3_counter_symbol_t` с weight/text ID/reserved. Все indices и offsets остаются 16-bit, representation ограничено 60 codepoints, counter values — signed 16-bit.
   - C99 APIs реализуют predefined/custom indexed/name lookup, symbol lookup, effective affixes и bounded formatting. Predefined registry разделён на 44 base + 15 complex records; lookup ищет hash candidate range и затем выполняет exact-name comparison.

2. **Predefined algorithms и deterministic generator.**
   - Добавлены 59 predefined styles и 206 exact UTF-8 oracle cases: numeric, alphabetic, symbolic, additive, cyclic, fixed, aliases, negative/pad/range/fallback и CJK simplified/traditional/formal variants.
   - `tools/counter_style_data.py` генерирует shared text/symbol/index tables и атомарно заменяет обе generated regions в `athena.h`. Исправлены отсутствующие UTF-8 byte `0xE5`, потерянный range `korean-hanja`, initial suffix `". "` и separation 44 base + 15 complex records. Повторная генерация воспроизводит те же 206 cases без ручного редактирования таблиц.

3. **Custom @counter-style и binary baking.**
   - Offline parser поддерживает `system`, `symbols`, `additive-symbols`, `negative`, `prefix`, `suffix`, `range`, `pad`, `fallback` и `extends`, включая descriptor order independence, CSS escapes и bounded validation. Duplicate names и несовместимые profiles отклоняются.
   - Custom records сортируются по hash/name ID и сериализуются через `semantic_builder` в sections 105/106, включая streaming attach. `counter_semantic_view` создаёт validated temporary package для offline layout, поэтому baked layout и loaded document используют один formatter без второго алгоритма.
   - Исправлено смешивание string namespaces при `extends`: pad/negative/prefix/suffix сохраняют source style переопределения, а representation наследует parent algorithm. Добавлен C99 affix lookup с bounded depth 16.

4. **Counter-set, reversed и generated content.**
   - `counter(name, style)` и `counters()` поддерживают predefined/custom styles и optional style arguments. Операции выполняются в нормативном порядке reset → increment → set со signed 16-bit saturation. Existing 16-byte counter snapshots получили flags `OPERATION_SET`, `REVERSED` и `LIST_ITEM` без изменения stride.
   - HTML `reversed`, signed `start`, `li[value]` и CSS `reversed(list-item)` используют linear DOM sibling counts. `counter-set: list-item` и signed attributes проверены через exact values/flags и glyph sequences.

5. **String/custom list-item markers и UTF-8.**
   - Реализованы string markers без автоматического suffix, custom style markers с effective affixes, predefined fallback decimal и inside/outside positioning. `athena_css1_list_style` layout/paint validation распознаёт Lists3 marker ownership.
   - Исправлен разбор неэкранированного UTF-8 в custom symbols: многобайтовые codepoints больше не превращаются в отдельные glyphs. Bitmap metrics учитывают Q4 advance для full-em test profiles, а legacy CSS1/CSS2.1 positive list ordinals сохранены.

6. **Executable fixtures и negative coverage.**
   - `001251_css3_lists` содержит custom package **3 392 bytes / 30 sections / 22 glyphs**, FNV-1a `0x7AED861C`; list package **7 552 bytes / 30 sections / 10 markers / 50 glyphs**, `0x18DE8015`; geometry package **6 208 bytes / 33 sections / 5 markers / 21 glyphs**, `0x4C502EDA`, RGBA `0x87AC05C5`.
   - `invalid-profile.athbake` и duplicate custom names отклоняются. Repeated bakes, reversed source order и CRLF sources побайтово совпадают. Package loading по-прежнему выполняет два sequential reads; compile/runtime switches проверены независимо.

7. **Brave и backend comparison.**
   - Brave 159.1.101.68 при 640×480/DPR 1 сообщает **0 differing pixels / 307 200** для list-item geometry. Текст сделан прозрачным, поэтому pixel gate проверяет boxes/colors/geometry и не зависит от platform font rasterization. Exact codepoint sequences проверяются отдельно в C tests.
   - D3D11 WARP/reference RGBA совпадает байт-в-байт. Threshold `differing_pixels * 1000 <= total_pixels` (0.1%) зафиксирован; complete font shaping/raster parity не заявляется.

8. **Tests, manifests и generated solutions.**
   - Полный VS2026 CTest — **1 497/1 497**, **50.33 s**. VS2013 four configurations и committed VS2026 native verifier — **249 tests** каждая, все успешны, включая D3D11 parity.
   - Manifests — **1 251 cases**, registry **144 PASS**, generated solutions **313/313/380/380/380**. `tools/lists3_evidence.py --check`, feature registry `--check` и `tools/check_manifests.py` успешны.
   - Добавлены `docs/css-lists-3.md`, case README/case manifest, C99/C++11/disabled/pixel/D3D11 runners, native projects и English documentation ограничений. Multiple ranges, image symbols, `speak-as`, full implicit-counter scope, complete Lists3/full WPT/browser-identical PASS не заявляются. По правилу 100 пунктов полная matrix/hosted CI не запускается; после публикации 5.9.1 остаётся **98 пунктов**. Следующий пункт — **5.9.2 CSS Content Level 3**.

## 2026-12-31 — Cadence полной матрицы: 100 пунктов

- По новому правилу пользователя обычный gate включает только VS2013 и VS2026, applications и manifests. Полная compiler/sanitizer/hosted matrix выполняется после **100 завершённых пунктов `TASKS.md`** и обязательно перед release.
- Отсчёт нового интервала зафиксирован после опубликованного этапа **5.8.6** (`6ad33d12`): сейчас до полной матрицы **100 пунктов**; после публикации **5.8.7** останется **99**. После последующих этапов остаток сообщается явно.

## 2026-12-31 — Этап 5.8.7: CSS Fragmentation Level 3 и acceptance

1. **Feature 104 и compact binary model.**
   - Добавлены default-on `ATHENA_FRAGMENTATION3_ENABLED`, extended feature 104 и independent runtime switch. Compile-off lookup/resolvers возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`; compile-disabled layout loader отклоняет секции 103 и 104.
   - Section 103 содержит **12-byte** records с node/declaration indices, before/after/inside, decoration и inherited orphans/widows. Section 104 содержит **16-byte** inline fragments с 16-bit glyph/line/fragment/page indices, first/last/full-em flags и Q4 line height. Структуры строго сортированы и валидируются перед lookup.
   - C99 APIs предоставляют indexed/node lookup, forced fragmentainer advance, LTR decoration edges и общий fragment border-box resolver. Page parity: page 0 — right/recto, page 1 — left/verso. Ошибки parity, выявленные executable fixtures, исправлены до acceptance.

2. **Cascade и legacy aliases.**
   - Реализованы `break-before`, `break-after`, `break-inside`, `box-decoration-break`, `orphans`, `widows` и `page-break-*` aliases. Aliases используют те же longhand priority slots, сохраняя source order. Поддержаны inherit/initial/unset и invalid-component suppression; orphans/widows ограничены 1–255.
   - Два stack priority lookup расширены со 170 до **174 entries**, что устранило выход за границы для новых property IDs. Вложенный inherit fixture подтверждает ненулевые parent values и reset не наследуемых properties.

3. **Linear inline fragments и line-fit.**
   - Automatic wraps и forced `<br>` переводятся в line-break markers без повторного DOM traversal или рекурсии. Trailing collapsed whitespace исключается из fragment ranges. Main clone/slice ranges — **5/3** и **7/1** glyph records.
   - Cloned trailing decoration участвует в line-fit; continuation получает cloned leading decoration. Это позволило выполнить upstream `box-decoration-break-clone-inline-001` с actual/reference ranges **5/3**.
   - Standard Ahem full-em advance сохраняется как flag в fragment record. Его действие ограничено Fragmentation3 profile, поэтому старые Positioned3 packages и RGBA не изменились.

4. **Paint, validation и bounded pages.**
   - `slice` опускает broken inline-end edge, `clone` повторяет его. Solid background/borders используют существующие RECT pipeline и batching. `source_index` указывает на fragment record, `reserved` различает background и четыре border sides.
   - Общий C99 rect resolver используется и baker, и package validator. Это устранило рассинхронизацию geometry и добавило malformed group rejection, включая повторный LAST внутри группы.
   - Явные additive opt-ins `css1-spacing` и `css2-page` разрешены в CSS3 manifest без изменения старых CSS1/CSS2/CSS2.1 profiles. Paged fixture содержит **6 ranges**, включая **2 blank parity pages**, с limit 16.
   - Добавлены CSS3 `lightgray/lightgrey` для unchanged upstream input. Main — **34 commands / 5 draw calls**, pixel — **9 commands / 4 draw calls**; D3D11 WARP/reference RGBA совпадает побайтово.

5. **Packages и executable evidence.**
   - Main package — **12 096 bytes / 36 sections / 18 computed records / 4 inline fragments**, FNV-1a `0x0EA34A29`. Pixel package — **27 200 bytes / 36 sections / 9 commands / 4 draw calls**, FNV-1a `0x0CDE3CBA`, RGBA `0x1208AB45`.
   - Paged package — **5 952 bytes**, FNV-1a `0x0FB95281`. C99 tests проверяют exact ranges, blank pages, two sequential reads, malformed inputs, runtime/compile switches и rect/edge resolvers.
   - Upstream actual/reference packages — `0xE6991B07` и `0xF18A99A9`, **0 RGBA differences**. Генератор сохраняет WPT HTML byte-identical, извлекает style и разворачивает эквивалентный Ahem shorthand в существующие longhands.

6. **Brave и WPT review.**
   - Brave **159.1.101.68**, 640×480, DPR 1: **0 differing pixels / 307 200**, channel delta 0, **15 computed exact**. Допуск `differing_pixels * 1000 <= total_pixels` соблюдён; bounded widows 255 против Chromium 256 задокументирован отдельно.
   - Сам pinned Brave даёт **800 differing pixels** для upstream actual/reference pair. Это зафиксировано в evidence; upstream pair не используется как browser oracle, а forced-break Ahem fixture даёт независимый zero-diff.
   - Полный inventory — **1 661 files = 1 supported / 1 413 pending / 247 excluded**, tree `f664359f55adc12ae8eabf82146735ada78e68b0`, inventory FNV-1a `0xA26620F3`. Multicol/Flex/Grid/region, full line/page splitting, rounded fragment decorations, full BiDi и complete Fragmentation3 не объявляются.

7. **Registry, solutions и focused acceptance.**
   - Ordered manifest — **1 250 cases**, registry — **140 PASS**. `box-decoration-break` получил PASS; `break-before/after/inside` остаются `IMPLEMENTING` из-за незакрытого historical Regions profile. Generated changes — **11 files**, последующий `--check` — **0 changed**.
   - Добавлены English module/case docs, root/IDE README, capture fields для break/decor values, validator с package/input/PNG identities и per-pixel acceptance. Manifest/license check успешен: **2 364 partial mappings**, **5/5 solutions**, **245 native tests**, source/sanitizer guards.
   - Добавлены projects GUIDs `...0222–0228`: **308/308/375/375/375 projects**. Native runners — **245**; `AGENTS.md` — **32 574 bytes**, ниже 32 KiB.
   - Focused Fragmentation3 CTest — **7/7**, включая default/disabled/package/pixel/upstream/D3D11 и corpus. Positioned3 evidence после Ahem gating — **0 changed**. Полный VS2026 CTest — **1 492/1 492**, **180.52 s**, включая conformance, stress и profiler.

8. **Финальный native acceptance.**
   - VS2013 Win32/x64 × Debug/Release завершил все четыре configurations: **245 tests** каждая, `VS2013 four-configuration verification passed` подтверждено логом. Committed VS2026 solution и application runner также успешны: `Native solution verification passed: vs26`.
   - Общий финальный VS2026/manifests/VS2013/VS2026 gate — **18:21**. Manifests — **1 250 cases**, **140 PASS**, **2 364 mappings**, **5/5 solutions**, **245 native tests**. Evidence и registry `--check` — **0 changed**.
   - `git diff --check` успешен, root `.obj`/executables/PDB/log artifacts и `athena.cpp` отсутствуют. По правилу 100 пунктов полная matrix/hosted CI на этом этапе не запускается; после публикации **5.8.7** до неё остаётся **99 пунктов**. Следующий пункт — **5.9 Tables/Lists/Counters/Content**.

## 2026-12-31 — Этап 5.8.6: CSS Overflow Level 3

1. **Feature 103 и append-only Overflow3 model.**
   - Добавлены default-on `ATHENA_OVERFLOW3_ENABLED`, extended feature 103, section 102 и independent runtime switch. Compile-off lookup/resolvers возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`; compile-disabled layout loader отклоняет section 102.
   - Section 102 содержит **14-byte records**: node/declaration indices, physical x/y modes, clip origin, scroll/gutter flags, signed Q4 clip margin, text-overflow start/end и zeroed reserved field. Records строго отсортированы по node и проверяются перед binary lookup.
   - C99 `athena_css3_overflow_at`, `athena_css3_overflow`, `athena_css3_overflow_clip` и `athena_css3_overflow_scroll` решают clip rectangles, axis masks и bounded programmatic offsets через caller-owned inputs. Dynamic scroll manager и скрытые caches не добавляются.

2. **Cascade, axis computation и paint clips.**
   - Реализованы `overflow`, x/y longhands, flow longhands, visible/hidden/clip/scroll/auto/overlay, clip-margin origins и signed lengths, `text-overflow: clip | ellipsis`, scroll-behavior и scrollbar-gutter. Specified visible axis становится auto при scrollable other axis; inherit/initial/unset и invalid suppression атомарны.
   - Clip-only boxes используют visual-box origin и expansion; scrollable boxes clamp clip-margin к padding edge, включая negative margins. Axis bits используют reserved field существующего `athena_paint_clip_t`, поэтому record size/ABI старых packages сохранены. Reference и D3D11 применяют одинаковые masks.
   - Background элемента, создавшего overflow clip, использует parent clip, а descendants — clip контейнера. Это устранило исчезновение background в content-box reftest и сохранило clipping дочерних backgrounds. Validator разрешает parent clip только для точно идентифицированного own-background и существующих shadow/rounded-border commands.
   - Добавлен `grey` alias в named-color lookups. CSS Cascade 3 включён в Overflow3 manifests, поэтому unchanged upstream inline `style=` declarations исполняются полностью.
   - Own-background parent rule активируется только при наличии section 102. Два legacy `reserved=0` при nested clips остаются нулём, а не превращаются в `3`; это сохранило byte identity старых packages. Пять обнаруженных полным CTest regressions исправлены и повторно пройдены без изменения старых goldens.

3. **Classic gutters и bounded text-overflow.**
   - `stable` и `stable both-edges` резервируют classic 15px gutters в inline flow без изменения border box/padding clip edge. Содержимое получает уменьшенную flow width; overflow-dependent auto gutter selection не заявляется.
   - Для 50px container с two gutters content width — 20px, child geometry — **(10,190,70,30)**. Исправленный 200-pixel mismatch стал **0 / 307 200**.
   - Append-only `ATHENA_PAINT_COMMAND_TEXT_ELLIPSIS` и 16-bit kept-glyph count сохраняют исходный layout. Reference/D3D11 заменяют следующий glyph на U+2026 с built-in fallback; `keep < glyph_count` обязателен. Для 64px/8px advance — **7 retained glyphs + ellipsis**. Полный BiDi/general shaping не объявляется.
   - C99 scroll resolver ограничивает requested offsets на каждой scrollable axis; visible/clip всегда возвращают 0. `scroll-behavior` остаётся computed flag, smooth animation не заявляется.
   - Отдельный RECT/TEXT-only D3D fixture имеет **4 736 bytes / 28 sections / 6 commands / 6 draw calls**, FNV-1a `0xBAEDA5F3`. Реальный D3D11 WARP и reference совпадают полным RGBA `memcmp` для crossed-axis clips и U+2026; rounded-border limitation текущего backend обойдена отдельным input, а не пропуском теста.

4. **Executable main/upstream evidence.**
   - Main package — **11 008 bytes / 32 sections / 25 commands / 25 batches**, FNV-1a `0x89A12EB8`, RGBA `0x4A598359`, **21 record**. Pixel package — **6 976 bytes / 32 sections / 14 commands / 14 batches**, FNV-1a `0xE271B2F8`, RGBA `0x9D8BC0F9`, **15 records**.
   - C99 unit/package/pixel/disabled/upstream runners проверяют records, ordering, clip resolvers, nested/axis masks, gutter geometry, ellipsis, runtime/compile switches, actual pixels и два sequential reads. Compile-disabled feature 103 отклоняет records, resolvers и готовый package.
   - Неизменённые `overflow-clip-margin-visual-box-and-value.html` и reference исполняются через style extraction и CSS Cascade 3. Packages — `0x259BB3EA` и `0xB0627A63`, **actual/reference RGBA имеет 0 differing bytes**; actual — **30 sections / 9 commands / 9 batches / 9 records**.
   - Полный recursive `css/css-overflow` inventory — **1 616 files = 1 supported / 1 100 pending / 515 excluded**, tree `df0779d4f242ea404832d3b85ade20b81831801b`, FNV-1a `0x6890C619`. `tools/overflow3_evidence.py --check` — **0 changed**.

5. **Brave computed и per-pixel gate.**
   - Brave **159.1.101.68**, 640×480, DPR 1: **0 differing pixels / 307 200**, max channel delta 0. Подтверждены **12 target computed profiles** и **18 exact geometry records**.
   - Промежуточные 200 pixels у scroll/gutter boundary проанализированы и устранены реализацией classic gutter reservation; waiver не использовался. Pixel fixture покрывает clip origins, negative margins, crossed axes и classic gutters.
   - Dynamic scroll manager, smooth animation, overflow-dependent auto gutter, rounded clip corners, full scrollable overflow area, full BiDi shaping, complete Overflow3, full WPT и browser-identical rendering не объявляются.

6. **Registry и интеграция.**
   - Добавлены Overflow3 evidence links для `overflow`, `overflow-x`, `overflow-y`, `overflow-clip-margin` и `text-overflow`; общий registry — **139 PASS** после закрытия четырёх profile records. `scroll-behavior` и `scrollbar-gutter` не получают полный property PASS из-за animation/auto-gutter scope.
   - Ordered manifest — **1 249 cases**. Добавлены C99 unit/package/pixel/disabled/upstream runners, CMake corpus, English module/case docs, root/IDE README и `validate_overflow3` с input/package/PNG identity и per-pixel acceptance.
   - Offline projects — **301/301/368/368/368**, native tests — **239**, append-only GUIDs `...021B–0221`. Пять committed solutions перегенерированы; generated registry changes — **13 files**, `--check` — **0 changed**.
   - Focused Overflow3 CTest — **6/6**. Manifest/license validation — **1 249 cases**, **5/5 solutions**, **238 native tests**, source/sanitizer guards успешны. `AGENTS.md` — **32 397 bytes**, ниже 32 KiB.

7. **Полный VS2026 и D3D11 acceptance.**
   - Полный VS2026 Debug build и CTest — **1 485/1 485**, **174.54 s** на финальном portability-fixed tree, включая **1 094 registry tests**, conformance, stress, profiler и все Overflow3 runners. Пять ранних regressions исправлены; итоговый rerun полностью зелёный.
   - `athena_css3_overflow_d3d11_smoke` подтверждает реальный WARP/reference RGBA parity для axis clips и U+2026. Пакет имеет **4 736 bytes / 28 sections / 6 commands / 6 draw calls**, FNV-1a `0xBAEDA5F3`.
   - Focused Overflow3 CTest — **7/7**. Manifest/license validation — **1 249 cases**, **5/5 solutions**, **239 native tests**, registry **139 PASS**, source/sanitizer guards успешны. `git diff --check` и artifact audit успешны.

8. **VS2013 compiler/runtime verification.**
   - Committed v120 solution собран и исполнен в **Win32/x64 × Debug/Release** за **7:43**. Каждая конфигурация выполнила **239 tests**, включая Overflow3 default/disabled/package/pixel/upstream и D3D11/reference parity. Все четыре успешны; `VS2013 four-configuration verification passed` подтверждено отдельным log check.
   - Исходный runtime `sizeof(record)==14` вызвал C4127 при `/WX`; проверка переведена в `ATHENA_STATIC_ASSERT`, после чего повторная матрица полностью успешна. Финальный log содержит **0 warnings / 0 errors** во всех сборках.

   - Committed VS2026 solution и полный native runner завершены за **3:03**. Все core/tool/application executables, bake integrations и Overflow3 runners успешны; `Native solution verification passed: vs26` подтверждено отдельным log check.

9. **WSL GCC/Clang Release и portability acceptance.**
   - GCC `-Wconversion` выявил неявное окончательное float-to-int16 conversion в Box3 Q4 rounding. Промежуточные rounded float values теперь именованы и приводятся явно, поэтому сериализованное поведение и goldens не изменились. Смешение enum/unsigned в Overflow3 axis-mask исправлено явными `uint8_t` casts.
   - GCC **13.3.0** и Clang **20.1.8** независимо собрали baker/default/disabled/package/pixel/upstream/D3D11 targets и прошли по **7/7 focused tests**. Каждый evidence `--check` сообщил **0 changed**; WSL manifests подтвердили **1 249 cases**, **2 364 partial mappings**, **5/5 solutions**, **239 native tests**, registry **139 PASS** и все source/sanitizer guards. Общий WSL gate — **4:02**.
   - Первая failed GCC сборка не засчитана как test evidence: build/test/evidence этапы повторного gate соединены обязательными `&&`, CTest использует `--no-tests=error`. Исправления применены к source перед успешным повторным прогоном.

10. **Финальный native gate.**
   - На portability-fixed tree повторены VS2013 Win32/x64 × Debug/Release: все четыре конфигурации выполнили **239 tests**, `VS2013 four-configuration verification passed` подтверждено логом.
   - Committed VS2026 solution и полный native runner завершились успешно, включая applications, bake integrations, D3D11 и Overflow3 runners; `Native solution verification passed: vs26` подтверждено логом. Единый финальный VS2026/manifests/VS2013/VS2026 gate — **17:18**.
   - Windows evidence и registry `--check` — **0 changed**; manifests — **1 249 cases**, **139 PASS**. `git diff --check` успешен, `AGENTS.md` — **32 397 bytes**, root build artifacts и `athena.cpp` отсутствуют. Этап готов к публикации; следующий пункт — **5.8.7 Fragmentation и acceptance**.

## 2026-12-31 — Этап 5.8.5: CSS Positioned Layout Level 3

1. **Feature 102 и append-only Positioned3 model.**
   - Добавлены default-on `ATHENA_POSITION3_ENABLED`, extended feature 102, section 101 и independent runtime switch. Compile-off lookup/resolvers возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`; compile-disabled layout loader отклоняет section 101.
   - Section 101 содержит **28-byte records**: node/declaration/containing indices, position mode, auto/z-index flags, signed 16-bit z-index, четыре signed Q4 lengths, четыре signed Q4 percentages и zeroed reserved field. Records строго отсортированы по node и проверяются перед binary lookup.
   - C99 `athena_css3_position_at`, `athena_css3_position`, `athena_css3_position_inset` и `athena_css3_position_sticky` используют linear records и caller-provided dimensions. Dynamic scroll manager, скрытые caches и allocations не добавляются.

2. **Cascade, containing blocks и layout.**
   - Реализованы static/relative/absolute/fixed/sticky, physical `top/right/bottom/left`, `inset`, `inset-block`, `inset-inline`, mixed length+percentage calc, auto/global keywords и signed z-index. Priorities, inherit/unset и invalid-component suppression сохраняют предыдущее значение атомарно.
   - Absolute records сохраняют containing node, fixed используют viewport; relative vertical percentages при automatic containing height дают 0. Initial sticky layout применяет resolver от normal-flow position и scroll `(0,0)`. Sticky с auto z-index создаёт stacking context через existing linear stacking path.
   - Исправлены logical shorthand expansion и relative percentage handling. `lightblue` добавлен в CSS3 named-color lookup для неизменённого upstream reftest. Out-of-int16 z-index подавляется с сохранением previous value и отдельно учитывается в evidence.

3. **Main executable evidence.**
   - Case `001248_css3_position`: **17 records / 26 commands / 26 batches**, package **8 704 bytes / 27 sections**, FNV-1a `0xEC4C8825`, RGBA `0x9A04F29D`. C99 default/disabled/upstream/pixel runners проверяют records, containing nodes, resolvers, geometry, malformed data, switches, actual pixels и два sequential reads.
   - Pixel package — **8 768 bytes / 27 sections**, FNV-1a `0x7F3CEA7A`, RGBA `0x752F1D9D`. Duplicate и invalid-profile manifests отклоняются без output; deterministic repeated bake и physical preorder подтверждены.

4. **Upstream WPT и Brave per-pixel gate.**
   - Неизменённые `position-relative-inline-multiple-lines-001.html` и reference исполняются с embedded Ahem resources. Packages — `0x89C4F7DA` и `0x5EBD1C1D`, actual/reference RGBA имеет **0 differing bytes**; actual содержит **31 sections / 31 commands / 7 batches / 13 records**.
   - Полный recursive `css/css-position` inventory — **548 files = 1 supported / 305 pending / 242 excluded**, tree `ff2aa42ba44743473ecbb991fc353ccb0f34aadd`, FNV-1a `0x3FB36351`. `tools/position3_evidence.py --check` — **0 changed**.
   - Brave **159.1.101.68**, 640×480, DPR 1: **0 differing pixels / 307 200**, max channel delta 0. Подтверждены **10 position**, **6 exact z-index**, **11 used-inset**, **14 geometry**; out-of-range z-index учтён отдельно. Chromium used-value форма pixel-resolved auto/percentage insets учитывается корректно, без подмены browser pixels.
   - Полный dynamic scroll manager, full sticky containment, full inline fragmentation, complete Position3, full WPT и browser-identical rendering не объявляются.

5. **Registry и интеграция.**
   - Добавлены Position3 evidence links для девяти properties; общий PASS count вырос до **135** с учётом ранее закрытых profiles. `position`, `inset`, `inset-block` и `inset-inline` остаются `IMPLEMENTING` до закрытия остальных linked profiles. Generated changes — **18 files**, `generate_feature_registry.py --check` — **0 changed**.
   - Ordered manifest — **1 248 cases**. Добавлены C99 default/disabled/upstream/pixel runners, CMake corpus, English module/case docs, root/IDE README и `validate_position3` с input/package/PNG identity и per-pixel acceptance.
   - Offline projects — **294/294/361/361/361**, native tests — **233**, append-only GUIDs `...0216–021A`. Пять committed solutions перегенерированы через общий generator.

6. **Полный VS2026 и manifests.**
   - Focused Positioned3 CTest — **5/5**. Полный VS2026 Debug build и CTest — **1 478/1 478**, **174.61 s**, включая **1 094 registry tests**, conformance, stress и profiler.
   - Manifest/license validation — **1 248 cases**, **5/5 solutions**, **233 native tests**, registry **135 PASS**, source/sanitizer guards успешны. `git diff --check` и artifact audit успешны; `AGENTS.md` — **32 329 bytes**, ниже 32 KiB.

## 2026-12-31 — Этап 5.8.4: CSS Inline Level 3

1. **Feature 101 и append-only Inline3 model.**
   - Добавлены default-on `ATHENA_INLINE3_ENABLED`, extended feature 101, section 100 и independent runtime switch. Compile-off lookup/metrics возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`; compile-disabled layout loader отклоняет section 100.
   - Section 100 содержит **16-byte records**: node/declaration indices, Q4 line height, Q8 number, packed line-fit/text-box edges, line-height kind/trim/inline-sizing/baseline-source flags, bounded initial-letter size/sink/alignment и zeroed reserved field. Records строго отсортированы по node и проверяются перед binary lookup.
   - C99 `athena_css3_inline_at`, `athena_css3_inline` и `athena_css3_inline_metrics` вычисляют preferred line height и content edges в caller font-metric profile. Legacy vertical-align section сохраняет baseline shifts; старые packages не меняют ABI.

2. **Bounded parser и inheritance.**
   - Реализованы normal/number/length/percentage line-height, line-fit/text-box edge pairs, trim shorthand/longhands, inline-sizing, baseline-source, vertical-align first/last в любом порядке и initial-letter size/sink/drop/raise/alignment. Duplicate/incompatible components не меняют computed style или priorities.
   - Исправлено default inheritance для line-fit/text-box edges, inline-sizing и initial-letter-align. `inherit` и `unset` различаются по каждому property, включая non-inherited trim/baseline/initial-letter. CSS3 `all` и priorities array расширены без изменения старых IDs.
   - Frame и binary record получили общую line-height sync перед `start_box`; это устранило расхождение inherited line-height между runtime layout и packaged lookup.

3. **Layout и binary validation.**
   - Trim и inline-sizing stretch меняют только inline box edges, не перемещая текст. Initial-letter создаёт отдельный enlarged first run с independent font-size/advance и sink-aware line metrics; остальные glyphs сохраняют исходный font-size. Полный float/fragmentation и multi-line baseline selection не объявляются.
   - Добавлена legacy vertical-align section при Inline3. Paint loader учитывает фактический advance profile без изменения старых packages. Проверены 36 records, 37 commands и один batch/draw call.

4. **Executable main/upstream evidence.**
   - Main package — **14 592 bytes / 26 sections**, FNV-1a `0xE1F5BF8F`; RGBA FNV-1a `0x6AD2C3C5`. C99 default/disabled/upstream/pixel runners проверяют records, metrics, trim/stretch geometry, initial run positions, malformed records, runtime/compile switches, actual pixels и два sequential reads.
   - Неизменённые `baseline-source-inline-box.html` и `br-line-height.html` исполняются со своими reference documents и embedded Ahem resources. Packages — `0x192FF511`, `0xF3520D86`, `0xB098A4C8`, `0x0F3645D4`; **обе actual/reference RGBA pairs имеют 0 differing bytes**. Upstream baseline содержит 5 records/2 commands, br — 7 records/4 commands.
   - Полный recursive `css/css-inline` inventory — **487 files = 2 supported / 210 pending / 275 excluded**, tree `1fa7be9a63c5565dedda68e99c9c93db63b2ef02`, FNV-1a `0x676C1995`. `tools/inline3_evidence.py --check` — **0 changed**.

5. **Brave computed и per-pixel gate.**
   - Computed comparisons подтверждают **12 line-height**, **4 baseline-source**, **10 initial-letter**, **4 trim**, **3 inherited text-edge**. Этот Brave игнорирует line-fit-edge, inline-sizing и initial-letter-align; ex/cap и vertical-align first/last shorthand получили explicit support deltas, а не скрытый PASS.
   - Pixel fixture использует transparent text и solid backgrounds: line-height, initial-letter span, text trim и vertical shift. Package — **6 656 bytes / 27 sections**, FNV-1a `0xBFC7A4F9`; RGBA — `0xA726AEC5`.
   - Brave **159.1.101.68**, 640×480, DPR 1: **90 differing pixels / 307 200 = 0.0293%**, что проходит обязательный `differing_pixels * 1000 <= total_pixels` gate (0.1%). Эти 90 pixels явно относятся к font-metric differences; цель остаётся 0, полного browser-identical rendering не объявляется.
   - Дополнительные 0.5em/0.6em advance experiments были отклонены по фактическим captures; стабильный 0.5em profile сохранён. `text-box` shorthand и unsupported inline-sizing/ex/cap исключены из pixel claims с документированной причиной.

6. **Registry и интеграция.**
   - Шесть новых Inline3 properties получили evidence; завершение line-height/vertical-align profiles добавило ещё два PASS. Registry — **1 094 cases / 131 PASS**, generated changes — 19 files. `baseline-source` и `initial-letter-align` остаются IMPLEMENTING.
   - Ordered manifest — **1 247 cases**. Добавлены C99 default/disabled/upstream/pixel runners, CMake corpus, English module/case docs, root/IDE README и `validate_inline3`.
   - Offline projects — **289/289/356/356/356**, native tests — **229**, append-only GUIDs `...0211–0215`.

7. **Полный VS2026 и cross-compiler verification.**
   - Полный VS2026 Debug build и CTest — **1 473/1 473**, **94.13 s**, включая Inline3 default/disabled/upstream/pixel/corpus и **1 094 registry tests**. Все прежние goldens сохранены.
   - GCC и Clang Release собирают baker и все четыре runners; evidence — **0 changed**, compile-disabled feature 101 отклоняет records, metrics и package.

8. **Focused native verification и acceptance.**
   - VS2013 Win32/x64 × Debug/Release и **229 tests** завершены за **9:47**; все Inline3 runners успешны в каждой конфигурации. Committed VS2026 solution, native tests и applications завершены за **4:21**.
   - WSL manifest/license validation — **313 s**: **1 247 cases**, **5/5 solutions**, **229 native tests**, registry **131 PASS**, source/sanitizer guards успешны.
   - **Этап 5.8.4 завершён в подтверждённом scope.** Следующий пункт — **5.8.5 CSS Positioned Layout Level 3**: physical inset/shorthands, containing blocks, relative/absolute/fixed/sticky behavior и stacking interactions.

7. **VS2013 compiler/runtime verification.**
   - Committed v120 solution собран и исполнен в **Win32/x64 × Debug/Release** за **8:17**. Каждая конфигурация выполнила **233 tests**, включая Positioned3 default/disabled/upstream/pixel; все четыре успешны.
   - C99 records, signed Q4 calculations и resolvers не используют C++20 features или unsupported intrinsics. Build warnings — **0**, errors — **0**.
   - Committed VS2026 solution и полный native runner завершены за **3:34**. Все core/tool/application executables, bake integrations, Positioned3 runners и applications успешны; `git acp` ожидает только WSL gate и финальную синхронизацию документации.

8. **WSL Release и финальный acceptance.**
   - GCC **13.3.0** и Clang **20.1.8** собрали baker и все четыре Positioned3 runners в явных `build/wsl-{gcc,clang}-release` directories. Каждый compiler прошёл **5/5 focused tests**, evidence — **0 changed**, compile-disabled feature 102 отклоняет records, resolvers и package.
   - WSL manifest/license validation успешна: **1 248 cases**, **5/5 solutions**, **233 native tests**, registry **135 PASS**, source/sanitizer guards успешны. Явный WSL gate — **3:45**. Первый manual loop с потерянной Windows-expansion переменной не засчитан как compiler matrix; проверка повторена с явными paths/compilers, созданные общие root-build files удалены.
   - **Этап 5.8.5 завершён в подтверждённом scope.** Полный CSS Positioned 3, browser-identical guarantee и неисполненные WPT inputs не объявляются. Следующий пункт — **5.8.6 CSS Overflow Level 3**: physical/flow overflow, clip margin, text overflow, scrolling inputs и efficient clip/batch generation.

## 2026-12-31 — Уточнение acceptance 11.2 и PMR vector

1. **Per-pixel browser gate.** По запросу пользователя `TASKS.md` 11.2 получил единый threshold: цель — 0 differing pixels, максимум — `differing_pixels * 1000 <= total_pixels` (0.1%). Превышение — FAIL. Каждая разница подлежит анализу и исправлению; усреднение и perceptual tolerance не используются.
2. **All-features, stress и shaping comparisons.** Добавлены отдельные numbered all-features sites для CSS1/CSS2.0/CSS2.1/CSS Level 3, обязательные per-pixel checks каждой representative stress scene из 9.8/9.20 и test-only HarfBuzz oracle для 7.1. Browser-equivalent behavior объявляется только после прохождения соответствующих comparisons; pending behavior не входит в гарантию.
3. **PMR vector и temporary buffers.** Аудит подтвердил, что текущий `athena::vector` является PMR-like: 16-bit size/capacity, move-only API и status returns, а не полный `std::pmr::vector` API. Новый pending пункт 1.2.1 требует полный C++20-compatible API/behavior parity с VS2013 support, external storage и отдельные reallocation tests. Временные операции должны повторно использовать stack/session scratch и reserve/capacity, избегая постоянного роста памяти.
4. **Синхронизация правил.** `AGENTS.md` содержит тот же threshold, stress pixel gate и scratch/PMR parity требования. Размер сохранён ниже 32 KiB. Изменения относятся к acceptance plan; незавершённая реализация Inline3 продолжается без преждевременной публикации.

## 2026-12-31 — Этап 5.8.3: CSS Display Level 3

1. **Feature 100 и append-only Display3 model.**
   - Добавлены default-on `ATHENA_DISPLAY3_ENABLED`, extended feature 100, section 99 и independent runtime switch. Compile-off lookup возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`; compile-disabled layout loader отклоняет section 99.
   - Section 99 содержит **12-byte records**: node/declaration indices, outer/inner display, list-item/none/contents/internal bit flags, visibility, signed 16-bit order, internal kind и zeroed reserved byte. Records строго отсортированы по node; C99 `athena_css3_display_at` и `athena_css3_display` проверяют complete section, owners, ordering и flag combinations перед binary lookup.
   - Static keyword table покрывает block/inline/run-in, flow/flow-root/table/flex/grid/ruby, list-item, legacy inline-block/table/flex/grid, все table/ruby internal values. Duplicate/incompatible components и out-of-range/fractional order отклоняются без частичного изменения computed style. `display-or-not` не реализован и не получает PASS.

2. **Cascade, suppression и visibility.**
   - Display использует существующий priority slot 0, visibility — 82, append-only order — 149. Поддержаны `initial`, `inherit`, `unset`, priority и `!important`; priorities array и CSS3 `all` range расширены без изменения старых property IDs.
   - `none` сохраняет computed records всего поддерева, но подавляет boxes и paint. Старый fast-skip исключал `none-child` и три head descendants из records; он отключён только для Display3, поэтому section содержит полные **61 element record**.
   - `contents` использует transparent iterative frame с `node_index` вместо собственного box: children остаются в flow, наследуют style, а principal background/border/geometry отсутствуют. Рекурсии и новых heap containers нет.
   - Visibility по умолчанию наследуется; `visible` переопределяет hidden ancestor. Paint-time binary lookup отключает hidden box/text/background/border/images отдельно для каждого node. `collapse` сохраняется в computed record и bounded non-table paint path обрабатывается как hidden.
   - Общий numeric helper не принимал знак; Display3 order parser добавил explicit `+`/`-`, integral validation и полный диапазон **-32768…32767** без overflow. Chromium out-of-int16 values не клэмпятся, поэтому два fallback cases являются documented representation deltas.

3. **Main и upstream executable evidence.**
   - Case `001246_css3_display` содержит **54 identified elements / 61 records**, **82 commands / 80 batches / 80 draw calls**. Package — **23 744 bytes / 27 sections**, FNV-1a `0x6FB2B23F`; RGBA FNV-1a `0xC72996A5`.
   - Default C99 smoke проверяет 51 detailed target expectation, every record/lookup, ordering, malformed suppression/internal/reserved records, runtime-off, box/text visibility, actual pixels и два sequential reads. Compile-disabled feature 100 отклоняет lookup/package; duplicate и invalid-profile manifests отклоняются без output.
   - Неизменённые WPT `display-contents-block-001.html` и `display-contents-pass-no-red-ref.html` исполняются через style extraction и HTML-only reference manifest. Packages — `0xECAD2386` и `0xE3152391`; **actual/reference RGBA имеет 0 differing bytes**, upstream record count — 15, commands — 23, batches — 1.

4. **Brave и полный recursive inventory.**
   - Brave **159.1.101.68**, 640×1600, DPR 1: **50 exact display + 4 context deltas**, **54/54 visibility**, **52 exact order + 2 range deltas**, два exact zero-box geometry. Raster difference — **133 251 channel bytes**. Chromium blockifies run-in и три out-of-context ruby internal values; browser-identical layout/font rasterization не объявляются.
   - Полный recursive `css/css-display` inventory — **444 files = 1 supported / 144 pending / 299 excluded**, tree `b3cab4e234da2228154a3c8ae3b0c124f4547d11`, FNV-1a `0xEE20F81A`. `tools/display3_evidence.py` воспроизводит inputs/goldens с **0 changed**.
   - Flex/Grid/order-dependent layout, run-in/ruby layout, contextual internal blockification, `display-or-not`, full WPT и browser-identical PASS не объявляются.

5. **Registry и интеграция.**
   - `order` и `visibility` получили Display3 evidence links; `display` остаётся IMPLEMENTING из-за Flex/Grid profiles, `display-or-not` не получил evidence. Registry — **1 094 cases / 123 PASS**, generated changes — 8 files. Ordered manifest — **1 246 cases**.
   - Добавлены C99 default/disabled/upstream runners, CMake corpus, English module/case docs, root/IDE README и `validate_display3`. Offline projects — **284/284/351/351/351**, native tests — **225**, append-only GUIDs `...020D–0210`.
   - Добавлены C99 default/disabled/upstream runners, CMake corpus, English module/case docs, root/IDE README и `validate_display3`.

6. **Полный VS2026 и cross-compiler verification.**
   - Полный VS2026 Debug build и CTest — **1 468/1 468**, **152.38 s**, включая Display3 default/disabled/upstream/corpus и **1 094 registry tests**. Длительный `html50_tree_corpus` также завершился успешно; failures нет.
   - GCC и Clang Release собирают baker/default/disabled/upstream targets; evidence — **0 changed**, compile-disabled feature 100 отклоняет lookup/package. `tools/display3_evidence.py` повторно воспроизводит все goldens с **0 changed**.

7. **Focused native verification и acceptance.**
   - VS2013 Win32/x64 × Debug/Release и **225 tests** завершены за **10:39**; все Display3 runners успешны в каждой конфигурации. Committed VS2026 solution, native tests и applications завершены за **4:59**.
   - WSL manifest/license validation — **375 s**: **1 246 cases**, **5/5 solutions**, **225 native tests**, registry **123 PASS**, source/sanitizer guards успешны. Offline projects — **284/284/351/351/351**, GUIDs `...020D–0210`.
   - **Этап 5.8.3 завершён в подтверждённом scope.** Следующий пункт — **5.8.4 CSS Inline Level 3**: baseline alignment, line-height/inline-sizing inputs и bounded initial-letter/text-box profile с font-metric evidence.

## 2026-12-31 — Этап 5.8.2: CSS Sizing Level 3

1. **Feature 99 и append-only physical sizing model.**
   - Добавлены default-on `ATHENA_SIZING3_ENABLED`, extended feature 99 и independent runtime switch. Compile-off lookup/resolver возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`; compile-disabled layout loader отклоняет section 98.
   - Section 98 содержит **30-byte records**: node, шесть signed Q4 length+percentage pairs для width/height/min/max, `box-sizing`, auto/none flags и zeroed reserved field. Records строго отсортированы по node и читаются binary search без CSS parsing или style cache. CSS2 sizing records и ABI не изменены.
   - C99 `athena_css3_sizing_at`, `athena_css3_sizing` и `athena_css3_sizing_resolve` проверяют complete section, owners, ordering и flags. Resolver применяет preferred size, min/max и повторный minimum после maximum. Auto fallback bounded, negative used size ограничивается нулём.

2. **Cascade и box geometry.**
   - Physical width/height используют priorities 64/65, min/max — 83–86, `box-sizing` получил append-only property ID 148. Существующий Box3 evaluator повторно используется для mixed length+percentage calc, canonical units и typed arithmetic без allocations.
   - `content-box` добавляет padding/border к specified size; `border-box` включает их и ограничивает content area нулём. Percentage width использует containing width; percentage height — containing content height за вычетом border/padding родителя. Legacy CSS2 clamp в `close_box` отключён при Sizing3.
   - Исправлены constraint index mapping, явные max flags, second clamp path и negative auto fallback. `min-over-max` снова применяет минимум после максимума. Computed default border-radius с `declaration_index=65535` признан корректным generated record.

3. **Main и upstream executable evidence.**
   - Case `001245_css3_sizing` содержит **16 targets + inherit parent / 32 records**, **53 commands / 44 batches / 44 draw calls**. Package — **13 376 bytes / 26 sections**, FNV-1a `0x19921134`; RGBA FNV-1a `0x71F011A5`.
   - Default C99 smoke проверяет все records, preferred dimensions, layout boxes, malformed records, runtime-off, два sequential reads и actual pixels. Compile-disabled feature 99 отклоняет lookup/resolver/package. Duplicate и invalid-profile manifests отклоняются без output.
   - Неизменённые XHT `box-sizing-border-box-001.xht` и `box-sizing-content-box-001.xht` исполняются через CDATA extraction. Actual packages — `0xD6F564F2` и `0x8D996370`; reference packages — `0x9786F288` и `0x8B0ADF99`. **Оба upstream reference RGBA сравнения имеют 0 differing bytes.**

4. **Brave и полный inventory.**
   - Brave **159.1.101.68**, 640×1000, DPR 1: **17/17 boxSizing values и 17/17 DOM rectangles exact**, raster difference **9 136 channel bytes**. Browser-identical font rasterization и border filtering не объявляются.
   - Полный `css/css-sizing` inventory — **1 044 files = 2 supported / 831 pending / 211 excluded**, tree `08c07806c0c8d25afb741e4a9bc9a24670e9a86d`, FNV-1a `0xC5469F6E`. `tools/sizing3_evidence.py --check` — **0 changed**.
   - Complete intrinsic/logical sizing, aspect ratio, complete fragmentation и full WPT не объявляются.

5. **Registry и интеграция.**
   - Семь Sizing3 properties связаны с evidence; `box-sizing` дополнительно связан с CSS UI 3. Registry — **1 094 cases / 121 PASS**. Ordered manifest — **1 245 cases**, offline projects — **280/280/347/347/347**, native tests — **222**, append-only GUIDs `...0209–020C`.
   - Добавлены C99 default/disabled/upstream runners, shared `--raster` mode, CMake corpus, English case/module docs, root/IDE README и `validate_sizing3`.

6. **Полный VS2026 и cross-compiler verification.**
   - Полный VS2026 Debug build и CTest — **1 464/1 464**, **61.62 s**, включая Sizing3 default/disabled/upstream/corpus и **1 094 registry tests**. Все прежние package/RGBA goldens сохранены.
   - GCC и Clang Release собирают baker/default/disabled/upstream targets; evidence — **0 changed**. Compile-disabled feature 99 отклоняет records, resolver и package. `tools/sizing3_evidence.py --check` воспроизводит все inputs/goldens без изменений.

7. **Focused native verification и acceptance.**
   - VS2013 четыре конфигурации и **222 tests** завершены за **8:32.804**; VS2026 committed solution, native tests и applications — за **3:12.346**. Sizing3 default/disabled/upstream успешны во всех native configurations.
   - Manifest/license validation — **2:58.672**: **1 245 cases**, **5/5 solutions**, **222 native tests**, registry **121 PASS**, source/sanitizer guards успешны. Whitespace validation — **0.161 s**; полный focused gate — **14:43.999**.
   - **Этап 5.8.2 завершён в подтверждённом scope.** Следующий пункт — **5.8.3 CSS Display Level 3**: outer/inner/list-item display, box suppression, visibility и computed order inputs. Pinned WPT tree `b3cab4e234da2228154a3c8ae3b0c124f4547d11` содержит **444 files**; Flex/Grid layout остаются за этапами 5.11/5.12.

## 2026-12-31 — Этап 5.8.1: CSS Box Level 3

1. **Feature 98 и append-only Box3 model.**
   - Добавлены default-on `ATHENA_BOX3_ENABLED`, extended feature 98 и independent runtime switch. Compile-off C99 lookup и used-side helper возвращают `NOT_COMPILED`, runtime-off lookup — `UNSUPPORTED_FEATURE`; compile-disabled layout loader отклоняет section 97.
   - Section 97 содержит **20-byte records**: node, четыре signed Q4 lengths, четыре signed Q4 percentages, kind margin/padding и auto-side mask. Records строго отсортированы по `(node,kind)` и читаются binary search без CSS parsing или style cache. Старые CSS1 sections 50/51 и two-read ABI не изменены.
   - C99 `athena_css3_box_at`, `athena_css3_box` и `athena_css3_box_side` проверяют complete section, owners, kinds, ordering и masks. Used-side вычисляет length + containing-width percentage и clamp padding; auto distribution остаётся в precomputed layout box.

2. **Bounded mixed calc и transactional cascade.**
   - Реализованы все десять physical margin/padding properties, 1–4 component shorthands и single-component longhands. Используются существующие per-side priorities, поэтому новых property IDs и отдельного parallel cascade не потребовалось.
   - Существующий CSS Values parser дополнен локальным двухкомпонентным evaluator: **64 RPN records**, **32 stack entries**, **32 nested parentheses**. Поддержаны mixed addition/subtraction, typed multiplication/division, canonical units, comments и precedence без allocations/exceptions.
   - Longhand с несколькими component values отклоняется целиком; malformed shorthand не меняет computed style частично. `initial`, non-inherited `unset` и explicit `inherit` сохраняют length+percentage representation. Простой negative padding отклоняется, signed computed calc допускается с non-negative clamp только при used resolution.

3. **Layout и executable main evidence.**
   - Case `001244_css3_box` содержит **22 elements / 41 record**, **62 commands / 42 batches / 42 draw calls**. Package — **14 976 bytes / 25 sections**, FNV-1a `0x1341D44F`; RGBA FNV-1a `0x932FA245`.
   - Default C99 smoke проверяет все records, used sides, malformed records, runtime-off, два sequential reads и actual pixels. Compile-disabled feature 98 отклоняет lookup/helper/package. Duplicate и invalid-profile manifests отклоняются без output.
   - Initial geometry check выявил отсутствие `box3_profile` в common used-box path; исправление подключило общий margin/padding layout. WPT invalid-longhand выявил принятие первого component вместо отклонения declaration; добавлена regression check с сохранением base `8px`.
   - Финальный аудит обнаружил потерю percentage при `number * percentage/mixed`. Исправлено независимое scaling обоих components; `2 * 10%` и `2 * (10% + 5px)` дают `20%` и `20% + 10px`. VS2013 `C4127` устранён возвратом к project `if/else` CHECK macro с braced call sites.

4. **Upstream inventory и Brave comparison.**
   - Неизменённые WPT `parsing/margin-computed.html` и `parsing/padding-computed.html` дают **8 margin + 13 padding vectors**. Static HTML/CSS expansion использует declarations и expected resolved values из WPT; JavaScript harness не исполняется и явно не засчитывается. Packages — `0x045E9337` и `0x7F8C13D6`, independent C99 runner успешен.
   - Полный `css/css-box` inventory — **106 files = 2 supported / 30 pending / 74 excluded**, tree `3bffb11377cb204c5ffc5cdd7c071459bbb09422`, FNV-1a `0x147F3B7D`. `tools/box3_evidence.py --check` — **0 changed**.
   - Brave **159.1.101.68**, 640×1000, DPR 1: **156 computed exact + 18 reviewed ex/Q4 deltas + 2 auto-side comparisons**, **1 geometry exact + 21 accumulated block delta**, raster difference **287 971 channel bytes**. Complete margin collapsing, font-specific `ex`, complete fragmentation, full WPT и browser-identical layout не объявляются.

5. **Registry и интеграция.**
   - Все десять Box3 properties связаны с case evidence: registry — **1 094 cases / 4 380 generated files / 23 changes / 114 PASS**. Ordered manifest — **1 244 cases**, offline projects — **276/276/343/343/343**, native tests — **219**, append-only GUIDs `...0205–0208`.
   - Добавлены C99 default/disabled/upstream runners, CMake corpus, English case/module docs, root/IDE README и `validate_box3`. Полный VS2026 CTest, GCC/Clang Release и focused VS2013/VS2026 gate выполняются перед `[done]`.

6. **Полный VS2026 и cross-compiler verification.**
   - Полный VS2026 Debug build и CTest на финальном scalar-fix tree — **1 460/1 460**, **54.93 s**, включая Box3 default/disabled/upstream/corpus и **1 094 registry tests**. Прежние packages и RGBA goldens не изменились.
   - GCC и Clang Release собирают baker/default/disabled/upstream targets; evidence — **0 changed**, compile-disabled feature 98 успешно отклоняет records/lookup/package. VS2013 Win32 Debug предварительно подтвердил все три target с нулём warnings после `if/else` macro fix.
   - Manifest gate — **1 244 cases**, **2 364 mappings**, **5/5 solutions**, **219 native tests**, source/sanitizer guards и reproducible Box3 evidence успешны. `AGENTS.md` — **32 635 bytes**, ниже 32 KiB.

7. **Focused native verification и acceptance.**
   - VS2013 четыре конфигурации и **219 tests** завершены за **6:36.194**; VS2026 committed solution, native tests и applications — за **2:56.040**. Box3 default/disabled/upstream успешны во всех native configurations.
   - WSL manifest/license — **2:40.628**, whitespace — **0.181 s**. Полный focused gate — **12:13.056**: manifests **1 244 cases**, **5/5 solutions**, registry **114 PASS**, source/sanitizer guards и whitespace успешны.
   - `git diff --check` проходит, root `.obj`/executables/PDB отсутствуют. **Этап 5.8.1 завершён в подтверждённом scope.** Следующий пункт — **5.8.2 CSS Sizing Level 3**: physical sizing, `box-sizing`, mixed calc и min/max clamp. Pinned WPT tree `08c07806c0c8d25afb741e4a9bc9a24670e9a86d` содержит **1 044 files**, включая static XHT border/content-box references.

## 2026-12-31 — Этап 5.7.3: CSS Text Decoration Level 3

1. **Feature 97 и append-only decoration/emphasis model.**
   - Добавлены default-on `ATHENA_TEXT_DECOR3_ENABLED`, extended feature 97 и independent runtime switch. Compile-off C99 lookup возвращает `NOT_COMPILED`, compile-off layout loader отклоняет новые sections, runtime-off — `UNSUPPORTED_FEATURE`.
   - Section 95 содержит 16-byte decoration records: node/declaration, line bits, style, underline position, RGBA, current-color flag и zeroed reserved fields. Section 96 содержит 16-byte emphasis records: shape, fill, position, flags, RGBA и standard/single-ASCII codepoint. Records отсортированы по node и читаются binary search без CSS parsing или decoration cache.
   - Text shadows продолжают использовать существующий section 66 без второго хранилища. Text Decor manifest включает проверенный CSS2 shadow path при его собственном compile/runtime разрешении. Старые IDs, strides и two-read ABI не изменены.

2. **Cascade и bounded C++11 helpers.**
   - Реализованы property IDs 139–147 для decoration line/style/color, underline-position, emphasis style/color/position и обоих shorthands. `currentColor` разрешается после cascade. `unset` для non-inherited decoration line/style/color возвращает initial; underline/emphasis наследуются по своим правилам.
   - Shorthands сначала собирают временные значения и только потом меняют computed style: malformed declarations не оставляют частичных значений. Bounded interner не зависит от standalone token IDs в других declarations. Добавлены `grey`, `coral` и `skyblue` только в новый color profile.
   - `text-shadow` использует существующий bounded two-layer parser, включая initial/unset и grey в новом профиле. Старые Font3/Text3/CSS1 decoration/CSS2 shadow evidence — **0 changed**.
   - Накопленный `apply_declaration` разделён на static mapping/fallback/value helpers после MSVC nesting limit. `apply_decor3_declaration` отдельно обрабатывает новую группу. Поведение прежних packages подтверждено byte-identical goldens.

3. **Shared fragment generation и validation.**
   - C99 enumerators создают solid/double/dotted/dashed/wavy rect fragments и bounded 5×5 emphasis masks. Baker и binary validator вызывают один и тот же lookup, поэтому raster и validated geometry совпадают.
   - Paint order: shadows, underline/overline, text, emphasis, line-through. Decoration propagation идёт по linear ancestor boxes без рекурсии. Separators и ASCII punctuation не получают emphasis. Single-ASCII strings сохраняются computed-only.
   - Complete vertical writing modes, arbitrary string/grapheme shaping, font-specific decoration metrics и browser-identical decoration raster не объявляются.

4. **Main/upstream/Brave evidence и integration.**
   - Case `001243_css3_text_decor` содержит **20 decoration + 20 emphasis + 18 shared shadow records**, **261 commands / 76 batches / 76 draw calls**. Package — **19 520 bytes / 28 sections**, FNV-1a `0x23C2DE9D`; RGBA FNV-1a `0x8F27A3B3`.
   - Default smoke проверяет все records, fragment counts, actual pixels, malformed records, runtime-off и два sequential reads. Compile-disabled feature 97 отклоняет lookup и package. Два invalid manifests отклоняются без output.
   - WPT `text-decoration-color.html` — `0x3FEE850F`, `text-decoration-style-multiple.html` — `0x0F886301`, `text-emphasis-style-001.html` — `0x6E9B1D87`, `text-shadow/basic.html` — `0xCD9B8605`. Каждый проверен independent C99 runner.
   - Полный `css/css-text-decor` inventory — **747 files = 4 supported / 481 pending / 262 excluded**, tree `0f12b2aaf19e3bb9bf265f697b5991c31c858259`, FNV-1a `0x32198BB3`.
   - Brave **159.1.101.68**, 640×480, DPR 1: **20/20 computed profiles exact**. Все **20 geometry comparisons** имеют documented line/font metric deltas; raster difference — **14 506 channel bytes**, browser-identical decoration не объявляется.
   - Registry получил восемь новых links и **104 PASS**. Ordered manifest — **1 243 cases**, offline projects — **272/272/339/339/339**, native tests — **216**, GUIDs `...0201–0204`. `tools/decor3_evidence.py --check` — **0 changed**; registry — **4 380 generated files**, **19 changed** при добавлении links.

5. **Полный VS2026 и cross-compiler evidence.**
   - Полный VS2026 Debug build и CTest — **1 456/1 456**, **49.41 s**, включая Decor3 default/disabled/upstream/corpus и **1 094 registry tests**. Прежние package/RGBA goldens не изменились.
   - GCC и Clang Release собирают baker/default/disabled/upstream targets; evidence — **0 changed**, compile-disabled smoke успешен. GCC `-Werror=extra` для conditional `uint8_t`/enum исправлен явным приведением без изменения значения; затронутый baker пересобран на всех трёх toolchains.
   - Manifest gate — **1 243 cases**, **2 364 mappings**, **5/5 solutions**, **216 native tests**, source/sanitizer guards и reproducible Decor3 evidence успешны. `AGENTS.md` — **32 496 bytes**, ниже 32 KiB.

6. **Focused native verification.**
   - VS2013 четыре конфигурации и **216 tests** завершены за **7:37.137**; VS2026 committed solution, native tests и applications — за **4:42.652**. Decor3 default/disabled/upstream успешны во всех native configurations.
   - WSL manifest/license — **3:01.002**, whitespace — **0.170 s**. Полный focused gate — **15:20.978**: manifests **1 243 cases**, **5/5 solutions**, registry **104 PASS**, source/sanitizer guards и whitespace успешны.

7. **Завершение этапа и следующий пункт.**
   - Финальный VS2026 build и CTest на дереве публикации — **1 456/1 456**, **49.41 s**. `git diff --check` проходит, root `.obj`/executables/PDB отсутствуют, новые files находятся только в исходниках, документации и committed goldens.
   - **Этапы 5.7.3 и 5.7 завершены в подтверждённом scope.** Следующий пункт — **5.8.1 CSS Box Level 3**: physical margin/padding, mixed length+percentage `calc()`, containing-width resolution и non-negative used padding. Pinned WPT tree `3bffb11377cb204c5ffc5cdd7c071459bbb09422` содержит **106 files**.

## 2026-12-31 — Этап 5.7.2: CSS Text Level 3

1. **Feature 96 и append-only binary model.**
   - Добавлены default-on `ATHENA_TEXT3_ENABLED`, extended feature 96 и independent runtime switch. Compile-off C99 lookup возвращает `NOT_COMPILED`, compile-off layout loader отклоняет package, runtime-off — `UNSUPPORTED_FEATURE`.
   - Section 93 содержит 16-byte computed records: node/declaration, overflow-wrap, word-break, line-break, tab kind/value и zeroed flags. Section 94 содержит 8-byte soft-break records с element/global-glyph indices и zeroed kind/reserved. Старые IDs, strides и two-read ABI не изменены.
   - C99 binary lookup проверяет sorted computed records, ranges и finite tab values. Break validation один раз открывает validated layout view на секцию и проверяет line-break flag, glyph range и element owner без allocation, CSS parsing или shaping cache.

2. **Cascade и wrapping implementation.**
   - Baker получил manifest directive `text3` и property IDs 135–138 для `overflow-wrap`/`word-wrap`, `word-break`, `line-break`, `tab-size`. Реализованы inherit/initial/unset, invalid suppression и duplicate/profile rejection.
   - Для bounded Latin-word profile `normal/keep-all` используют whole-word wrapping. `break-all`, `overflow-wrap:break-word/anywhere`, `word-break:break-word` и `line-break:anywhere` разрешают emergency glyph wrapping только если `white-space` допускает перенос.
   - `nowrap` подавляет emergency wrapping. Inline content ограничивается nearest block container; исправлены double-subtracted padding, shrink-to-fit bounds и восстановление X после пустого inline `<br>`.
   - Preserved U+0009 остаётся отдельным glyph. Advance вычисляется до следующего tab stop от block-content origin: number умножается на block-space advance, absolute length используется напрямую, zero даёт нулевой advance. Поддержан scoped `ch` для monospace fixture; прежние профили без `text3` сохраняют byte-identical layout.
   - Явный HTML5 `<br>` переведён на forced `new_line(0)` и отделён от soft-wrap records. Полный UAX#14, grapheme-cluster shaping, intrinsic min-content и browser-identical system-font metrics не объявляются.

3. **Executable main и upstream evidence.**
   - Case `001242_css3_text` содержит **17 computed records**, **9 soft breaks**, **165 glyphs**, **46 commands / 1 batch / 1 draw call**. Package — **12 160 bytes / 26 sections**, FNV-1a `0x909ABA78`; RGBA FNV-1a `0xD025DBE5`.
   - Main проверяет normal/keep-all overflow, break-all/break-word/anywhere, nowrap, initial/unset/inherit, alias, legacy word-break, number/length/zero/inherit/invalid/em tab stops, malformed records и оба switches. Два invalid manifests отклоняются без output.
   - Upstream `tab-size-integer-001.html` подтверждает один U+0009 и четыре равных space advance: package `0x9ACAC6FC`, 28 sections.
   - Upstream `overflow-wrap-002.html` подтверждает wrapping reference и nowrap без breaks: package `0xB77E5256`, 26 sections.
   - Upstream `word-break-break-all-inline-001.html` подтверждает **6+4 glyphs**, forced `<br>` вне soft-break section: package `0x6BE681CB`, 26 sections и одна soft-break record.
   - Полный `css/css-text` inventory — **3 236 files = 3 supported / 2 039 pending / 1 194 excluded**, tree `098812c1928522272ee644e30dbcb3a2684c8544`, FNV-1a `0xEA56EBF0`. Unexecuted inputs остаются машинно pending; full suite PASS не объявляется.

4. **Brave comparison и интеграция.**
   - Brave **159.1.101.68**, 640×480, DPR 1: **17/17 computed profiles exact**. Geometry — **3 exact / 14 documented deltas**, tab-stop X — **2 exact / 4 reference-font deltas**. Full raster difference — **32 973 channel bytes**, browser-identical text не объявляется.
   - Registry получил четыре новых evidence links и **96 PASS**. Ordered manifest — **1 242 cases**, offline projects — **268/268/335/335/335**, native tests — **213**, offline GUIDs `...0197–0200`.
   - Добавлены C99 default/disabled/upstream runners, CMake corpus, English case/module docs, root/IDE README и `validate_text3`. `tools/text3_evidence.py --check` — **0 changed**; feature registry — **4 380 generated files**, **11 changed** при добавлении links.

5. **Полный VS2026 и регрессионные проверки.**
   - Полный VS2026 Debug build и CTest — **1 452/1 452**, **53.84 s**, включая Text3 default/disabled/upstream/corpus и **1 094 registry tests**. Прежние package/RGBA goldens не изменились.
   - GCC и Clang Release собирают baker/default/disabled/upstream targets; evidence — **0 changed**, compile-disabled smoke успешен. GCC warning о partial aggregate initialization исправлен явным `memset`, затронутый VS2026 target пересобран.
   - Manifest gate — **1 242 cases**, **2 364 mappings**, **5/5 solutions**, **213 native tests**, source/sanitizer guards и reproducible Text3 evidence успешны. `AGENTS.md` — **32 310 bytes**, ниже 32 KiB.

6. **Focused native verification.**
   - VS2013 четыре конфигурации и **213 tests** завершены за **7:56.555**; VS2026 committed solution, native tests и applications — за **3:04.463**. Text3 default/disabled/upstream успешны во всех native configurations.
   - WSL manifest/license — **2:48.900**, whitespace — **0.206 s**. Полный focused gate — **13:50.138**: manifests **1 242 cases**, **5/5 solutions**, registry **96 PASS**, source/sanitizer guards и whitespace успешны.

7. **Завершение этапа и следующий пункт.**
   - Финальный VS2026 build и CTest на дереве публикации — **1 452/1 452**, **53.84 s**. `git diff --check` проходит, root `.obj`/executables/PDB отсутствуют, новые files находятся только в исходниках, документации и committed goldens.
   - **Этап 5.7.2 завершён в подтверждённом scope.** Следующий пункт — **5.7.3 CSS Text Decoration Level 3**: line/style/color, emphasis, underline position и shadows с versioned records и render evidence. Уже закреплены WPT revision `4ad746aa…`, tree `0f12b2aa…`, **747 files** и normative `css-text-decor-3/Overview.bs`.

## 2026-12-31 — Этап 5.7.1: CSS Fonts Level 3

1. **Feature 95 и binary font model.**
   - Добавлены default-on `ATHENA_FONT3_ENABLED`, extended feature 95 и independent runtime switch. Compile-off lookup/package возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Section 91 содержит 16-byte computed records: node/declaration IDs, kerning mode, synthesis bits, requested weight/style, contiguous feature range и zeroed flags. Section 92 содержит 12-byte records: packed big-endian tag, node, value, declaration и zeroed reserved field.
   - Public C99 API выполняет indexed/by-node font и per-tag lookup с binary search и проверкой linked ranges. Existing section IDs/strides и two-read package layout не изменены.

2. **Bounded feature map и CSS-wide behavior.**
   - `font-kerning` поддерживает auto/normal/none, `font-synthesis` — none/weight/style/weight style, `font-feature-settings` — normal и до восьми four-ASCII tags на node с omitted/on/off/integer values.
   - Duplicate tags заменяются последним значением; records сортируются по node/tag. `inherit`, `initial`, `unset` работают для всех трёх properties, low-level `kern` имеет приоритет над `font-kerning`.
   - `font-kerning` добавлен в Conditional Rules lookup, поэтому upstream `@supports` исполняется через общий binary evaluator. Invalid long tag и missing comma отклоняются без output package.

3. **Real advances и synthetic raster.**
   - Reference font содержит bounded `AV`, `To`, `Wa` kerning pairs и one normal face. Enabled pairs получают −1px advance, disabled остаются 8px. **27 pair runs** проверяют все inheritance/override paths.
   - Bold synthesis добавляет 1px pass при разрешённом weight; italic/oblique получает bounded shear при разрешённом style. `synthesis:none` возвращает normal face. Другие tags сохраняются как computed data, но reference font их не выполняет.
   - Исправлены DOM parent ownership для text runs и packed pair representation. Main package — **8 640 bytes / 26 sections**, **45 commands / 1 draw call**, FNV-1a `0xF66DB2B3`, RGBA `0xCEB9E8C5`. D3D11 profile возвращает `UNSUPPORTED_FEATURE`.

4. **WPT, Brave и registry evidence.**
   - Upstream `font-kerning-01.html` исполняет exact green square: **22 commands / 2 draw calls**, package **5 248 bytes**, FNV-1a `0x2E06F6D9`, RGBA `0x82729985`.
   - Полный `css/css-fonts` inventory — **2 539 files = 1 supported / 637 pending / 1 901 excluded**, tree `e2af7218…`, FNV-1a `0x76C84B3C`. Unexecuted inputs остаются pending.
   - Brave **159.1.101.68**, 640×480, DPR 1: **9 computed profiles + 9 geometry exact**. Современный Chromium добавляет `small-caps` в initial `font-synthesis`; это отдельный documented revision delta. Raster delta — **13 185** channel bytes, browser-identical glyph raster не объявляется.
   - Registry получил **3 новых evidence links** и **92 PASS**. Manifest — **1 241 case**, offline solutions — **264/264/331/331/331**, native tests — **210**, evidence generator и registry — **0 changed**.

5. **Полный VS2026 и Release verification.**
   - Финальный VS2026 Debug build и CTest — **1 448/1 448**, **58.78 s**, включая Font3 default/disabled/upstream/corpus и **1 094 registry tests**.
   - GCC Release и Clang Release воспроизводят packages/advances/upstream RGBA с **0 changed** и подтверждают compile-off rejection feature 95.

6. **Focused gate и переход к CSS Text Level 3.**
   - Focused gate — **12:42.615**: VS2013 **6:26.217**, VS2026 **3:14.162**, WSL manifest/license **3:02.046**, whitespace **0.175 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **210 native tests** успешны.
   - VS2013 mixed-declaration error исправлен переносом C declarations в начало loop body. Основной smoke, compile-disabled и upstream smoke проходят во всех native configurations.
   - Финальный manifest подтвердил **1 241 case**, **5/5 committed solutions**, source/sanitizer guards и reproducible Font3 evidence. Feature registry — **4 380 generated files / 0 changed**, **92 PASS**; root `.obj`/executables/PDB отсутствуют, `git diff --check` проходит.
   - **Этап 5.7.1 завершён в подтверждённом scope.** Следующий пункт — **5.7.2 CSS Text Level 3**: line breaking, overflow-wrap, word-break, tab-size и shaping behavior.

## 2026-12-31 — Этап 5.6.3: CSS Borders Level 3 и visual acceptance

1. **Feature 94 и компактные binary records.**
   - Добавлены default-on `ATHENA_BORDER3_ENABLED`, extended feature 94 и independent runtime switch. Compile-off lookup/package возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Section 89 содержит 64-byte radius records: node/declaration IDs, percentage/elliptical flags, восемь used radii, solid-side bits, used border widths и side colors. Section 90 содержит 28-byte shadow records: node/declaration/layer IDs, inset/alpha/currentColor flags, signed offsets, blur, spread и RGBA8.
   - Public C99 API предоставляет indexed/by-node radius lookup и indexed/per-node shadow layers с binary search. Validation проверяет ordering, ranges, flags, dimensions и element ownership; existing IDs/strides не изменены.
   - Новые paint operations используют существующее 32-bit `reserved` только как auxiliary radius index. Старые commands сохраняют zero, ABI и two-read package layout не меняются.

2. **Bounded parser и computed geometry.**
   - Реализованы shorthand и четыре longhands, one/two-value corners, slash elliptical forms, percentages, inherit/initial/unset и uniform scaling переполненных radii. `border-style:none` канонически имеет zero used width.
   - Box-shadow поддерживает до восьми layers, outer/inset, signed offsets, blur, spread, omitted/current colors и CSS-wide defaults. Negative blur и пять length operands отклоняются без output package.
   - Defaulting fixture последовательно исполняет `initial` для обоих properties, `unset` для обоих и `none`; финальные `unset` дают zero radii/no shadow с теми же Brave computed values и RGBA.
   - Padding/content origin/clip учитывает border и padding, inner radii уменьшаются независимо по осям. Для Border3 включён корректный padding-aware box sizing: восемь browser geometry records совпадают exact.
   - GCC Release выявил чтение соседних radii до инициализации при scaling. Разрешение всех восьми значений и расчёт общего scale разделены; MSVC evidence остался **0 changed**, GCC/Clang повторно проверяются.
   - MSVC dispatcher nesting limit устранён объединением шести property lookups в одну плоскую ветку. Signed shadow offsets используют существующий Q4 parser, поэтому отрицательные значения не попадают в color fallback.

3. **Reference paint, batching и clip ownership.**
   - Reference backend вычисляет elliptical signed distance на stack для rounded fill/ring и outer/inner shadows. Blur использует documented linear signed-edge coverage profile; D3D11 возвращает `UNSUPPORTED_FEATURE` для новых procedural operations.
   - Outer shadows расположены под background с knockout исходной формы, inner shadows — над background и под border внутри padding shape. Multiple layers выдаются back-to-front, rounded gradients используют ту же distance mask.
   - Исправлены background-only clip rules: background clip не обрезает outer shadows или rounded border. Для них сохраняется parent nearest clip и отдельная binary validation, старые paint paths остаются byte-identical.
   - Полная сборка выявила unreferenced helper при `ATHENA_BACKGROUND3_ENABLED=0`; совместный compile guard исправлен. Focused Background3-disabled/Border3-default/Border3-disabled tests — **3/3**.
   - Main fixture содержит **12 commands / 10 batches / 10 draw calls**: совместимые outer shadows объединяются. Package — **5 952 bytes / 27 sections**, FNV-1a `0xA7528B02`, RGBA `0xB876ABFF`.

4. **WPT, Brave и combined acceptance.**
   - Byte-exact upstream `box-shadow-border-radius-001.html` исполняет 300px circular silhouette: **2 commands / 2 draw calls**, package **3 456 bytes**, FNV-1a `0x1819C830`, RGBA `0x47A54F45`.
   - `background-clip-padding-box-with-border-radius.html` исполняет два green rounded squares без red: **31 commands / 7 draw calls**, package **9 408 bytes**, FNV-1a `0xA2F36DFD`, RGBA `0xD05E6AE5`.
   - Combined WPT inventory — **1 161 files = 3 supported / 703 pending / 455 excluded**, FNV-1a `0x2506EDD8`. Unexecuted inputs остаются pending.
   - Brave **159.1.101.68**, 640×480, DPR 1: **8 radius/shadow styles exact + 8 geometry exact**, raster delta **5 409** channel bytes. Browser-identical filtering и complete Borders3/full WPT PASS не объявляются.
   - Case `001240_css3_visual_acceptance` объединяет Color3/Background3/Border3: **28 sections**, feature bits **28 672**, ten color records, two background layers, one radius/shadow record, **5 commands / 5 draw calls**. Package **3 200 bytes**, FNV-1a `0x0A6CAC92`, RGBA `0x016FB9C5`.
   - Registry получил **12 новых CSS3 evidence links** и **89 PASS**; остальные properties остаются `IMPLEMENTING`. Offline solutions — **260/260/327/327/327**, native tests — **207**, manifest — **1 240 cases**. Evidence generator и registry — **0 changed**.

5. **Полный VS2026 и Release verification.**
   - Финальный VS2026 Debug build и CTest — **1 444/1 444**, **67.87 s**, включая Border3 default/disabled, два upstream tests, visual acceptance, corpus и **1 094 registry tests**.
   - GCC Release и Clang Release воспроизводят main/upstream/acceptance packages и RGBA с **0 changed**. Compile-off features 93/94 отклоняются корректно; percentage/radius bytes после initialization fix совпадают на всех compilers.

6. **Focused gate и переход к Fonts/Text.**
   - Финальный focused gate — **5:38.818**: VS2013 **2:01.985**, VS2026 **1:03.644**, WSL manifest/license **2:32.997**, whitespace **0.174 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **207 native tests** успешны.
   - Финальный manifest подтвердил **1 240 cases**, **5/5 committed solutions**, source/sanitizer guards и reproducible Border3/acceptance evidence. Feature registry — **4 380 generated files / 0 changed**, **89 PASS**; root `.obj`/executables/PDB отсутствуют, `git diff --check` проходит.
   - **Этап 5.6.3 и родительский 5.6 завершены в подтверждённом scope.** Следующий пункт — **5.7 Fonts/Text/Text Decor**: selection, shaping inputs, spacing, line breaking и decorations.

## 2026-12-31 — Этап 5.6.2: CSS Backgrounds Level 3

1. **Feature 93 и линейный background ABI.**
   - Добавлены default-on `ATHENA_BACKGROUND3_ENABLED`, extended feature 93 и independent runtime switch. Compile-off lookup/package возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Optional section 88 содержит 32-byte records: node/declaration/layer IDs, origin/clip/size/direction lookup values, bit flags, две RGBA8 color stops и explicit dimensions. Public C99 `athena_css3_background_layer_at` и `athena_css3_background_layers` читают records напрямую без CSS parsing/cache.
   - Validation проверяет node/declaration/layer ranges, preorder, known flag mask, origin/clip/size/direction values, explicit dimensions и alpha. Existing section IDs/strides и two-read loader не изменены.
   - Полная сборка выявила unguarded solid helper в compile-off paint validation; вызов помещён под `#if ATHENA_BACKGROUND3_ENABLED`. После исправления default/clip/disabled focused tests проходят **3/3**.

2. **Multiple layers, gradients и clipping.**
   - Baker поддерживает до восьми layers на node, two-stop `linear-gradient()` в направлениях right/bottom/bottom-right/top-right, solid underlay, `background-origin`, `background-clip` и `background-size:auto/cover/contain/explicit`.
   - Color stops используют общий Color3 parser, включая alpha. Properties 123–125 interned вместе с background declaration metadata; combined CSS3 manifest поддерживает необходимый upstream absolute positioning.
   - Solid underlay рисуется первым, gradient commands выдаются в обратном порядке, чтобы первый CSS layer оставался сверху. Origin/content clipping и nearest parent clip используют общий clip index; reference backend исполняет procedural RGBA raster, D3D11 gradient возвращает `UNSUPPORTED_FEATURE`.

3. **WPT, Brave и render evidence.**
   - Case `001238_css3_background`: **26 DOM nodes / 8 rules / 31 declarations / 8 background records**, **5 text runs / 5 glyphs / 13 commands / 12 batches / 12 draw calls**. Шесть gradient layers и два solid underlays; package — **5 184 bytes / 25 sections**, FNV-1a `0xA7B4D956`, RGBA `0x4159829D`.
   - Upstream `background-clip-content-box-001.html` исполняется с exact blue-edge/orange-content checks. Package — **5 952 bytes / 27 sections**, FNV-1a `0x7010A1B4`, RGBA `0xF31E9245`, **25 commands / 3 batches / 3 draw calls**.
   - Полный `css/css-backgrounds` inventory — **1 161 files = 1 supported / 705 pending / 455 excluded**, tree `3aa5ec6e…`, FNV-1a `0xB97AA17F`. Unexecuted inputs остаются pending.
   - Alpha target дополнительно исполняет `background-size:contain` и `linear-gradient(to top right, ...)`, поэтому executable evidence покрывает все четыре direction values и auto/cover/contain/explicit size modes.
   - Brave **159.1.101.68**, 640×480, DPR 1: **6 background image/origin/clip/size/color profiles exact**, включая Chromium serialization `to right top`; raster delta **71 898** channel bytes. Browser-identical pixels и complete Background3/full WPT PASS не объявляются.

4. **Offline integration и deterministic evidence.**
   - Добавлены C99 default/compile-disabled/clip smokes, CMake corpus, committed VS2013–VS2026 projects и native runners. English case README фиксирует supported scope, provenance, exact pass criteria и команды воспроизведения.
   - Manifest gate подтвердил **1 238 cases / 2 364 mappings**, committed solutions **255/255/322/322/322**, **203 VS2013 native tests** и source/sanitizer guards. `tools/background3_evidence.py --check` завершился с **0 changed**; repeated bakes byte-identical, invalid source/manifest/records отклоняются.
   - Feature registry — **1 094 cases / 4 380 generated files / 0 changed**; root `.obj`/executables/PDB отсутствуют, `git diff --check` проходит.

5. **Полный VS2026 и Release verification.**
   - Финальный VS2026 Debug build и CTest — **1 438/1 438**, **52.03 s**, включая Background3 default/disabled/clip/corpus и **1 094 registry tests**.
   - GCC Release и Clang Release повторно воспроизводят main/upstream packages и RGBA с **0 changed**; compile-off executable отклоняет feature 93 и package. Обновлённый contain/top-right fixture проверен на финальном дереве.

6. **Focused gate и переход к Borders Level 3.**
   - Focused gate — **13:30.165**: VS2013 **7:57.570**, VS2026 **3:03.116**, WSL manifest/license **2:29.278**, whitespace **0.186 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **203 native tests** успешны; default/clip/disabled Background3 smokes прошли в каждой конфигурации.
   - Финальный manifest подтвердил **1 238 cases / 2 364 mappings**, **5/5 committed solutions**, source/sanitizer guards и reproducible Background3 evidence. Feature registry — **4 380 generated files / 0 changed**; root `.obj`/executables/PDB отсутствуют, `git diff --check` проходит.
   - **Этап 5.6.2 завершён в подтверждённом scope.** Следующий пункт — **5.6.3 CSS Borders Level 3 и acceptance**: border-radius corners, box shadows, linked WPT/Brave evidence и deterministic package/RGBA compatibility.

## 2026-12-31 — Этап 5.6.1: CSS Color Level 3

1. **Feature 92 и computed color ABI.**
   - Добавлены default-on `ATHENA_CSS_COLOR3_ENABLED`, extended feature 92 и independent runtime switch. Compile-off lookup/package возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Section 87 содержит 16-byte records: node/declaration/property IDs, format, background/alpha bit flags и canonical straight RGBA8. Foreground сортирован перед background для каждого element; C99 `athena_css3_color_record_at` и binary `athena_css3_color` не требуют parsing/cache.
   - Validation проверяет node/property/declaration links, format/flags, strict order и malformed values. Existing sections и двухпроходный loader не изменены.

2. **RGB/HSL conversion и defaulting.**
   - `rgb()`/`rgba()` поддерживают integer и percentage channels с clamping; `hsl()`/`hsla()` — wrapped hue, required percentage saturation/lightness и alpha. Rounding каналов явный `+0.5`; format IDs различают default/hex/RGB/HSL/named/currentColor/transparent.
   - Исправлен optional-percent contract: `%` разрешён и optional для RGB и required только для HSL saturation/lightness. Percentage `50%` даёт 128, alpha 0.5/0.25 — 128/64.
   - `inherit`, `initial`, `unset` работают независимо от Cascade3: foreground `unset` наследует, background `unset` прозрачен. Inherited `currentColor` вычисляется от цвета inheriting element, а не копирует parent background; upstream nested fixture подтверждает green result.
   - Color/property interning вызван при `cascade || color3`, background interning ограничен Color3, поэтому старые Cascade/Selectors/Conditional package hashes остались byte-identical.

3. **WPT, Brave и render evidence.**
   - Case `001237_css3_color`: **47 DOM nodes / 15 rules / 32 declarations / 32 color records / 15 boxes**, **12 text runs / 12 glyphs / 22 commands / 18 batches / 18 draw calls** при существующих clip boundaries. Package — **7 424 bytes / 25 sections**, FNV-1a `0x95BA9302`; RGBA — `0xB0C1F775`.
   - Четыре byte-exact upstream fixtures исполняются: integer RGB, integer RGBA, basic HSL и inherited currentColor. `t425-hsla-basic-a.xht` остаётся pending из-за `em` layout; HSLA покрыт основным fixture.
   - Полный `css/css-color` inventory — **568 files = 4 supported / 344 pending / 220 excluded**, tree `54afdc6e…`, FNV-1a `0x42B8062C`. Modern gamut/mix/light-dark и reference/support/metadata явно классифицированы.
   - Brave 159.1.101.68 при 640×480/DPR 1 подтверждает все **26 foreground/background computed values**. Full raster — **11 682 channel-byte deltas**, browser-identical PASS не объявляется.

4. **Integration и regressions.**
   - Добавлены default/disabled C99 smokes, evidence generator и CTest `athena_css3_color_corpus`; ordered manifest, English case/docs, root/IDE README и `validate_css3_color` обновлены. Offline GUIDs `...0181–0183`; solutions — **251/251/318/318/318**, native tests — **200**, manifest — **1 237 cases / 2 364 mappings**.
   - Исправлены property/declaration interning guards, optional percentages, inherited currentColor и enum/unsigned conditional в C99 lookup. Полный CTest сначала обнаружил изменённые acceptance packages; после ограничения background interning Color3 acceptance и Color3 evidence снова **0 changed**.
   - `AGENTS.md` компактно сокращён до **31 859 bytes** без потери действующих contracts. Complete Color3/Color4 gamut/full WPT/browser-identical PASS не объявляются.

5. **Полный VS2026 и Release verification.**
   - Финальный VS2026 Debug build и CTest — **1 434/1 434**, **48.22 s**, включая Color3 default/disabled/corpus и **1 094 registry tests**.
   - GCC Release и Clang Release воспроизводят Color3 и linked acceptance evidence с **0 changed** и подтверждают compile-off rejection. Repeated bakes deterministic, обе invalid manifests и malformed records отклоняются.

6. **Focused gate и переход к Backgrounds Level 3.**
   - Focused gate — **14:21.171**: VS2013 **7:54.121**, VS2026 **3:39.976**, WSL manifest/license **2:46.895**, whitespace **0.162 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **200 native tests** успешны.
   - Финальный manifest подтвердил **1 237 cases / 2 364 mappings**, **5/5 committed solutions**, complete Color3 и regression acceptance evidence. Feature registry — **4 380 generated files / 0 changed**; root `.obj`/executables отсутствуют, `git diff --check` проходит.
   - **Этап 5.6.1 завершён в подтверждённом scope.** Следующий пункт — **5.6.2 CSS Backgrounds Level 3**: origins/clips/size, multiple images, gradients, linear resource/paint records и atlas batching.

## 2026-12-30 — Этап 5.5.4: Cascade/selectors/conditional acceptance

1. **Единый combined package без нового feature ID.**
   - Case `001236_css3_cascade_acceptance` включает `css-cascade3`, `selectors3` и `conditional3` одновременно. Package содержит sections 84/85/86 с прежними 24/16/18-byte strides и optional bitmap `512+1024+2048=3584`.
   - C99 smoke проверяет два sequential reads, все три record APIs и независимость runtime switches: отключение одного модуля не меняет два других. Existing compile-disabled Cascade3/Selectors3/Conditional3 loaders независимо отклоняют combined package.

2. **Conditional specificity и `all` defaulting.**
   - `section:not(#gamma)[data-value^=prefix]` побеждает поздний `#alpha`: negated ID, attribute и type компоненты дают `(ids=1, classes=1, tags=1)`. `.beta:not(.gamma)` даёт два class components; `#gamma` выполняет `all: initial` перед explicit color.
   - Четыре condition groups владеют rule ranges. Print-only `#delta` suppressed в baked screen layout, но `athena_css3_condition_rule_active` возвращает active для print; unconditional rule активен для обоих media. Dynamic relayout не объявляется.
   - Исправлен innermost owner lookup при одинаковых ranges: более поздняя nested group выбирается перед parent, сохраняя deterministic screen/print results.

3. **Linked WPT и полные inventories.**
   - Три byte-exact upstream inputs исполняются сразу со всеми директивами: cascade `specificity-003.xht` (green/ID/no inline), selectors `attribute-value-selector-001.xht` (green div2/black div1/kind 26), conditional `at-supports-002.html` (green background/four records).
   - Полные classifications не дублируются: linked inventory хранит paths/counts/FNV для cascade **162 = 3/98/61**, selectors **987 = 3/553/431**, conditional **530 = 3/134/393**. Evidence читает каждый linked file и проверяет identity и totals.
   - Unexecuted inputs остаются pending; complete CSS3/full W3C PASS не объявляется.

4. **Binary, Brave и integration evidence.**
   - Package — **4 608 bytes / 28 sections**, FNV-1a `0x8C7BE281`; RGBA — `0x0B827F85`. Содержит **26 DOM nodes / 8 rules / 14 declarations**, **9 cascade + 5 selector + 9 condition records**, **5 text runs / 5 glyphs / 5 commands / 1 batch / 1 draw call**.
   - Brave 159.1.101.68 при 640×480/DPR 1 подтверждает все **5 computed text colors**. Full raster — **1 049 channel-byte deltas**, browser-identical PASS не объявляется.
   - Добавлены acceptance smoke/evidence/CTest, ordered manifest, English case/docs, root/IDE README и `validate_css3_acceptance`. Offline GUID `...0180`; solutions — **248/248/315/315/315**, native tests — **198**, manifest — **1 236 cases / 2 364 mappings**. `AGENTS.md` — **32 753 bytes**, ниже 32 KiB; следующий этап начинается с компактного сокращения перед новыми правилами.

5. **Полный VS2026 и Release verification.**
   - Полный VS2026 Debug build и CTest — **1 431/1 431**, **57.11 s**, включая acceptance smoke/corpus и **1 094 registry tests**.
   - GCC Release и Clang Release воспроизводят combined package, три linked WPT и все compile-disabled rejections с **0 changed**. Manifests и source/sanitizer guards проходят.
   - Complete CSS3, dynamic relayout, full WPT и browser-identical PASS не объявляются.

6. **Focused gate и переход к Color/Backgrounds/Borders.**
   - Focused gate — **5:27.940**: VS2013 **1:54.171**, VS2026 **1:07.377**, WSL manifest/license **2:26.274**, whitespace **0.102 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **198 native tests** успешны.
   - Финальный manifest подтвердил **1 236 cases / 2 364 mappings**, **5/5 committed solutions**, linked CSS3 acceptance evidence и source/sanitizer guards. Feature registry — **4 380 generated files / 0 changed**; root `.obj`/executables отсутствуют, `git diff --check` проходит.
   - **Этап 5.5 завершён в подтверждённом scope.** Следующий пункт — **5.6.1 CSS Color Level 3**: RGB/RGBA/HSL/HSLA, `transparent`/`currentColor`, canonical RGBA8 records и независимые switches. Перед новыми правилами AGENTS требуется компактно сократить, сохранив действующие contracts.

## 2026-12-30 — Этап 5.5.3: CSS Conditional Rules Level 3

1. **Feature 91 и линейный condition ABI.**
   - Добавлены default-on `ATHENA_CONDITIONAL3_ENABLED`, extended feature 91 и independent runtime switch. Compile-off lookup/package возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Section 86 содержит 18-byte records: source/parent IDs, contiguous postfix operation range, contiguous rule range, interned name/value IDs, 8-bit kind и local/effective match bit flags. Старые section/rule IDs и layout ABI не изменены.
   - Public C99 API включает `athena_css3_supports`, `athena_css3_condition_at`, `athena_css3_condition_evaluate` и `athena_css3_condition_rule_active`. Validation проверяет sources, parents, depth <=16, postfix arity/intermediate flags, rule ranges и baked truth.

2. **Nested parser и bounded declaration lookup.**
   - `@media` и `@supports` могут вкладываться друг в друга; parent/effective truth и rule ranges вычисляются во время bake. `@supports` использует iterative shunting-yard: `not` > `and` > `or`, parentheses, declaration leaves и postfix operators с operand/operator stacks <=32.
   - Declaration lookup общий для C99 и baker: `background-color`, `color`, `display`, `height`, `margin`, `position`, `width` с property-specific value validators и CSS-wide keywords. Unknown properties/invalid values возвращают false без allocations/exceptions.
   - Исправлена предварительная граница property identifier: общий `name_byte` допускает `:` для namespaces, поэтому supports scanner теперь явно останавливается на colon. Добавлены nested-parentheses regressions и incomplete-`and` rejection.
   - `athena_css3_condition_rule_active` выбирает innermost owner даже при одинаковых rule ranges и пересчитывает media/supports для нового environment. Dynamic relayout не объявляется.

3. **WPT, Brave и binary/render evidence.**
   - Case `001235_conditional3`: **44 DOM nodes / 13 rules / 18 declarations / 36 condition records / 14 boxes**, **11 text runs / 11 glyphs / 11 commands / 1 batch / 1 draw call**. Package — **6 528 bytes / 25 sections**, FNV-1a `0xE09D783F`; RGBA — `0xDD15C3FD`.
   - Три byte-exact upstream fixtures исполняются: simple `(margin: 0)`, `@supports` в `@media all`, `@media all` в `@supports`; backgrounds green, records 2/4/4. Полный `css/css-conditional` inventory — **530 files = 3 supported / 134 pending / 393 excluded**, tree `a0ee8310…`, FNV-1a `0x7898CBC4`.
   - Brave 159.1.101.68 при 640×480/DPR 1 подтверждает все **11 computed text colors** после nested-parentheses fixture update. Full raster — **2 146 channel-byte deltas**, browser-identical PASS не объявляется.
   - Repeated bakes byte-identical, обе invalid manifests и incomplete condition отклоняются без output, physical preorder валиден. Два sequential C99 reads открывают готовый package без condition parsing.

4. **Integration и документация.**
   - Добавлены default/disabled C99 smokes, evidence generator и CTest `athena_conditional3_corpus`; case `001235` внесён в ordered manifest. `tools/check_manifests.py` проверяет exact records/groups/operations, package/RGBA identities, WPT/Brave scope, inputs и registrations.
   - English case README, `docs/conditional-3.md`, root/IDE README и компактный AGENTS обновлены. Normative `css-conditional-3/Overview.bs` проверен HTTP 200; несуществующий `Overview.html` не используется.
   - Offline projects получили GUIDs `...0177–0179`; committed solutions — **247/247/314/314/314**, native tests — **197**, manifest — **1 235 cases / 2 364 mappings**. `AGENTS.md` — **32 705 bytes**.

5. **Полный VS2026 и Release verification.**
   - Полный VS2026 Debug build и CTest на финальном коде — **1 429/1 429**, **52.03 s**, включая Conditional3 default/disabled/corpus и **1 094 registry tests**.
   - GCC сначала обнаружил два `enum/unsigned` warnings в conditional expressions; обе ветки приведены к `uint8_t`, после чего GCC Release и Clang Release воспроизводят package/evidence с **0 changed** и подтверждают compile-off rejection.
   - Complete Conditional3, advanced media queries, dynamic relayout, full WPT/W3C и browser-identical PASS не объявляются.

6. **Focused gate и следующий пункт.**
   - Focused gate — **13:02.643**: VS2013 **7:35.728**, VS2026 **2:55.567**, WSL manifest/license **2:31.175**, whitespace **0.157 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **197 native tests** успешны.
   - Финальный manifest подтвердил **1 235 cases / 2 364 mappings**, **5/5 committed solutions**, complete Conditional3 evidence и source/sanitizer guards. Feature registry — **4 380 generated files / 0 changed**; root `.obj`/executables отсутствуют, `git diff --check` проходит.
   - **Этап 5.5.3 завершён в подтверждённом scope.** Следующий пункт — **5.5.4 Cascade/selectors/conditional acceptance**: cross-feature conditions, specificity, linked WPT/Brave evidence и compatibility verification.

## 2026-12-30 — Этап 5.5.2: Selectors Level 3

1. **Feature 90 и компактный selector ABI.**
   - Добавлены default-on `ATHENA_SELECTORS3_ENABLED`, extended feature 90 и independent runtime switch. Compile-off lookup/package возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Section 85 содержит 16-byte records: rule/part indices, kind/flags, interned name/value IDs и два signed 16-bit `an+b` arguments. Отдельный record index не сериализуется; `:not` ссылается на непосредственно следующий auxiliary record.
   - Public C99 API `athena_css3_selector_records` и `athena_css3_selector_record_at` использует sorted lookup и проверяет complete section. Строгая validation выполняется за один linear pass: допустимые kinds/flags/names/values, immediate negation links и отсутствие self/orphan links.

2. **Parsing, matching и specificity.**
   - Реализованы 28 record kinds: root/empty, child/type structural pseudo-classes, four nth variants, universal/type/class/ID negation arguments, substring attributes, target и enabled/disabled/checked states. Существующие descendant/child/adjacent combinators используются совместно с CSS3 records.
   - `odd/even`, integer и signed `an+b` хранятся в compact `int16_t` fields. Specificity `:not` определяется аргументом: ID/type/class-or-attribute/universal; CSS2+CSS3 attribute double counting устранён.
   - Исправлено отбрасывание rules из одних attribute/pseudo-class selectors: parser учитывает первый CSS3 record части. Для selector lists добавлены final part-index rebase и rollback CSS3 records при rejected group.
   - Empty prefix/suffix/substring operands никогда не совпадают. Три grouped regressions сохраняют цвет `#third` и имеют part indices 0/1/2; malformed negation self-link отклоняется C99 smoke.

3. **WPT, Brave и binary/render evidence.**
   - Case `001234_selectors3`: **47 DOM nodes / 32 rules / 37 declarations / 36 selector records / 18 boxes**, **9 text runs / 9 glyphs / 9 commands / 1 batch / 1 draw call**. Package — **9 088 bytes / 26 sections**, FNV-1a `0xD3A6B1A4`; RGBA — `0xBBF9BCBD`.
   - Три byte-exact upstream XHTML fixtures исполняются: `[id=div2]`, `[id]`, `div:first-child`; target green и non-target black проверены. Полный `css/CSS2/selectors` inventory — **987 files = 3 supported / 553 pending / 431 excluded**, FNV-1a `0xBE2A1434`.
   - Brave 159.1.101.68 при 640×480/DPR 1 и `#target` fragment повторно захвачен после изменения CSS. Все **9 text + 5 box computed colors** совпадают; full raster — **16 867 channel-byte deltas**, browser-identical PASS не объявляется.
   - Repeated bakes byte-identical, invalid manifest отклоняется без output, physical preorder валиден. Два sequential C99 reads открывают готовый package без parsing/DOM/layout reconstruction.

4. **Integration и документация.**
   - Добавлены default/disabled C99 smokes, evidence generator и CTest `athena_selectors3_corpus`; case `001234` внесён в ordered manifest. `tools/check_manifests.py` проверяет exact counts/hashes, WPT/Brave scope, input identities и registrations.
   - English case README, `docs/selectors-3.md`, root/IDE README и компактный AGENTS обновлены. Normative URL проверен по pinned revision: `selectors-3/Overview.html` существует; неправильный `.bs` URL в документацию не включён.
   - Offline projects получили GUIDs `...0174–0176`; committed solutions — **244/244/311/311/311**, native tests — **195**, manifest — **1 234 cases / 2 364 mappings**. `AGENTS.md` — **32 686 bytes**.

5. **Полный VS2026 и Release verification.**
   - Полный VS2026 Debug build и CTest на финальном коде — **1 426/1 426**, **51.36 s**, включая Selectors3 default/disabled/corpus и **1 094 registry tests**.
   - GCC Release и Clang Release повторно собирают baker/smokes, исполняют три WPT и воспроизводят package/evidence с **0 changed**; compile-off rejection успешен на обоих compilers.
   - Complete Selectors3, dynamic invalidation, full WPT/W3C и browser-identical PASS не объявляются.

6. **Focused gate и следующий пункт.**
   - Focused gate — **11:57.065**: VS2013 **7:02.294**, VS2026 **2:32.459**, WSL manifest/license **2:22.150**, whitespace **0.146 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **195 native tests** успешны.
   - Финальный manifest подтвердил **1 234 cases / 2 364 mappings**, **5/5 committed solutions**, complete Selectors3 evidence и source/sanitizer guards. Feature registry — **4 380 generated files / 0 changed**; root `.obj`/executables отсутствуют, `git diff --check` проходит.
   - **Этап 5.5.2 завершён в подтверждённом scope.** Следующий пункт — **5.5.3 Conditional Rules Level 3**: nested `@media`, linear condition records, iterative `@supports` boolean grammar и deterministic invalidation.

## 2026-12-30 — Этап 5.5.1: CSS Cascading Level 3

1. **Feature 89 и совместимый cascade ABI.**
   - Добавлены default-on `ATHENA_CSS_CASCADE3_ENABLED`, extended feature 89 и independent runtime switch. Compile-off lookup/package возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Section 84 хранит 24-byte winner records: node/rule/declaration/property IDs, ID/class/tag specificity, origin, appearance order, inline/all/CSS-wide flags и compact direction/bidi state. CSS2 origin IDs и numeric values не изменены.
   - CSS3 origin order: UA normal < user normal < author normal < author!important < animation < user!important < UA!important < transition. `athena_css3_cascade_color` проверяет records и использует binary node lookup.

2. **Exact-node inline rules и lexical selector groups.**
   - Inline `style` проходит существующий declaration parser и преобразуется в exact-node rule с HTML/RML source. Priority получает отдельный inline bit после origin/important и перед ID/class/tag specificity. Фиктивный CSS source и runtime reconstruction не нужны.
   - Selector-list splitting учитывает comments, quotes, parentheses и brackets: запятые внутри `specificity = 0,1,0,0` больше не разделяют selector. CSS2 selector matcher доступен CSS3 cascade profile.
   - Inline rules валидируются только при section 84. C99 validation проверяет inline/all/keyword flags, property name, direction/bidi ranges и source/node links.

3. **`all` и исправленные computed-value defects.**
   - Strongest `all` формирует default style и его priorities, затем обычные declarations проходят существующий pipeline. `initial` использует initial values с фактическим parent context, `inherit` — parent computed style с восстановленной parent metadata, `unset` — inherited/initial по свойству.
   - `direction` и `unicode-bidi` исключены из reset; custom-property declarations сохраняются. RTL override проверен порядком глифов `f,e`. `all:inherit` переносит color/background/display/margins, `all:unset` наследует color и сбрасывает non-inherited values.
   - Исправлены profile-independent `color: inherit`, CSS3 `initial/unset`, named colors (`green=0x008000FF`, `blue`, `gray`, `yellow`) и opaque-black normalization. Исправлен string-ID remap для CSS3 property name.

4. **WPT, Brave и integration evidence.**
   - Case `001233_css3_cascade`: **16 records**, **12 text runs / 13 glyphs / 14 commands / 4 draw calls**, package **8 256 bytes / 26 sections**, FNV-1a `0x5F5812FC`, RGBA `0x07B1ED15`.
   - Три upstream WPT fixtures byte-exact: inline specificity, ID против `:first-child`, `color: inherit`. Полный `css/CSS2/cascade` inventory — **162 files = 3 supported / 98 pending / 61 excluded**, FNV-1a `0x6D7CE7B3`.
   - Brave 159.1.101.68 при 640×480/DPR 1 подтверждает **8 author/inline/all colors**. Четыре virtual-origin cases имеют spec-golden deltas; Chromium сбрасывает `unicode-bidi` после `all: initial` как `normal`, Athena сохраняет `override` — зафиксирована одна delta. Full raster — **28 985 channel-byte deltas**, browser-identical PASS не объявляется.
   - Добавлены default/disabled smokes, evidence CTest, English case/docs, root/IDE README и `validate_css3_cascade`. GUIDs `...0171–0173`; committed solutions — **241/241/308/308/308**, native tests — **193**, manifest — **1 233 cases / 2 364 mappings**. `AGENTS.md` — **32 656 bytes**.

5. **Полный VS2026 и regression verification.**
   - Полный VS2026 Debug build и CTest — **1 423/1 423**, **52.78 s**, включая CSS3 default/disabled/corpus и **1 094 registry tests**.
   - Existing CSS2 origins/selectors smokes сохраняют прежнее поведение. Selector comment regression, WPT inline/ID/inherit cases, string remap, malformed records и two-read compile/runtime switches проверены исполняемыми tests.
   - GCC Release и Clang Release воспроизводят package/evidence с **0 changed** и подтверждают compile-off rejection.
   - Complete Cascade3, animation engine, complete selectors, full WPT и browser-identical PASS не объявляются.

6. **Focused gate и следующий пункт.**
   - Focused gate — **12:55.723**: VS2013 **7:06.347**, VS2026 **2:44.805**, WSL manifest/license **3:04.346**, whitespace **0.209 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **193 native tests** успешны.
   - Финальный manifest подтвердил **1 233 cases / 2 364 mappings**, **5/5 committed solutions**, complete CSS3 cascade evidence и source/sanitizer guards. Root `.obj`/executables отсутствуют, `git diff --check` проходит.
   - **Этап 5.5.1 завершён в подтверждённом scope.** Следующий пункт — **5.5.2 Selectors Level 3**: structural pseudo-classes, substring attributes, combinators, selector-list specificity и lookup-based matching.

## 2026-12-30 — Этап 5.4.4: CSS grammar and error recovery acceptance

1. **Feature 88, bounded parser и versioned tree ABI.**
   - Добавлены default-on `ATHENA_CSS_GRAMMAR3_ENABLED`, extended feature 88 и independent runtime switch. Compile-off parse/lookups возвращают `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - `athena_css_parse` поддерживает stylesheet/rule/declaration/component-values modes, caller-owned output, iterative nesting и `OUT_OF_MEMORY` при исчерпании capacity. Рекурсии, hidden allocation и mutable globals отсутствуют.
   - Section 83 хранит 24-byte preorder records: begin/end, parent/first_child/next_sibling/subtree_end, source index, kind и bit flags `SUPPRESSED/RECOVERY/IMPORTANT/QUALIFIED/EMPTY`.

2. **Исправленные parser defects.**
   - Consumed `;`, `}` и EOF передаются из declaration parser в rule loop, поэтому EOF token не запрашивается повторно и не превращается в ложный `END_OF_STREAM`.
   - Open/close сохраняют previous-sibling на уровне родителя и очищают только child level. Nested functions/blocks получают фактического preorder parent вместо outer declaration.
   - Baker перебазирует local parent/child/sibling/subtree indices в package-global indices для каждого CSS source. C99 source views и global `node_at` проверяют границы и отсутствие cross-source links.
   - Отдельный regression test выявил и исправил длину `important`: 9 байт вместо ошибочных 8. Проверены qualified/empty/recovery flags, nested blocks, siblings, empty stylesheet, invalid arguments и capacity.

3. **WPT acceptance и полный inventory.**
   - Добавлены четыре upstream XHTML fixtures из WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`, tree `b390983ed6d7a6cf9064feee4116670169961f77`. Генератор извлекает ровно один inline `<style>` и исполняет CSS через реальный baker.
   - `declaration-001` даёт 5 nodes/1 suppressed error; `blocks-002` — 5 nodes/1 empty qualified rule; `eof-001` — 4 nodes/1 recovered rule; `at-rule-001` — 11 nodes/1 suppressed error/3 valid subsequent rules.
   - Полный `css/CSS2/syntax` inventory содержит **483 files / 319 markup tests = 4 supported / 276 pending / 203 excluded**. Каждая строка имеет Git blob SHA и причину; inventory FNV-1a — `0x326BEC84`. Неисполненные inputs не скрываются и не считаются PASS.

4. **Package, evidence и integration.**
   - Case `001232_css_grammar3` содержит **22 grammar nodes / 4 CSS sources**: **6 qualified rules, 5 declarations, 5 component values, 2 suppressed errors, 1 empty qualified rule, 1 recovered rule**. Package — **4 352 bytes / 26 sections**, FNV-1a `0x0515A180`.
   - Evidence проверяет repeated deterministic bake, invalid manifest без output, physical DOM preorder, tree/sibling integrity, cross-source links, exact WPT node/flag inventories, package/input hashes и two sequential reads. Default/disabled smokes успешны.
   - Добавлены English case README, `docs/css-grammar-3.md`, root/IDE README, manifest registration и `validate_css_grammar3`. Manifest gate — **1 232 cases / 2 364 mappings**, **5/5 solutions**, **191 native registration**.
   - Добавлены disabled implementation/default/disabled smoke projects с GUIDs `...0168–0170`; committed solutions — **238/238/305/305/305**, общий CTest — **1 420**. `AGENTS.md` — **32 677 bytes**, ниже 32 KiB.

5. **Полный VS2026 и upstream identity.**
   - Полный VS2026 Debug build и CTest — **1 420/1 420**, **51.68 s**, включая default/disabled/corpus и **1 094 registry tests**.
   - Byte comparison с downloaded WPT выявил добавленный final LF в `blocks-002`, `eof-001` и `at-rule-001`; LF удалён, все четыре committed XHTML теперь побайтово равны upstream. Input hashes обновлены, CSS extraction/package identity не изменились, evidence повторно даёт **0 changed**.
   - GCC Release и Clang Release собрали baker/default/disabled targets; оба evidence generator runs дают **0 changed**, оба compile-disabled smokes успешны.
   - Complete CSS grammar, nested at-rule grammars, full WPT suite, complete CSS3 и browser-identical rendering PASS не объявляются.

6. **Focused gate и переход к Cascade/Selectors/Conditional.**
   - Focused gate — **13:08.089**: VS2013 **6:57.259**, VS2026 **3:12.108**, WSL manifest/license **2:58.558**, whitespace **0.148 s**. Все четыре VS2013 configurations, VS2026 native solution, applications и **191 native tests** успешны.
   - Финальный manifest подтвердил **1 232 cases / 2 364 mappings**, **5/5 committed solutions**, complete grammar evidence и source/sanitizer guards. Root `.obj`/executables отсутствуют, `git diff --check` проходит.
   - **Этап 5.4 завершён в подтверждённом scope.** Этап 5.5 детализирован: 5.5.1 Cascade3 `all`/defaulting/origins/order, 5.5.2 Selectors3, 5.5.3 Conditional3, 5.5.4 linked acceptance. Следующий пункт — **5.5.1 CSS Cascading Level 3** с parallel records вместо изменения CSS2 ABI.

## 2026-12-30 — Этап 5.4.3: CSS Namespaces and custom identifiers

1. **Feature 87 и shared string model.**
   - Добавлены default-on `ATHENA_CSS_NAMESPACES3_ENABLED`, extended feature 87 и independent runtime switch. Compile-off APIs возвращают `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - `@namespace` принимает optional prefix и quoted/`url()` URI. Prefix/URI проходят общий `intern` и string-ID remap; отдельного строкового хранилища или runtime allocation нет.
   - Duplicate prefix обновляет URI в существующей записи и сохраняет selector links. Unknown named prefixes отклоняются. `*|` и `|` не требуют declarations; default namespace используется для unprefixed selectors при наличии declaration.

2. **Namespace declarations и selector records.**
   - Section 81 хранит 12-byte declarations; section 82 — 12-byte records с rule/part indices, namespace index, local name и bit flags `ANY/EMPTY/LOCAL_WILDCARD/ATTRIBUTE`.
   - C99 `athena_css_namespace`, `athena_css_namespace_uri`, `athena_css_namespace_selectors` и `athena_css_namespace_match` проверяют version/stride/flags/ranges/order и используют direct views/binary lookup. Attribute records не участвуют в type matching.
   - Fixture содержит **5 declarations / 7 selectors**: SVG/default/ext/ab/custom, `svg|rect`, `*|circle`, `|local`, `ext|*`, `[ext|href]`, escaped prefix/local и `--custom|x`.

3. **Identifier decoding и parser regressions.**
   - `namespace_identifier` использует общий CSS Syntax cursor и bounded `scratch_`: hex escapes и optional escape whitespace преобразуются в UTF-8, invalid codepoints — U+FFFD. `a\62→ab`, `th\69 ng→thing`, `--custom` проверены.
   - Исправлены найденные реальные ошибки: no-prefix path восстанавливает cursor и сохраняет обычные selectors; namespace attributes включаются при feature 87; string-ID remap обновляет prefix/URI/local names; escaped whitespace не обрезает local identifier.
   - Duplicate URI `ext` заменяется `ext2` без invalidation. Package — **4 032 bytes / 26 sections**, FNV-1a `0x0CF65D88`. Default и compile-disabled smokes успешны.

4. **Offline projects, evidence и documentation.**
   - Добавлены `athena_implementation_css_namespaces3_disabled_cpp11`, default/disabled smokes и evidence CTest. GUIDs `...0165–0167`; solutions — **235/235/302/302/302**, native tests — **189**, общий CTest — **1 417**.
   - Добавлены English case README, `docs/css-namespaces-3.md`, root/IDE README и `validate_css_namespaces3`. Evidence проверяет repeated bake, оба invalid inputs, preorder, declarations/selectors/URIs/flags, package identity и input hashes.
   - Общий manifest/license gate — **1 231 cases / 2 364 mappings**, **5/5 solutions**, **189 native registrations**. `AGENTS.md` остаётся ниже 32 KiB.

5. **Compiler verification и scope.**
   - Полный VS2026 Debug CTest — **1 417/1 417**, **52.40 s**, включая default/disabled/corpus и **1 094 registry tests**.
   - GCC Release и Clang Release воспроизводят package/evidence с **0 changed** и подтверждают compile-off rejection. Generator повторно даёт **0 changed**.
   - Complete namespace grammar, XML namespace processing и complete CSS3 PASS не объявляются. Следующий пункт — **5.4.4 grammar/error recovery acceptance**.

6. **Focused gate и следующий этап.**
   - Focused gate — **11:22.299**: VS2013 **6:22.515**, VS2026 **2:37.920**, manifest/license **2:21.696**, whitespace **0.156 s**. Все четыре VS2013 configurations, VS2026 solution, applications и **189 native tests** успешны.
   - Hosted CI предыдущего CSS Values `91da9282` завершился **success**. Далее — grammar/error recovery acceptance с linked WPT inputs и явным supported/pending/excluded distribution.

## 2026-12-30 — Этап 5.4.2: CSS Values and Units Level 3

1. **Feature 86 и canonical unit model.**
   - Добавлены default-on `ATHENA_CSS_VALUES3_ENABLED`, extended feature 86 и independent runtime switch. Compile-off parse/evaluate/lookups возвращают `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`.
   - Unit lookup покрывает `cm/mm/q/in/pt/pc/px`, `em/ex/ch/rem`, `vw/vh/vmin/vmax`, `deg/grad/rad/turn`, `s/ms`, `hz/khz` и `dpi/dpcm/dppx`. Length канонизируется в px, angle — deg, time — ms, frequency — Hz, resolution — dpi.
   - `athena_css_value_context_create()` задаёт 16px fonts, 8px ex/ch и 640×480 viewport. Caller может заменить metrics до evaluation. Percentages отделены от plain numbers, keywords `initial/inherit/unset` сохраняют kinds.

2. **Calc RPN и bounded evaluator.**
   - `athena_css_value_parse` использует общий CSS Syntax cursor и caller-owned reverse Polish records. `athena_css_value_evaluate` работает bounded stack, без recursion/allocation/locale.
   - Реализованы precedence `+ - * /`, nested parentheses и unary signs. Addition требует одинаковый kind, multiplication — plain number на одной стороне, division — nonzero plain number справа. Invalid types, malformed expressions и division by zero отклоняются.
   - Девять calc expressions покрывают length, angle, time, frequency, resolution, percentages, precedence, nesting и unary. Standalone проверяет все **26 units**, keywords и error cases.

3. **Versioned declaration-owned section 80.**
   - `athena_css_value_t` занимает **12 bytes**: float number, owner/next RPN indices, kind/unit/flags/reserved. Binary lookup проверяет owner ordering, next links, kinds/units и zero reserved.
   - Baker сохраняет single-value/calc declarations и пропускает multi-value/unknown-unit declarations. Каждый owner получает отдельную RPN chain, без parser/runtime reconstruction после two-read open.
   - Case `001230_css_values3`: **58 records / 38 owners**, package **3 904 bytes / 25 sections**, FNV-1a `0x7C36CF4E`. Все owners находятся по property name и дают те же canonical results, что и standalone.
   - Compile-disabled library отклоняет evaluation и section 80. Runtime-off parse/lookups проверены независимо, отключение feature 85 также блокирует source parse при сохранённом feature 86.

4. **Offline projects, evidence и documentation.**
   - Добавлены `athena_implementation_css_values3_disabled_cpp11`, default/disabled smokes и evidence CTest. GUIDs `...0162–0164`; solutions — **232/232/299/299/299**, native tests — **187**, общий CTest — **1 414**.
   - Добавлены English case README, `docs/css-values-3-units-calc.md`, root/IDE README и `validate_css_values3`. Evidence проверяет repeated deterministic bake, invalid manifest, physical preorder, все owners/results, spec revision, scope и input hashes.
   - Общий manifest/license gate — **1 230 cases / 2 364 mappings**, **5/5 solutions**, **187 native registrations**. `AGENTS.md` остаётся ниже 32 KiB.

5. **Compiler verification.**
   - Полный VS2026 Debug CTest — **1 414/1 414**, **57.65 s**, включая default/disabled/corpus и **1 094 registry tests**.
   - GCC Release и Clang Release воспроизводят package/evidence с **0 changed** и подтверждают compile-off rejection. Generator повторно даёт **0 changed**.
   - Full CSS Values grammar, `min/max/clamp/round/mod` и browser rendering conformance не объявляются.

6. **Focused gate и следующий пункт.**
   - Focused gate — **11:56.244**: VS2013 **6:57.792**, VS2026 **2:38.118**, manifest/license **2:20.183**, whitespace **0.142 s**. Все четыре VS2013 configurations, VS2026 solution, applications и **187 native tests** успешны.
   - Следующий пункт — **5.4.3 Namespaces и custom identifiers**: `@namespace`, prefixes, namespace selectors и identifier edge cases.

## 2026-12-30 — Этап 5.4.1: CSS Syntax Level 3 tokenization

1. **Feature 85, C99 cursor и compact token ABI.**
   - Добавлены default-on `ATHENA_CSS_SYNTAX3_ENABLED`, extended feature 85 и independent runtime switch в `athena_feature_extension_t`. Compile-off APIs возвращают `NOT_COMPILED`, runtime-off cursor initialization — `UNSUPPORTED_FEATURE`.
   - `athena_css_syntax_cursor_init` принимает borrowed `athena_text_view_t`; `athena_css_syntax_next` не выделяет память, не использует locale, recursion или mutable globals. Возвращается один EOF token, затем `ATHENA_STATUS_END_OF_STREAM`.
   - `athena_css_syntax_token_t` занимает **24 bytes**: source offset/size, numeric или Unicode payload, 16-bit unit span/source index, 8-bit kind/flags. Section 79 version 1 хранит linear records, source subview использует binary lookup; validation проверяет kinds/flags/order/ranges/unicode payload.

2. **Все 27 token kinds и краевые случаи.**
   - Реализованы identifiers/functions, at-keyword/hash, string/bad-string, URL/bad-url, delimiters, number/percentage/dimension, unicode-range, whitespace, CDO/CDC, punctuation, comments и EOF.
   - Исправлены найденные tests ошибки: EOF отделён от physical NUL и больше не начинает dimension; quoted `url()` остаётся `FUNCTION url(`; bad-string newline остаётся следующим token; unterminated/bad string unit span сохраняет все content bytes; negative numeric overflow сохраняет `-Infinity`.
   - Numeric flags охватывают integer/exponent, hash ID, string quote, non-ASCII и Unicode suffix. `U+00A0=160..160`, `U+1??=256..511`, `U+100-1FF=256..511`; dimensions содержат 12px и 100em. C99 harness различает helper failure и main failure, поэтому преждевременный success больше невозможен.

3. **Token-only sources и versioned binary package.**
   - `css-syntax3` directive работает для CSS3 profile. `source tokens <path>` регистрирует CSS для tokenization без semantic declaration parsing; это позволяет сериализовать bad-string/bad-url, не требуя принятия их stylesheet parser. Token-only sources исключены из `@import` resolution.
   - Case `001229_css_syntax3_tokens` содержит **97 records**: **84 token-only + 13 normal CSS**, все **27 kinds** и EOF на каждый source. Package — **4 160 bytes / 25 sections**, FNV-1a `0xB800E9A3`.
   - Default smoke проверяет standalone cursor, runtime switch, все kinds/payloads, two sequential reads и binary lookup. Compile-disabled library отклоняет cursor и section 79. Invalid manifest отклоняется без output, physical preorder и repeated deterministic bake успешны.
   - Full stylesheet grammar и exhaustive tokenization/CSS3 conformance не объявляются. Browser comparison не требуется для lexical spec oracle; normal HTML layout остаётся в пакете.

4. **Offline projects, registry и English documentation.**
   - Добавлены `athena_implementation_css_syntax3_disabled_cpp11`, default/disabled smokes и evidence CTest. GUIDs `...0159–0161`; solutions — **229/229/296/296/296**, native tests — **185**, общий CTest — **1 411**.
   - Добавлены English case README, `docs/css-syntax-3-tokens.md`, root/IDE README, `validate_css_syntax3` и manifest entry. Проверяются package identity, all-kind inventory, source partition, spec revision, scope, validation и input hashes.
   - Общий manifest/license gate — **1 229 cases / 2 364 mappings**, **5/5 solutions**, **185 native registrations**. `AGENTS.md` остаётся ниже 32 KiB.

5. **Compiler verification.**
   - Полный VS2026 Debug CTest — **1 411/1 411**, **51.90 s**, включая default/disabled/corpus и **1 094 registry tests**.
   - GCC Release и Clang Release собирают baker/default/disabled targets, воспроизводят package/evidence с **0 changed** и подтверждают compile-off rejection.
   - Добавлены воспроизводимые golden `tokens-v1.athb/.json`, `tokens-manifest.txt`; generator повторно даёт **0 changed**.

6. **Focused gate и следующий пункт.**
   - Focused gate — **12:28.183**: VS2013 **7:02.695**, VS2026 **2:58.903**, manifest/license **2:26.417**, whitespace **0.144 s**. Все четыре VS2013 configurations, VS2026 solution, applications и **185 native tests** успешны.
   - Hosted CI предыдущего CSS2.1 acceptance `34bc89d4` завершился **success**. Следующий пункт — **5.4.2 CSS Values and Units Level 3**: fixed-point absolute/font/viewport units, angles/time/frequency/resolution и calc.

## 2026-12-30 — Этап 5.3.4: CSS2.1 evidence-complete acceptance

1. **Profile-specific registry для 98 properties/11 behaviors.**
   - Добавлены `CSS21_PROPERTY_EVIDENCE`, `CSS21_BEHAVIOR_EVIDENCE` и отдельный `css21_record_evidence`; CSS2.0 map не используется неявно как доказательство CSS2.1. Shared properties сохраняют reviewed CSS1/CSS2 links, а revision-specific display/white-space/paged/aural ведут в `001225`, fonts/lists — в `001226`, captions/generated content — в `001227`.
   - `margin-right` получил явную ссылку на `001201_css1_margins`. `profile_reference`, `profile_status`, `case_status`, generated README/case manifests и `coverage.txt` учитывают CSS2.1; собственный manifest validator получил такое же status propagation.
   - Registry generation изменил **139 files**, stable IDs сохранены. Итог — **77 PASS cases**, **992 IMPLEMENTING**, прежние **25 N/A**; generator повторно даёт **0 changed**.

2. **Семь normative removed-property N/A.**
   - `font-size-adjust`, `font-stretch`, `marker-offset`, `marks`, `page`, `size`, `text-shadow` имеют machine-readable `N/A:removed-from-css2.1`, а не фиктивный rendering PASS.
   - Каждая запись ссылается на CSS2.1 Appendix C: C.2.89 для marker-offset, C.2.91 для page/size/marks, C.2.97 для font-size-adjust/font-stretch и C.2.103 для text-shadow. Executable suppression evidence находится в `001225_css21_delta`.
   - Aggregate validator проверяет полный set, нормативные ссылки и файлы. Evidence-complete CSS2.1 profile не объявляется unrestricted или browser-identical.

3. **Pinned WPT CSS2 inventory и реальные upstream inputs.**
   - Закреплены WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`, `css/CSS2` tree `b390983ed6d7a6cf9064feee4116670169961f77` и historical W3C snapshot 2011-03-23. Git Trees response не truncated и содержит **13 005 files**.
   - `input/wpt-inventory.txt` занимает **1 471 927 bytes**, FNV-1a `0xA1C7B233`, и распределяет каждый файл: **3 SUPPORTED**, **9 302 PENDING**, **3 700 EXCLUDED**. Pending означает not-yet-classified-or-executed; support/reference/metadata exclusions имеют reasons. Скрытых пропусков нет.
   - В репозиторий добавлены три upstream XHTML: caption-side-001/002/003 с сохранёнными elements/attributes/declarations и одним canonical final LF. Inline CSS извлекается из единственного `<style>` для CSS2.1 manifest. `.xht` получил обязательный LF `.gitattributes` и manifest contract.

4. **Исправление duplicate/stale table geometry.**
   - Первый upstream bottom test вычислял `caption-side: bottom`, но выдавал top placement. Диагностический прогон показал два измерения: XHTML/HTML4.01 presentation pass создавал top geometry, CSS2 pass — bottom geometry; sorted binary lookup возвращал первую запись с тем же node index.
   - `html32_push_geometry` теперь выполняет sorted upsert: существующий node заменяется без дополнительной аллокации, новые records вставляются отсортированно. Это соответствует unique-node lookup и устраняет stale first record.
   - Top: `caption_y=80 < cell_y=128`, package **13 760 bytes**, FNV-1a `0xBC2657E6`. Bottom и inherited-bottom: `caption_y=104 > cell_y=96`, packages **13 760/13 824 bytes**, FNV-1a `0x7305F2C8/0xE8900213`. Все имеют **27 sections / 8 delta records** и валидный physical preorder.
   - Старые `001219`, `001225` и `001227` evidence остаются **0 changed**. Temporary diagnostic output удалён перед финальной сборкой.

5. **Verification и публикация evidence.**
   - Полный VS2026 Debug CTest — **1 408/1 408**, **53.14 s**, включая `athena_css21_acceptance_corpus` и **1 094 registry tests**. Native runner/solution counts не изменились: **183 tests**, **226/226/293/293/293 projects**.
   - Общий manifest/license gate — **1 228 cases / 2 364 mappings**, **5/5 solutions**, все contracts и input hashes успешны. VS2026, GCC Release и Clang Release воспроизводят aggregate evidence и три package identities с **0 changed**.
   - Hosted run [`52732832290`](https://github.com/wh1t3lord/athena/actions/runs/52732832290) предыдущего `d9cfcbff` подтвердил FMA fix: **GCC Release success**, AppleClang Release success; остальные completed jobs зелёные; AppleClang Debug отменён до запуска из-за runner capacity и не считается compiler failure.
   - Добавлены English case README, `docs/css-2.1-acceptance.md`, root README и `validate_css21_acceptance` с aggregate/WPT identities, removed N/A, executed geometry, scope и validation checks.

6. **Focused gate и upstream canonicalization check.**
   - Focused gate — **5:00.153**: VS2013 **1:37.754**, VS2026 **1:01.574**, manifest/license **2:20.663**, whitespace **0.141 s**. Все четыре VS2013 configurations, VS2026 solution, applications и **183 native tests** успешны.
   - Побайтовое сравнение с raw upstream подтвердило, что repository inputs отличаются только одним final LF; elements/attributes/declarations идентичны. README/docs/HISTORY явно фиксируют эту canonicalization, package/input FNV относится к проверенной repository form.
   - Следующий пункт — **5.4 CSS Syntax/Values/Naming**: bounded tokenization, units, custom identifiers и error recovery.

## 2026-12-30 — Этап 5.3.3: CSS2.1 tables и generated content

1. **Revision-specific caption cascade.**
   - `html32_measure_table` теперь вычисляет caption style через общий `default_style` → `gather_rules` → `apply_rules` с явными CSS2.0/CSS2.1 profiles. Больше нет отдельного упрощённого caption path, который терял ранее применённый `bottom`.
   - В CSS2.1 removed `left/right` подавляются: `cap-left` получает initial `top`, `cap-right` сохраняет предшествующий valid `bottom`, `cap-top` остаётся обычным top. Section 70 хранит effective side, section 78 — `ATHENA_CSS21_CAPTION_SUPPRESSED` только для двух removed declarations.
   - CSS2.0 comparison из того же source сохраняет `left/right`; прежний `001219_css2_tables` evidence остаётся byte-identical.

2. **Generated marker revision и bounded layout.**
   - CSS2.0 сохраняет `marker-offset: 8px` как signed Q4 `128` и glyph `*` при X `-16`; CSS2.1 игнорирует removed property, записывает zero и размещает glyph при X `-8`.
   - Bottom caption реально участвует в layout: Athena `cap-right y=64`, следующая table начинается с Y `80`, generated marker — Y `120`. Bounded tables имеют height `40` против Brave `36`; browser bottom caption — Y `56`.
   - C99 default smoke проверяет 37 DOM nodes, 8 rules, 19 boxes, 8 runs/glyphs, 44 commands, 12 batches/draw calls, caption flags/sides, marker offsets/codepoint/geometry, two sequential reads и RGBA. Compile-disabled smoke возвращает `NOT_COMPILED` и отклоняет feature 84 при layout open.

3. **Binary, Brave и independent RGBA evidence.**
   - CSS2.1 package — **8 448 bytes / 28 sections**, FNV-1a `0xF93578DF`; CSS2.0 package — **7 360 bytes / 26 sections**, FNV-1a `0x2756A3BF`. Independent RGBA — `0x8C3CF9B5`.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **3/3 computed caption sides exact**, generated marker codepoint exact. Geometry — **17 exact / 15 explicit deltas**, raster — **729 different pixels**. Полный table layout, generated content, browser pixel identity и complete CSS2.1 не объявляются.
   - `tools/css21_table_content_evidence.py` проверяет repeated deterministic bake, invalid manifest, physical preorder, CSS2.0 behavior, Brave metadata/PNG, two-read rendering и reference RGBA. VS2026, GCC Release и Clang Release повторно дают **0 changed**.

4. **Cross-compiler FMA determinism.**
   - Hosted run [`52725158556`](https://github.com/wh1t3lord/athena/actions/runs/52725158556) показал один ULP в GCC Release dotted-outline gap: golden `0x41D2AAAB`, generated `0x41D2AAAA`. Причина — contraction `actual_gap + rect_index * stride` в FMA вместо пошагового IEEE float rounding.
   - Полный перевод в `double` был проверен и отклонён: он менял другие serialized coordinates. В CSS1 border и CSS2 outline сохранён float, а `volatile float advance` фиксирует округление произведения до сложения. Public ABI/binary layout не изменились.
   - GCC/Clang Release и VS2026 теперь воспроизводят CSS2 outline `0x0B8DFF0A`, CSS1 border-style, CSS2 tables и CSS2.1 list/font goldens с **0 changed**. Apple Debug/Release в прежнем hosted run были отменены до запуска из-за runner capacity, поэтому не считаются ни compiler failure, ни подтверждённым PASS.

5. **Registry, offline solutions и документация.**
   - Добавлены case `001227_css21_table_content`, English README, `docs/css-2.1-table-content.md`, root/IDE README и `validate_css21_table_content` с проверками inventory, identities, CSS2.0 comparison, scope, browser и input hashes.
   - Manifests — **1 227 cases / 2 364 mappings**; solutions — **226/226/293/293/293**, native tests — **183**, GUIDs `...0157–0158`. `AGENTS.md` содержит правило explicit float rounding/FMA barriers и занимает менее 32 KiB.
   - Общий manifest/license gate прошёл: **1 227 cases**, **5/5 solutions**, **183 native runner registrations**. Полный VS2026 Debug CTest — **1 407/1 407**, **62.86 s**, включая default/disabled/corpus `001227` и applications.

6. **Focused compiler gate и реальный render output.**
   - Focused gate — **12:03.521**: VS2013 **6:55.694**, VS2026 **2:41.379**, manifest/license **2:26.298**, whitespace **0.132 s**. Все четыре VS2013 configurations, VS2026 solution, applications и **183 native tests** успешны.
   - Committed RGBA дополнительно encoded во temporary PNG и визуально проверен рядом с Brave: caption/cell glyph ordering и bottom placement соответствуют записанным bounded geometry deltas; generated-marker raster delta остаётся явным и не скрывается.
   - Следующий пункт — **5.3.4 CSS2.1 acceptance**: **98 properties/11 behaviors**, семь normative `N/A:removed-from-css2.1` и pinned W3C corpus distribution.

## 2026-12-30 — Этап 5.3.2: CSS2.1 list markers и system fonts

1. **Bounded ordered-list ranges.**
   - `ol start` принимает positive values 1–65535, sibling increments ограничены 65535; invalid string использует первый ordinal. Это позволяет проверить большие диапазоны без тысяч DOM nodes и unbounded памяти.
   - Реализованы decimal-leading-zero, lower/upper Roman, lower Greek, lower/upper Latin и Alpha aliases, Armenian и Georgian. Roman >3999 и Armenian/Georgian >9999 используют decimal fallback. Алфавитные повторы работают через base-24/base-26 lookup, stack digits и numeric tables.
   - Case `001226_css21_list_font` содержит **54 boundary markers**: 9/10, 24/25/26/27, 98/99/100, 999/1000, 3998/3999/4000, 9998/9999/10000, 701/702/703 и invalid start. Каждый marker имеет отдельный executable codepoint oracle.

2. **System-font cascade и independent parent state.**
   - Добавлены `parent_font_family_id` и `parent_system_font_id`, поэтому `font: inherit` восстанавливает inherited keyword после универсального `font-family`. Обычный `font-family` и non-system shorthand сбрасывают keyword, system shorthand использует обычный priority вместо безусловного overwrite.
   - Двенадцать cases проверяют inheritance, longhand reset, ID-versus-class specificity, source order, shorthand/longhand order и invalid shorthand. OS-dependent families сравниваются relationally, без выдуманных универсальных metrics.
   - В Brave `font: caption` имеет line-height 18px, bounded fallback сохраняет явные 16px; это единственный system metric delta, а не скрытое несовпадение.

3. **Executable binary и rendering evidence.**
   - Package — **28 160 bytes / 26 sections**, FNV-1a `0xEB343336`; **85 IDs**, **127 DOM nodes**, **28 rules**, **87 boxes**, **65 runs**, **195 glyphs**, **65 commands**, **1 batch**, **88 delta records**. Independent RGBA — `0xE2B81785`.
   - Brave **159.1.101.68**, 640×900, DPR 1, `fromSurface=true`: **54/54 list-style exact**, **216/216 geometry exact**, **12/12 system cascade exact**, **1 metric delta**, **12 322 raster deltas**. Browser pixel identity и full counter/font metrics не заявляются.
   - C99 default/disabled smoke проверяет все codepoints, system-font IDs, two sequential reads, actual RGBA и compile-off rejection. `tools/css21_list_font_evidence.py` повторно даёт **0 changed**; `001225` compatibility evidence также **0 changed**.

4. **Registry, solutions и manifest contract.**
   - Добавлены English case README, `docs/css-2.1-list-font.md`, root/IDE README и `validate_css21_list_font` в общий manifest gate: package/RGBA/Brave identities, inventory, scope, validation и input hashes.
   - Manifests — **1 226 cases / 2 364 mappings**, solutions — **224/224/291/291/291**, native tests — **181**, `AGENTS.md` — **32 315 bytes**. Полный VS2026 CTest — **1 404/1 404**, **51.56 s**.
   - Negative/reversed starts, unrestricted counter ranges, complete system metrics и complete CSS2.1 не объявляются.

5. **Compiler и hosted diagnostics.**
   - Hosted run `52716962894` выявил GCC `enumerated and non-enumerated type in conditional expression` в nested white-space ternaries. Все enum constants в обоих serializers и display conditional получили fixed-width casts.
   - GCC Debug/Release и Clang Debug успешно собирают baker/list-font/outline targets; все три набора `css21_list_font_evidence.py` и `css2_outline_evidence.py` дают **0 changed**.
   - AppleClang Release показывает outline package mismatch. В `css2_outline_evidence.py` добавлен вывод FNV/size/first differing byte, section/stride/record/record-byte и first text difference. Проверено на реальном modified record и нормальном zero-diff run; golden не подменяется. Следующий hosted run должен дать фактический Apple delta для исправления.
   - Focused gate — **6:00.728**: VS2013 **1:32.381**, VS2026 **1:36.702**, manifest/license **2:51.498**, whitespace **0.128 s**. Все четыре VS2013 configurations, applications и **181 native test** успешны. Manifest gate повторно подтверждает **1 226 cases / 2 364 mappings**, solutions **5/5** и оба CSS2.1-specific contracts.
   - Следующий пункт — **5.3.3 tables/generated content**, затем **5.3.4 acceptance**.

## 2026-12-30 — Этап 5.3.1: CSS2.1 revision delta и executable case 001225

1. **Feature 84 и versioned binary extension.**
   - Добавлены default-on `ATHENA_CSS21_ENABLED`, extended feature `ATHENA_FEATURE_CSS_2_1=84`, independent runtime switch, C99 `athena_css21_delta` и optional section 78 version 1. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет section 78.
   - `athena_css21_delta_t` занимает **12 bytes** и хранит node, system-font string ID, display/white-space/list type, volume/azimuth keywords и bit flags `CAPTION_SUPPRESSED`/`LIST_ITEM`. Existing header/config ABI, прежние IDs и records не изменены.
   - Lookup проверяет sorted unique nodes, string IDs, enum/flag ranges и zero reserved bytes. Default/compile-disabled C99 smoke проверяет malformed/duplicate records, independent switches, rendering и два последовательных открытия с двумя sequential reads каждое.

2. **Общие CSS2 modules и revision-specific behavior.**
   - Все `css2-*` manifest directives принимают CSS2.0 и CSS2.1. Новый `css21` включается только для `css-profile css2.1`; duplicate/unexpected/wrong-profile directives отклоняются без output.
   - Реализованы `inline-block` как atomic inline-level block container, fixed-size flow и empty-box bottom baseline с bounded descent; `pre-wrap` сохраняет пробелы/newlines, `pre-line` сворачивает пробелы и сохраняет newlines. Два блока 40×24 расположены горизонтально, следующий block учитывает line-box height.
   - Неподдерживаемый `display` в CSS2.0 теперь использует обычный invalid-declaration suppression, поэтому один source корректно различает CSS2.0 и CSS2.1. Старые CSS2.0 pages/aural/acceptance goldens остаются byte-identical.

3. **Lists, system fonts, aural и removed declarations.**
   - Добавлены `decimal-leading-zero`, `lower-greek`, `armenian`, `georgian`, `lower-latin`, `upper-latin` в revision-gated longhand/shorthand parsing. Marker formatting использует stack arrays и lookup tables; вторые items дают `02.`, `β.`, `Բ.`, `ბ.`, `b.`, `B.`. Armenian/Georgian выше 9999 используют decimal fallback; unrestricted counter ranges не заявляются.
   - Шесть system-font keywords сохраняются как interned IDs с basic family fallback, без выдуманных OS metrics. `azimuth:leftwards/rightwards` и пять `volume` keywords используют shared aural records; CSS2.0 writer сохраняет reserved field нулевым.
   - CSS2.1 удалённые `speak` values, `caption-side:left/right`, `font-size-adjust`, `font-stretch`, `text-shadow`, `page`, `marker-offset`, `@page size/marks` подавляются. CSS2.0 comparison package сохраняет соответствующие старые значения и не содержит section 78.

4. **Percentage page margins и layout validation.**
   - `@page` margins принимают percentages и unitless zero; percent разрешается по ширине для left/right и высоте для top/bottom. Base/pseudo merging, page-local origin, доступная ширина/высота и auto-width shift используют resolved values. Trailing garbage отклоняется.
   - Main package имеет две страницы 640×480 после удаления `size/marks`. Content rectangles — `(64,395,448,20)` и `(0,0,640,20)`; CSS2.0 comparison сохраняет 200×100 и crop marks.
   - List ownership получил отдельный `ATHENA_CSS21_LIST_ITEM` bit для layout/paint validation без CSS1 display section. CSS1-only text-advance serialization не включается скрыто для CSS2.1.

5. **Case `001225_css21_delta` и доказательства.**
   - Package — **20 160 bytes / 30 sections**, FNV-1a `0x3271D142`; **46 delta records**, **102 DOM nodes**, **37 rules**, **45 boxes**, **51 runs**, **71 glyphs**, **53 commands**, **3 batches**, **2 pages**. Reference RGBA — `0xD62881D5`.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **11 computed exact**, **13 explicit deltas** (три Chromium `speak` extensions, четыре removed font/page properties, шесть host system-font families).
   - **19/20 print-adjusted geometry exact** с одной screen/content-width delta; **9/9 normalized glyph-Y exact**. Raster — **10 099 pixel deltas**, browser pixel identity и unrestricted inline-block/counter/font behavior не заявляются.
   - `tools/css21_delta_evidence.py` проверяет deterministic repeated bake, три negative manifests, CSS2.0 comparison, physical preorder и independent RGBA. Повторный запуск — **0 changed**; CSS2.0 pages/aural/acceptance — также **0 changed**.

6. **Registry, solutions и documentation.**
   - Manifests содержат **1 225 cases / 2 364 mappings**. Пять committed solutions содержат **222/222/289/289/289 projects**, GUIDs `...0152–0154`; VS2013 runner выполняет **179 unique tests** (фактическое число после двух новых executables).
   - Добавлены English case README, `docs/css-2.1-delta.md`, root/IDE README и CMake/native registration. `AGENTS.md` сокращён до **32 320 bytes** и фиксирует scoped CSS2.1 behavior без полного W3C/browser-identical claim.

7. **Compiler и CI verification.**
   - Полный VS2026 Debug CTest — **1 401/1 401**, **64.24 s**, включая default/disabled/corpus и applications. WSL GCC Release — **1 096/1 096 registry tests** и **14/14 CSS2 selector/origin/text/position/sizing/table/content smoke/corpus tests**.
   - Предыдущий hosted run `52701864199` имеет failures в GCC Release и AppleClang Debug/Release, но annotations выбирали последний успешный profiler вместо failing test. Workflow теперь выбирает до трёх реальных failed blocks по `Test Failed.`/`***Failed`; selector проверен на CTest console и `LastTest.log`, без включения последнего passed block.
   - Focused gate — **10:59.850**: VS2013 **6:12.805**, VS2026 **2:15.134**, manifest/license **2:31.742**, whitespace **0.145 s**. Все четыре VS2013 configurations, applications и **179 native tests** успешны.
   - CSS2.1-specific validator проверяет manifest, package/RGBA identities, Brave metadata/PNG, browser/scope/validation contracts, CSS2.0 compatibility, input hashes и CTest registration. Общий manifest gate повторно прошёл **1 225 cases / 2 364 mappings**, solutions **5/5**, evidence generator — **0 changed**, registry generator — **0 changed**.
   - Следующий пункт — **5.3.2 list/font ranges**, затем **5.3.3 tables/generated content** и **5.3.4 acceptance**.

## 2026-12-30 — Этап 5.2.10: CSS2.0 evidence-complete acceptance

1. **104 properties и 11 behavior records.**
   - Aggregate case `001224_css2_acceptance` проверяет наличие executable evidence для всех **104 CSS2.0 properties и 11 behaviors**. **42 shared properties** получили profile-specific links на reviewed CSS1 cases после проверки CSS2.0 behavior deltas; CSS2-specific modules сохранили отдельные cases.
   - Evidence generator отклоняет отсутствующие links/files и проверяет aggregate counts. Registry generation — **0 changed**. Это evidence-complete profile, без заявления полного browser-identical layout, print, speech, nested stacking или typography.

2. **`at-page`: four-side margins и context merging.**
   - `margin` и все longhands поддерживаются в default/named/first/left/right `@page`, включая zero и absolute units. Context хранит Q4 margins и `specified` bits: базовый `@page` заполняет только незаданные поля named/pseudo contexts.
   - Layout применяет margins к X/Y и доступной ширине/высоте. При смене page auto-width пересчитывается, explicit widths сохраняются. Public binary records не изменились, zero-margin package остаётся byte-identical.
   - Три страницы подтверждают **9 geometry checks**: `(40,10,140)`, `(5,5,175)`, `(0,0,200)` для X/Y/width. Margin at-rules, running headers и полный browser print остаются отдельным scope; behavior `at-page` получил linked evidence.

3. **`float-position`: clearance и stacking.**
   - Fixture сочетает relative floats с z-index 1/2, static `clear:both`, absolute sibling z-index 3 и absolute child z-index 4 с float-left parent. Static clear корректно не имеет stacking record.
   - Ожидаемый paint order — `clear → float-left → float-right → absolute → left-child`. Все rectangles и containing blocks совпадают: floats 80×40, clear y=40, absolute child x/y=5/5, sibling=10/10.
   - Package — **4 928 bytes / 28 sections**, FNV-1a `0x4747FDA0`; **20 DOM nodes**, **8 rules**, **8 boxes**, **5 runs/glyphs**, **10 commands/batches/draw calls**. C99 smoke проверяет geometry, five stacking records, parent links, command order, runtime position switch и two sequential reads.

4. **Brave и RGBA evidence.**
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **24/24 geometry components** и **24/24 computed position/float/clear/z-index values exact**, **0 deltas**.
   - Independent RGBA — FNV-1a `0xA7001791`, **395 raster pixel deltas**; browser-identical contours и nested stacking не заявляются. Repeated bake и physical preorder воспроизводятся.
   - Все **104/11 links**, margin geometry и reference raster входят в `tools/css2_acceptance_evidence.py`; evidence — **0 changed**.

5. **Registry, solutions и documentation.**
   - Пять committed solutions содержат **219/219/286/286/286 projects**, GUID `...0151`; native runner выполняет **177 unique VS2013 tests**. Manifests — **1 224 cases / 2 364 mappings**, **5/5 solutions**.
   - Добавлены English `docs/css-2-acceptance.md`, case README, root/IDE README и обновлённые paged-media limits. `AGENTS.md` занимает **32 415 bytes** и фиксирует evidence-complete acceptance.
   - `at-page` и `float-position` получили linked evidence, родительский CSS2.0 пункт отмечен завершённым как documented evidence-complete profile.

6. **Compiler/hosted fixes и verification.**
   - Hosted run [`52696372676`](https://github.com/wh1t3lord/athena/actions/runs/52696372676) предыдущего `82d1c5a3` выявил семь `enumerated and non-enumerated type in conditional expression` ошибок в aural builder у GCC. Все flag ternaries получили fixed-width casts; GCC и Clang Release теперь собирают baker и проходят **4/4 aural/acceptance tests**.
   - Полный VS2026 Debug CTest — **1 398/1 398**, **51.89 s**. Manifest validator подтверждает **1 224 cases**, **177 native tests** и все golden contracts.
   - Focused gate — **4:23.186**: VS2013 **1:38.938**, VS2026 **0:33.729**, manifest/license **2:10.335**, whitespace **0.120 s**. Все четыре VS2013 configurations, applications и manifests успешны.
   - Hosted CI нового SHA проверяется после публикации. Следующий пункт — **5.3 CSS2.1**: box model, positioning, floats, tables, generated content и W3C suite.

## 2026-12-30 — Этап 5.2.9: CSS2 aural computed profile и stress portability

1. **Feature 83 и compact aural records.**
   - Добавлены default-on `ATHENA_CSS2_AURAL_ENABLED`, independent extended runtime switch, optional word `8`, C99 `athena_css2_aural` и section 77 version 1. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет section 77.
   - Каждая 40-byte запись хранит interned voice/play/cue IDs, unsigned Q4 time/frequency/volume, signed Q1 azimuth/elevation, bit flags и packed pitch/rate/spatial keywords, pitch-range/richness/stress и четыре `speak*` значения. Existing header/config ABI и прежние IDs/strides не изменены.
   - C99 lookup проверяет element ownership, sorted unique nodes, string IDs, numeric ranges, keyword/flag agreement и reserved bytes. Matched package не требует aural parsing, allocation или reconstruction.

2. **Все 20 properties и media behavior.**
   - Реализованы `azimuth`, `cue*`, `elevation`, `pause*`, `pitch`, `pitch-range`, `play-during`, `richness`, `speak*`, `speech-rate`, `stress`, `voice-family`, `volume`. Все наследуются и поддерживают explicit `inherit`; `cue` и `pause` раскрываются в longhands через обычные priorities.
   - Angles поддерживают deg/grad/rad, time — ms/s/percent, pitch — Hz/kHz, volume — number/percent/silent. URI atoms интернируются до canonical remap; shorthand URIs получают отдельные stable IDs без source pointers. Invalid units/ranges не заменяют winning declaration.
   - `css2-aural` активирует `@media aural` и `@media speech`, подавляет `@media screen`, сохраняет `@media all`. Прежние packages без directive сохраняют screen path.

3. **Case `001223_css2_aural` и spec/browser evidence.**
   - **29 targets / 32 records** проверяют все keyword families, `azimuth: behind`, составные cue/pause, play auto/none/mix/repeat, parent/child inherit, aural/screen/speech selection и invalid suppression.
   - Package — **14 016 bytes / 25 sections**, FNV-1a `0x7420D11C`; **76 DOM nodes**, **33 rules**, **31 boxes**, **28 runs/glyphs/commands**, **1 batch**. Все **580 computed checks** совпадают с hand-written CSS2 oracle.
   - Brave **159.1.101.68**, 640×640, DPR 1, `fromSurface=true`: **28/29 speak exact**. `media-aural` отличается из-за aural-vs-screen context. Остальные **551 comparisons** по 19 properties пустые в pinned Chromium и задокументированы как unsupported browser values, а не как browser PASS.
   - C99 default/disabled smoke проверяет malformed/duplicate records, independent runtime switches и two sequential reads. Corpus подтверждает deterministic repeated bake, legacy manifest, invalid directive и physical preorder; evidence — **0 changed**. Audio playback и speech-engine conformance не заявляются.

4. **Registry, solutions и documentation.**
   - Все **20 aural properties** и behavior `aural-media` получили profile-specific linked evidence. Общий registry — **1 223 cases / 2 364 mappings**, generation — **0 changed**.
   - Пять committed solutions содержат **218/218/285/285/285 projects**, GUIDs `...014E–150`; native runner выполняет **176 unique VS2013 tests**.
   - Добавлены English case README, `docs/css-2-aural.md`, binary section contract, root/IDE README и все 20 computed fields в `capture_brave.py`. `AGENTS.md` занимает **32 328 bytes** и фиксирует computed-only scope.

5. **Hosted stress diagnosis и portability fix.**
   - Hosted run [`52689551096`](https://github.com/wh1t3lord/athena/actions/runs/52689551096) для `d47ee22b` повторил failures только в GCC Release и AppleClang Debug/Release. Новые annotations локализовали их в `athena_stress_smoke`; остальные **8/11 jobs**, включая manifests, MSVC и sanitizers, успешны.
   - Прежняя task-system фаза создавала 32 коротких `std::thread` подряд. Она заменена на два workers с atomic task indices и independent partial results для всех frames/tasks. Протокол сохраняет **1 024 operations**, **16 frames** и checksum **2 207 944 547 019**, устраняя per-frame thread churn и vector reallocations.
   - VS2026 stress — **10/10**, GCC Release — **5/5**, Clang Release — **5/5** повторных запусков с одинаковым checksum. Прежний `367b918b` также прошёл локальные GCC/Clang full tests, поэтому hosted-only nature failure зафиксирована без ложного compiler claim.
   - GCC/Clang annotations теперь извлекают последний CTest testing block, а не общий хвост log, чтобы будущие failures содержали фактический failing output.

6. **Verification.**
   - Focused CTest — **3/3**, **0.43 s**; полный VS2026 Debug CTest после portability fix — **1 396/1 396**, **48.72 s**. Manifest validator подтверждает **1 223 cases**, **5/5 solutions**, **176 native tests**.
   - Focused gate — **11:23.957**: VS2013 **6:12.244**, VS2026 **2:47.353**, manifest/license **2:24.139**, whitespace **0.157 s**. Все четыре VS2013 configurations, applications и manifests успешны.
   - Hosted CI нового SHA проверяется после публикации. Следующий пункт — **5.2.10 CSS2.0 acceptance**: связать **104 properties / 11 behavior records** с executable evidence и проверить CSS2.0/CSS2.1 deltas.

## 2026-12-30 — Этап 5.2.8: CSS2 bounded paged media

1. **Feature 82 и versioned page model.**
   - Добавлены default-on `ATHENA_CSS2_PAGE_ENABLED`, independent extended runtime switch, optional word `4`, C99 `athena_css2_page_style`, `athena_css2_page_count` и `athena_css2_page`. Compile-off lookups возвращают `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет sections 75/76.
   - Section 75 хранит 12-byte records с node/name/page, packed before/after/inside groups, orphans/widows и reserved bytes. Section 76 хранит 28-byte records с contiguous box/text/glyph/command ranges, dimensions, marks и page-name ID. Existing header/config ABI, IDs и strides не изменены.

2. **`@page`, cascade и bounded fragmentation.**
   - Реализованы default/named/`:first`/`:left`/`:right` contexts (до 16), `size` с absolute units/A4/Letter/orientation, `marks: none/crop/cross`, canonical string remap и named-page transitions.
   - `page`, три `page-break-*`, `orphans`, `widows` используют общий cascade. Три пятибитовые break groups сохраняются независимо; explicit inherit выбирает только свою группу. Left/right parity может создавать blank page; максимум — 16 страниц.
   - Автоматический profile переносит целые direct body-flow blocks, которые помещаются на новой странице, учитывает avoid и `orphans + widows`. Оставшиеся siblings получают page-local Y. Высокий блок с достаточным числом строк остаётся contiguous и может overflow; line-level fragmentation не заявляется.
   - Paint sorting использует page index до stacking order, поэтому каждая страница имеет непрерывный command range. Первая страница независимо rasterized в 200×100 RGBA; page margins/running headers/browser-identical print не заявляются.

3. **Case `001222_css2_pages` и Brave evidence.**
   - Main fixture содержит **17 computed records**, **11 pages / 1 blank**, **41 DOM nodes**, **15 rules**, **16 boxes**, **13 text runs/glyphs**, **26 commands/batches/draw calls**. Package — **7 808 bytes / 26 sections**, FNV-1a `0x749D42C3`; first-page RGBA — `0x17774B35`.
   - Проверены forced before/after, automatic overflow move, named `chapter`, repeated right parity с blank page, inside avoid, inherited after/orphans/widows, empty ranges, malformed records, two sequential reads и independent compile/runtime switches.
   - Brave **159.1.101.68**, 640×640, DPR 1, `fromSurface=true`: **84/84 computed comparisons exact**, **0 deltas**. Screen capture используется только для computed CSS; independent paged RGBA не выдаётся за browser print pixels.
   - Четыре generated packages подтверждают A4 landscape, Letter portrait, inches и pixels. Отдельный **3-page fragmentation fixture** различает sufficient-lines overflow, avoid и orphan/widow threshold. Repeated bake, legacy manifests, malformed size/marks/directive, canonical preorder и registry evidence воспроизводятся с **0 changed**.

4. **Registry, solutions и documentation.**
   - CSS2.0 `page`, `page-break-before/after/inside`, `orphans`, `widows`, `size`, `marks` получили profile-specific linked evidence. Behavior `at-page` остаётся `IMPLEMENTING`, поскольку page margins не входят в реализованный profile.
   - Пять committed solutions содержат **215/215/282/282/282 projects**, GUIDs `...014B–014D`; native runner выполняет **174 unique VS2013 tests**. Manifests — **1 222 cases / 2 364 mappings**, registry generation — **0 changed**.
   - Добавлены English case README, `docs/css-2-paged-media.md`, binary section contract, root/IDE README и computed page fields в `capture_brave.py`. `AGENTS.md` содержит новые limits и занимает **32 464 bytes**.

5. **Verification и hosted diagnostics.**
   - Focused CTest — **3/3**, **3.11 s**; полный VS2026 Debug CTest — **1 393/1 393**, **53.14 s**. Manifest validator подтверждает **1 222 cases**, **5/5 solutions**, **174 native tests**.
   - Focused gate — **12:56.733**: VS2013 **7:16.905**, VS2026 **2:51.899**, manifest/license **2:47.684**, whitespace **0.172 s**. Все четыре VS2013 configurations, applications, 174 native tests и manifests успешны. Текущий GCC Release также прошёл **6/6 outline/page tests**.
   - Hosted run [`52676954413`](https://github.com/wh1t3lord/athena/actions/runs/52676954413) предыдущего `367b918b` завершился с failures в GCC Release и AppleClang Debug/Release test steps. Тот же SHA локально прошёл **GCC 13.3.0 Release 1 389/1 389** с applications и **Clang 20.1.8 Release 1 386/1 386** core tests; причина hosted failure не воспроизвелась.
   - Для следующих runs в `.github/workflows/ci.yml` добавлены failed-test annotations для GCC/Clang: прежний workflow печатал подробный LastTest.log только для MSVC. Hosted status нового SHA проверяется после публикации.

## 2026-12-30 — Этап 5.2.7: CSS2 outline и cursor

1. **Features 80/81 и compact lookups.**
   - Добавлены default-on `ATHENA_CSS2_OUTLINE_ENABLED` и `ATHENA_CSS2_CURSOR_ENABLED`, independent extended runtime switches, optional words `0,3`, C99 `athena_css2_outline` и `athena_css2_cursor`. Compile-off lookups возвращают `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет соответствующие sections.
   - Section 73 хранит 12-byte records с Q4 width, RGBA, style и invert flags. Section 74 хранит 4-byte records с numeric cursor и URI fallback flags. Existing IDs, header и config ABI не изменены.

2. **Outline paint и cursor behavior.**
   - Реализованы все CSS2 outline styles, width keywords/lengths, invert/currentColor/direct color, shorthand/inherit и hidden/zero suppression. C99 `athena_css2_outline_rect` используется baker и runtime validator без зависимости от CSS1 border feature.
   - Outline расширяет только paint geometry; owner boxes и flow не изменяются. Cursor покрывает все 17 CSS2 keywords и `url()` fallback без загрузки native cursor images или OS window dependency.
   - Invert вычисляется в RGBA при bake. Исправлены channel mask, white-backdrop fallback и n/s/se/sw-resize keyword lengths. CSS3 behavior прежних packages не затрагивается.

3. **Case `001221_css2_outline_cursor` и Brave evidence.**
   - Fixture содержит **21 outline records**, **21 cursor records**, **49 DOM nodes**, **19 rules**, **20 boxes**, **16 text runs/glyphs**, **1 306 commands / 21 batches/draw calls**. Package — **49 728 bytes / 26 sections**, FNV-1a `0x0B8DFF0A`; RGBA — `0xED881079`.
   - Проверены все styles, thin/medium/thick/Q4 widths, shorthand/inherit, hidden/zero, URI fallback и independent runtime switches. Malformed records отклоняются, package загружается двумя sequential reads.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **43/51 computed outline exact + 8 CSS2 invert deltas**, **17/17 cursor**, **72/72 geometry**, **16/16 codepoints и glyph-X**, **16 glyph-Y deltas**.
   - Три deltas относятся к explicit invert shorthand, пять — к CSS2 initial `outline-color:invert`, который Chromium заменяет на `currentColor`. Raster — **22 883 pixel deltas**; browser-identical contours не заявляются.

4. **Registry, solutions и documentation.**
   - CSS2.0 `outline`, `outline-width`, `outline-style`, `outline-color`, `cursor` получили linked evidence на `001221`.
   - Пять committed solutions содержат **212/212/279/279/279 projects**, GUIDs `...0148–014A`; native runner выполняет **172 unique VS2013 tests**. Manifests — **1 221 cases / 2 364 mappings**, registry generation и evidence — **0 changed**.
   - Добавлены English case README, `docs/css-2-outline-cursor.md`, binary section contract, root/IDE README и outline/cursor computed fields в `capture_brave.py`.

5. **Verification и CI hotfix.**
   - Focused CTest — **3/3**, полный VS2026 Debug CTest — **1 390/1 390**, **56.50 s**. Manifest validator подтверждает **1 221 cases**, **5/5 solutions**, **172 native tests**.
   - Focused gate — **10:25.810**: VS2013 **5:44.696**, VS2026 **2:24.564**, manifest/license **2:15.567**, whitespace **0.949 s**. Все четыре VS2013 configurations, applications, 172 native tests и manifests успешны.
   - Hosted run [`52669063509`](https://github.com/wh1t3lord/athena/actions/runs/52669063509) для `68a1d1ac` — **11/11 jobs success**. Он подтвердил исправления missing-field-initializers и mixed enum conditional из предыдущего content stage.

## 2026-12-30 — Этап 5.2.6: CSS2 generated content и counters

1. **Feature 79 и versioned generated records.**
   - Добавлены default-on `ATHENA_CSS2_CONTENT_ENABLED`, independent extended runtime switch, optional word `0x8000`, C99 `athena_css2_content` и `athena_css2_counter`. Compile-off lookups возвращают `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет sections 71/72.
   - Section 71 содержит 20-byte records с owner/declaration/rule/pseudo/run ranges и signed-Q4 marker offset. Section 72 содержит 16-byte counter snapshots с update/scope nodes, signed value и declaration-relative name range. Дополнительные strings и pointer fixups не требуются.

2. **Generated content и iterative counters.**
   - Реализованы single/double-colon before/after, strings/escapes, `attr()`, `counter()`, `counters()`, reset/increment, все quote keywords, `none`, `normal`, `inherit`, `display:marker` и `marker-offset`. Pseudo declarations используют существующий specificity/origin priority и не попадают в обычный style элемента.
   - Counter reset создаёт scope, increment обновляет ближайший active counter, subtree exit удаляет expired scope. Сериализуются только изменённые snapshots; `counter()` выбирает nearest value, `counters()` проходит active scopes outer→inner.
   - Generated strings/counters разрешены в existing text/glyph arrays во время bake. Matched loading выполняет два sequential reads без pseudo-DOM construction или runtime content parsing; весь fixture занимает один draw call.

3. **Case `001220_css2_content` и Brave evidence.**
   - Fixture содержит **13 content records**, **9 counter snapshots**, **33 DOM nodes**, **17 rules**, **13 boxes**, **43 text runs**, **63 glyphs**, **43 commands / 1 batch/draw call**. Package — **9 408 bytes / 26 sections**, FNV-1a `0xA8E13BBB`; RGBA — `0x89F5FCE5`.
   - Проверены first/second/third generated strings, final item values 2/3/4, nested values 2/4, fresh marker scope, quote sequence `<Q<<N>>>Q`, suppressed records, after-pass increment и marker `*` с 8px offset.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **13/13 content**, **10/10 counter reset/increment**, **1/1 quotes**, **44/44 geometry**, **63/63 codepoints**. `content:inherit` исправлен по реальному Chromium behavior: используется ordinary parent `content`, а не parent `::before`; child suppressed.
   - Marker offset имеет **1 delta**; direct glyph-X — **2 exact + 5 deltas**, direct glyph-Y — **7 deltas** из-за fallback font/Range metrics. Raster — **4 679 pixel deltas**. Decimal counter style и scoped pseudo behavior не выдаются за полный CSS2 или browser-identical typography.

4. **Registry, solutions и documentation.**
   - CSS2.0 `content`, `counter-increment`, `counter-reset`, `quotes`, `marker-offset` и behaviors `generated-content`, `counters`, `quotes` получили linked evidence на `001220`.
   - Пять committed solutions содержат **209/209/276/276/276 projects**, GUIDs `...0145–0147`; native runner выполняет **170 unique VS2013 tests**. Manifests — **1 220 cases / 2 364 mappings**, registry generation и evidence — **0 changed**.
   - Добавлены English case README, `docs/css-2-generated-content.md`, binary section contract, root/IDE README и pseudo computed fields в `capture_brave.py`. `AGENTS.md` содержит запрет pseudo-DOM и runtime generated construction.

5. **Verification.**
   - Focused CTest — **3/3**, полный VS2026 Debug CTest — **1 387/1 387**, **51.39 s**. Manifest validator подтверждает **1 220 cases**, **5/5 solutions**, **170 native tests**.
   - Focused gate — **10:11.945**: VS2013 **5:43.049**, VS2026 **2:15.683**, manifest/license **2:13.051**, whitespace **0.148 s**. Все четыре VS2013 configurations, applications, 170 native tests и manifests успешны.
   - Hosted run [`52653587052`](https://github.com/wh1t3lord/athena/actions/runs/52653587052) предыдущего `7e7af55c` — **11/11 jobs success**.
   - Hosted run `52668008238` выявил пять GCC/Clang failures: агрегатная инициализация `{0}` section views и mixed enum conditional в content lookup. Views переведены на `memset`, selector branches получили fixed-width casts. WSL GCC и Clang собирают baker/default/disabled targets и проходят **3/3 content tests**; evidence остаётся unchanged.

## 2026-12-30 — Этап 5.2.5: CSS2 tables

1. **Feature 78 и versioned table records.**
   - Добавлены default-on `ATHENA_CSS2_TABLE_ENABLED`, independent extended runtime switch, optional word `0x4000` в section 54 и C99 `athena_css2_table`. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет section 70.
   - Section 70 version 1 содержит 32-byte records с node/parent, source row/column, rowspan/colspan, signed-Q4 spacing, display/border/caption/empty-cell/layout bytes, RGBA/Q4 border data и reserved validation. Существующие IDs, header и config ABI не изменены.

2. **Grid, inheritance и paint.**
   - Реализованы все десять CSS2 table display values, iterative source-order occupancy со spans, ordered thead/tbody/tfoot, separate/collapsed borders, fixed/auto layout и captions top/bottom/left/right. Row groups получают neutral spans; colgroup/col имеют semantic records без layout boxes.
   - `border-collapse`, `border-spacing`, `caption-side` и `empty-cells` наследуются; `table-layout` и `display` — нет. Collapsed layout игнорирует spacing при сохранении computed value. Пустая ячейка с `empty-cells:hide` не создаёт ни background, ни border commands.
   - Paint validator использует table records и правильный layout-box owner. Для CSS2 удалён legacy серый table background; прежние HTML3.2/4.01 presentation paths сохранены.

3. **Case `001219_css2_tables` и Brave evidence.**
   - Fixture содержит **42 table records**, **77 DOM nodes**, **24 rules**, **43 boxes**, **20 text runs/glyphs**, **132 commands / 40 batches/draw calls**. Package — **17 024 bytes / 25 sections**, FNV-1a `0xDC1A6394`; RGBA — `0x41968539`.
   - Проверены separate 48×100, collapsed inline 310×38, fixed-right 210×41, top-auto 200×36, четыре caption positions, source row spans и fixed cell widths. Повторный bake byte-identical, physical preorder валиден, invalid directive отклоняется, legacy package не содержит sections 54/70.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **229/252 computed exact**. **18 deltas** — наследуемые CSS2 `caption-side:left/right`, которые Chromium заменяет на `top`; **5 deltas** — Chromium UA `border-spacing:2px` при CSS initial zero.
   - Geometry: **58/164 exact + 106 deltas**; relative glyph-Y: **20 deltas**; raster: **25 716 pixel deltas**. Ограниченная intrinsic/fixed geometry, font/Range metrics и raster задокументированы без browser-identical или полного CSS2 claims. Evidence воспроизводится с **0 changed files**.

4. **Registry, solutions и documentation.**
   - CSS2.0 `display`, `border-collapse`, `border-spacing`, `caption-side`, `empty-cells`, `table-layout` получили linked evidence на `001219`. Для `display` primary CSS1 manifest сохранён, а generated README и `coverage.txt` содержат отдельную CSS2 profile link.
   - Пять committed solutions содержат **206/206/273/273/273 projects**, GUIDs `...0142–0144`; native runner выполняет **168 unique VS2013 tests**. Manifests — **1 219 cases / 2 364 mappings**, solutions **5/5**, registry generation — **0 changed**.
   - Добавлены English case README, `docs/css-2-tables.md`, binary section contract, root/IDE README и `capture_brave.py` computed fields для пяти table properties. `AGENTS.md` сокращён до **31.6 KiB** с сохранением действующих правил.

5. **Regression analysis и полный CTest.**
   - Первый полный прогон выявил два baker golden failures: CSS2 display defaults ошибочно применялись к CSS3, удаляя два HTML5 boxes и один DOM-mutation glyph. Новые defaults ограничены активным `css2_table_`; `athena_html50_bake_smoke` и `athena_dom_mutation_bake_smoke` снова воспроизводят прежние packages байт-в-байт.
   - Финальный VS2026 Debug CTest — **1 384/1 384**, **46.82 s**. Focused gate — **12:12.872**: VS2013 **6:15.823**, VS2026 **2:34.678**, manifest/license **3:22.171**, whitespace **0.181 s**. Все четыре VS2013 configurations, applications, 168 native tests и manifests успешны.
   - Hosted run [`52636088087`](https://github.com/wh1t3lord/athena/actions/runs/52636088087) предыдущего `a28ffd17` — **11/11 jobs success**, включая MSVC/GCC/Clang/AppleClang Debug/Release и sanitizers.

## 2026-12-30 — Этап 5.2.4: CSS2 sizing constraints

1. **Feature 77 и compact dimension records.**
   - Добавлены default-on `ATHENA_CSS2_SIZING_ENABLED`, independent extended runtime switch и optional word `0x2000` в section 54. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет section 69.
   - Section 69 v1 хранит 18-byte records с четырьмя signed-Q4 values и kind lookup для min-width, max-width, min-height, max-height: auto, length, percentage, none. C99 `athena_css2_sizing` проверяет kinds, nonnegative values, auto/none payloads, reserved fields и duplicates.
   - Старые header/config ABI и package IDs сохранены. Первоначальный static assert исправлен на фактический 18-byte stride с natural alignment 2.

2. **Clamp и cascade.**
   - Clamp выполняется после specified/auto dimension: minimum, maximum, затем повторно minimum, поэтому min выигрывает при конфликте. Percent width использует containing width; percent height требует definite containing height и остаётся undefined для auto-height parent.
   - Auto width ограничивается при создании box, auto height — после измерения содержимого и nested lines. Inline auto width пересчитывается при close. Absolute right/bottom пересчитываются уже после final clamp.
   - `none` сбрасывает maximum. Negative values и invalid `auto` constraint игнорируются без замены winning defaults. Min/max не наследуются по умолчанию, explicit inherit использует parent snapshots.

3. **Float и positioned interaction.**
   - Существующий bounded float/clear parser включён для CSS2 positioning; float flags попадают в layout без добавления CSS1-only binary records. Flow clamp распространяется на CSS2 profile.
   - Исправлен найденный Brave delta: float больше не создаёт лишнюю 16px строку для следующего block. Parent line origin и first-glyph cursor восстанавливаются, поэтому auto-parent и float делят `y=810`, child начинается с `y=826`.
   - Absolute right/bottom ребёнок после clamps имеет 100×40 при `(290,760)`. Inherited child — 150×60. Legacy CSS1 behavior и packages не изменяются.

4. **Case `001218_css2_sizing` и evidence.**
   - Fixture содержит **20 targets**, **27 sizing records**, **73 DOM nodes**, **23 rules**, **26 boxes**, **22 text runs**, **22 glyphs**, **40 commands / 36 draw calls**. Package — **12 736 bytes / 27 sections**, FNV-1a `0xC0D1C391`; RGBA — `0xC008ACE5`.
   - Проверены min-width=120, max-width=120, conflict=180, percent=100, auto width=100, auto height=40, height-percent=250, max-height-percent=100, inherit=150×60, auto-parent-child=100, none/invalid suppression.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **80/80 computed**, **96/96 geometry**, **22/22 normalized glyph-Y**. Все **22 runs** имеют 2px Range offset; raster delta — **2 329**, browser-identical contours/scrollbars не заявляются.
   - C99 default/disabled smoke проверяет records, geometry, malformed records, two sequential reads, runtime opt-out и compile-off. Corpus подтверждает deterministic repeated bake, legacy profile и physical preorder; evidence — **0 differences, 0 changed**.

5. **Registry, solutions и documentation.**
   - Четыре CSS2.0 properties `min-width`, `max-width`, `min-height`, `max-height` получили profile-specific `PASS` и linked evidence на `001218`; отдельные text/positioning cases сохранены.
   - Пять committed solutions содержат **203/203/270/270/270 projects**, GUIDs `...013F–0141`; native runner выполняет **166 unique VS2013 tests**. Manifests — **1 218 cases / 2 364 mappings**, solutions **5/5**.
   - Добавлены English case README, `docs/css-2-sizing.md`, binary section contract, root README и IDE documentation. `capture_brave.py` получил minWidth/maxWidth/minHeight/maxHeight для новых captures.

6. **Verification и hosted status.**
   - Полный VS2026 CTest — **1 381/1 381 за 69.18 s**, включая default/disabled smoke и corpus. Manifests и registry generator — **0 changed**.
   - Финальный focused gate — **12:37.478**: VS2013 **7:02.343**, VS2026 **2:53.984**, manifest/license **2:40.892**, whitespace **0.173 s**. Все четыре VS2013 configurations, applications, 166 native tests и manifests успешны.
   - WSL GCC, GCC ASan/UBSan и Clang собирают baker и выполняют default/disabled sizing smoke. Полная WSL matrix на промежуточном пункте не запускалась.
   - Hosted run для `fb892c50` завершился **11/11 success**, включая GCC Debug/Release/ASan, MSVC, Clang, AppleClang и manifests. Это подтверждает исправление прежних enum conditional failures. Hosted CI нового sizing SHA проверяется после публикации.
   - `git diff --check` проходит, root `.obj/.exe/.pdb` отсутствуют. Следующий пункт — **5.2.5 tables**: display modes, border-collapse/spacing, captions, iterative grid/span placement и batching.

## 2026-12-30 — Этап 5.2.3: CSS2 positioning и stacking

1. **Feature 76 и linear records.**
   - Добавлены default-on `ATHENA_CSS2_POSITION_ENABLED`, independent extended runtime switch и optional word `0x1000` в section 54. Compile-off lookups возвращают `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет sections 67/68.
   - Section 67 v1 хранит 28-byte position records: node/containing links, signed Q4 top/right/bottom/left и clip values, z-index, packed modes и independent specified/percent/clip/z-auto flags. Section 68 v1 хранит 8-byte `{node_index,parent_index,z_index,flags}` records в stable paint order.
   - C99 `athena_css2_position` и `athena_css2_stacking` проверяют mode/flag masks, auto/percent consistency, containing links, z-order и duplicates. Existing header/config ABI и старые section IDs не изменены.

2. **Containing-block и cascade behavior.**
   - Relative сдвигает визуальную геометрию без изменения следующего flow; close_box восстанавливает flow coordinates. Absolute использует nearest positioned ancestor padding box, fixed — viewport. Out-of-flow не вызывает new_line/clear/pending-space mutation.
   - Left/top имеют приоритет над right/bottom в LTR profile. Signed/percent offsets имеют отдельные flags. Parent snapshots покрывают position, offsets, z-index, clip, overflow и visibility `inherit`.
   - Начальный percent parser сначала не выставлял specified bit и давал нулевой left; исправлено до указания владельца offset. `rect()` использует offsets от соответствующих сторон по нормативному CSS2 text, clipping включается только при `overflow != visible`.

3. **Stable stacking, clips и visibility.**
   - Stable insertion order формирует negative z, ordinary/z-auto и increasing positive levels без изменения порядка внутри равного z. Parent context записывается линейно; профиль не заявляет полный nested stacking conformance.
   - Hidden/scroll/auto overflow создают box clips, `rect()` и ancestor intersections вычисляются итеративно и допускают zero area. Runtime `athena_paint_open` повторяет ту же clip validation без allocations.
   - CSS2.0 visibility non-inherited: default child остаётся visible. Hidden/collapse сохраняют layout, но их backgrounds/borders/images/direct text не рисуются; explicitly visible child рисуется. Scrollbar UI и полный nested stacking не заявляются.

4. **Case `001217_css2_position` и Brave evidence.**
   - Fixture содержит **20 targets**, **24 position records**, **12 stacking records**, **59 DOM nodes**, **22 rules**, **23 boxes**, **19 text runs**, **19 glyphs**, **28 commands / 26 batches / 26 draw calls**, **6 clips**. Package — **11 136 bytes / 26 sections**, FNV-1a `0x7F7E05DE`; RGBA — `0x97599795`.
   - Relative 400×60 containing block даёт `(20,10)` и `(350,35)` для absolute children; flow-after остаётся `(0,0)`. Relative визуально `(15,65)` без сдвига следующего flow с `y=80`. Fixed `(500,300)` использует viewport.
   - `rect(5px,20px,15px,10px)` даёт `(30,205,70,20)`. Parent/child inherit clips пересекаются с zero height. Hidden/collapse/inherit-hidden colors отсутствуют в command list.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **179/180 computed exact**, **84/84 geometry**, **19/19 normalized glyph-Y**. Единственный delta — default hidden child: CSS2.0 visible, Chromium hidden. Все **19 runs** имеют 2px Range offset; raster delta — **8 244**, включая fallback glyphs/scrollbar UI.

5. **Registry, solutions и documentation.**
   - Девять CSS2.0 properties `position`, `top`, `right`, `bottom`, `left`, `z-index`, `clip`, `overflow`, `visibility` получили profile-specific `PASS` и ссылки на `001217`; text properties сохраняют отдельный case `001216`.
   - Пять committed solutions содержат **200/200/267/267/267 projects**, GUIDs `...013C–013E`; native runner выполняет **164 unique VS2013 tests**. Manifests — **1 217 cases / 2 364 mappings**, solutions **5/5**.
   - Добавлены English case README, `docs/css-2-position.md`, binary sections, stacking/clip paint notes, root README и IDE documentation. `capture_brave.py` получил position/offset/z/clip/overflow/visibility computed fields для новых captures.

6. **Verification и кросс-компиляторные исправления.**
   - Полный VS2026 CTest — **1 378/1 378 за 49.54 s**, включая default/disabled smoke и corpus. Evidence и registry generator — **0 changed**, deterministic repeated bake, legacy profile, malformed records и physical preorder проверены.
   - Финальный focused gate — **12:24.576**: VS2013 **6:20.919**, VS2026 **3:36.318**, manifest/license **2:27.086**, whitespace **0.173 s**. Все четыре VS2013 configurations, applications, 164 native tests и manifests успешны.
   - Hosted run **52614021211** предыдущего `9373809f` выявил **3 GCC failures** (Debug/Release/ASan) из-за enum/non-enum conditional expressions и одну AppleClang Release infrastructure cancellation. Public annotations дали точные строки; добавлены fixed-width casts. Новые enum conditionals и unbraced CHECK calls также исправлены до публикации.
   - WSL GCC baker и positioning default/disabled smoke успешны; GCC ASan/UBSan и Clang checks успешны. Полная WSL matrix на этом промежуточном пункте не запускалась; hosted CI нового SHA проверяется после публикации.
   - `git diff --check` проходит, root `.obj/.exe/.pdb` отсутствуют. Следующий пункт — **5.2.4 sizing constraints**: min/max width/height, auto/percent/inherit и взаимодействие с box/float/positioned geometry.

## 2026-12-30 — Этап 5.2.2: CSS2 fonts и international text

1. **Feature 75 и append-only records.**
   - Добавлены default-on `ATHENA_CSS2_TEXT_ENABLED`, independent extended runtime switch и optional word `0x0800` в section 54. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled semantic/layout opening отклоняет sections 65/66.
   - Section 65 v1 хранит 8-byte `{node_index, font_size_adjust_q8, font_stretch, direction, unicode_bidi, reserved}` records. Section 66 v1 хранит 16-byte `{color, node_index, shadow_index, x_q4, y_q4, blur_q4, reserved}` records с signed Q4 offsets и nonnegative blur.
   - C99 `athena_css2_text_style` и `athena_css2_text_shadow` проверяют element ownership, ranges, reserved fields и duplicates. Старые header/config ABI, numeric IDs и package layouts не изменены.

2. **Cascade и bounded parser.**
   - `font-size-adjust` использует unsigned Q8 и sentinel `0xFFFF` для none. Absolute font-stretch keywords покрыты lookup; отдельные ordered narrower/wider tables правильно проходят через normal: normal→semi-condensed и normal→semi-expanded, с clamp на ultra-condensed/ultra-expanded.
   - `font-size-adjust`, `font-stretch`, `text-shadow` и `direction` наследуются; `unicode-bidi` по CSS2 не наследуется сам, но поддерживает explicit inherit. Parent snapshots отделены от declarations текущего элемента, включая frozen parent shadow list.
   - Shadow parser принимает color до или после 2–3 lengths, signed offsets, максимум два records и отклоняет negative blur, лишние lengths/colors и malformed comma forms. Первый сборочный `/WX` дефект `size_t`→`uint32_t` исправлен явным bounded cast.

3. **Layout и paint validation.**
   - Текстовые узлы получают direction/unicode-bidi родительского frame; RTL start alignment и whole-word override работают с precomputed codepoints. Embed сохраняет logical order, override меняет порядок внутри bounded word; полный UAX#9, shaping, mirroring и mixed-direction runs не заявляются.
   - Положительный blur использует документированную 3×3 repeated-glyph approximation вместо первоначального ошибочного 5×5 path. Оригинальный run и 14 shadow commands входят в один compatible batch/draw call.
   - `athena_paint_open` теперь принимает только original text или команду, точно соответствующую section 66 color/Q4 offset; произвольные shadow coordinates/colors отклоняются. Helper имеет полный compile guard для minimal feature configurations.

4. **Case `001216_css2_text` и browser evidence.**
   - Fixture содержит **17 targets**, **21 style records**, **6 shadow records**, **54 DOM nodes**, **18 rules**, **20 boxes**, **17 text runs**, **21 glyphs**, **31 commands / 1 batch / 1 draw call**. Package — **8 576 bytes / 26 sections**, FNV-1a `0x78EEB498`; reference RGBA — `0x69E56AC5`.
   - Проверены explicit/default inheritance, relative stretch от expanded/ultra-condensed/normal, color-before/after-length, two-shadow list, negative-blur suppression, RTL default/inherit и non-inherited bidi. Default/disabled C99 smoke проверяет все records/commands, malformed payloads, two sequential reads, runtime opt-out и compile-off.
   - Brave Browser **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **65 computed-style exact**, **72/72 geometry components**, **19 normalized glyph-Y/codepoint checks**. Современный Chromium использует inherited relative stretch и `isolate` для CSS2 normal/override, поэтому **20 revision deltas** и **2 outer override codepoint deltas** сохранены как explicit CSS2 spec goldens.
   - Все **17 runs** имеют 2px Range-to-line-box offset. Raster comparison — **4 032 different pixels**; browser-identical font contours и Gaussian blur не заявляются. Evidence generator подтверждает **0 differences, 0 changed**, deterministic repeated bake, physical preorder, legacy profile и invalid directive.

5. **Registry, offline solutions и документация.**
   - Пять CSS2.0 properties `font-size-adjust`, `font-stretch`, `text-shadow`, `direction`, `unicode-bidi` получили profile-specific `PASS` и linked evidence. Generator и independent validator используют один CSS2-aware status predicate; найденный CSS1-only mismatch устранён.
   - Пять committed solutions содержат **197/197/264/264/264 projects**, GUIDs `...0139–013B`; native runner выполняет **162 unique VS2013 tests**. Заодно материализованы ранее определённые selector/origin projects, отсутствовавшие в старых `.sln` на диске.
   - Добавлены English case README, `docs/css-2-text.md`, binary section contract, paint validation note, root README и IDE documentation. `capture_brave.py` собирает fontSizeAdjust/fontStretch/textShadow/direction/unicodeBidi для новых captures без изменения старых golden metadata.

6. **Фактическая verification.**
   - Полная VS2026 сборка и CTest — **1 375/1 375 за 52.18 s**, включая default/disabled smoke и CSS2 text corpus. Первый focused preflight собрал VS2013/VS2026 без compiler errors, но остановился на CSS1-only registry predicate; после исправления и расширения normal-stretch fixture все проверки повторены.
   - Финальный focused gate — **11:17.088**: VS2013 **6:12.552**, VS2026 **2:42.803**, manifest/license **2:21.511**, whitespace **0.156 s**. Все четыре VS2013 configurations, applications, 162 native tests, 5/5 solutions и **1 216 cases / 2 364 mappings** успешны.
   - `git diff --check` проходит, root `.obj/.exe/.pdb` отсутствуют. Полная WSL/compiler matrix на этом промежуточном пункте по cadence не запускалась.

7. **Hosted результат предыдущего этапа и переход.**
   - Для `7b0b3c17` run **52594349424** завершился с **10/11 success, 0 failures**: MSVC/GCC/Clang/AppleClang Release, manifests и sanitizers успешны; AppleClang Debug отменён инфраструктурой. Hosted checks нового CSS2 text SHA проверяются после публикации.
   - Следующий пункт — **5.2.3 positioning и stacking**: position/offsets, z-index, clip/overflow/visibility, containing blocks и linear stacking records.

## 2026-12-29 — Этап 5.2.1.2: CSS2 cascade origins

1. **Feature 74 и origin records.**
   - Добавлены default-on `ATHENA_CSS2_CASCADE_ORIGINS_ENABLED`, independent extended runtime switch и optional section 64 v1 с 16-byte `{node_index, rule_index, declaration_index, ids, classes, tags, flags, origin}` records. Section 54 содержит optional word `0x0400`.
   - Origins: UA normal, user normal, author normal, author important, user important и UA important. C99 `athena_css2_cascade_origin` валидирует element ownership, origin range, declaration range, important flags и duplicates. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled layout отклоняет section 64.
   - `source-origin ua|user|author|ua-important` — bake-local directives для последующих sources; начальный origin по умолчанию author normal. Source origin сохраняется через canonical source ordering и iterative import graph.

2. **Priority и specificity.**
   - Priority сравнивает origin rank перед important и ID/class/tag specificity: UA normal < user normal < author normal < author important < user important < UA important. Внутри origin используется существующий specificity/source-order lookup.
   - Computed style сохраняет winning origin, declaration и specificity. Matched binary load не выполняет CSS parsing или origin resolution. Legacy priorities с origin zero сохраняют прежнее поведение.
   - Исправлен relation-aware candidate path из 5.2.1.1: `div#specificity` проверяется на настоящем `div`, поэтому tag+ID действительно выигрывает у ID-only rule с `tags=1`.

3. **Nine targets и deterministic package.**
   - Case `001215_css2_cascade_origins` содержит **9 targets**, **13 origin records**, **38 DOM nodes**, **21 rules**, **12 boxes**, **9 text runs**, **9 glyphs**, **9 commands / 1 batch / 1 draw call**. Package — **6 336 bytes / 26 sections**.
   - Normal использует author normal `#010203`; important/user-important — user important `#1f2021`; order/ua-important — UA important `#28292a`/`#2b2c2d`, причём UA important outranks user important. Import/media/recovery используют author normal.
   - Package FNV-1a — `0x1819B2C0`, reference RGBA — `0xC163263D`. Raster comparison — **1 884 different pixels**, browser-identical contours не заявляются.

4. **Author и spec-golden evidence.**
   - Brave Browser **159.1.101.68** при 640×480, DPR 1 видит только author stylesheet. `normal`, `specificity`, `import-order`, `media`, `invalid-recovery` — **5 exact comparisons**.
   - Остальные **4 origin ranks** — explicit CSS2 spec goldens; author-only colors сохранены как deltas и не выдаются за user/UA origins. Все **40 rectangle components** и **9 normalized glyph-Y/codepoint checks** совпадают.
   - Все девять Range measurements имеют 2px font-leading offset, зафиксированный как `range_y_offsets=9`. Default/disabled smoke проверяет malformed records, runtime switches, two reads и compile-off. Corpus — repeated bake, physical preorder, invalid directive и legacy profile.
   - Evidence — **0 differences, 0 changed**. Source guard обнаружил unbraced CHECK body в новом smoke; braces добавлены до интеграции.

5. **Registry и offline integration.**
   - Behaviors `cascade-important`, `at-import`, `at-media` получили CSS2.0-specific `PASS` и linked evidence. Общий CSS2.0 остаётся `IMPLEMENTING`.
   - Пять committed solutions содержат **194/194/261/261/261 projects**, GUIDs `...0136–0138`; native runner выполняет **160 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 215 cases / 2 364 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-2-cascade-origins.md`, `docs/binary-format.md`, root README и IDE documentation.

6. **Полная VS2026 verification.**
   - Полная VS2026 сборка и CTest прошли **1 372/1 372 за 57.98 s**. Все три новых origin tests, 1 094 registry tests и прежние goldens зелёные.
   - `athena_css2_origins_corpus` завершился за **0.99 s**, default/disabled smoke подтвердили records, origin order, runtime opt-out и reference RGBA.

7. **Focused verification и следующий пункт.**
   - Итоговый focused gate завершился успешно за **12:01.529**: VS2013 **6:27.715**, VS2026 **2:46.696**, manifest/license **2:46.930**, whitespace **0.173 s**. Все четыре VS2013 configurations, VS2026 applications, 160 native tests, offline solutions и manifests успешны.
   - Повторные evidence и `git diff --check` проходят. Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; hosted CI проверяется на опубликованном SHA.
   - Следующий этап — **5.2.2 fonts и international text**: `font-size-adjust`, `font-stretch`, `text-shadow`, `direction`, `unicode-bidi` и bounded text layout.

## 2026-12-29 — Этап 5.2.1.1: CSS2 selectors и deterministic pseudo states

1. **Feature 73 и append-only binary records.**
   - Добавлены default-on `ATHENA_CSS2_SELECTORS_ENABLED`, independent extended runtime switch и optional section 63 v1 с 12-byte `{rule_index, part_index, name_id, value_id, kind, reserved}` records. Section 54 содержит optional word `0x0200`.
   - Presence использует invalid value ID, language records — invalid name ID. Empty quoted values используют shared empty string record. C99 `athena_css2_selector_attribute` валидирует rule/part ownership, kinds, strings и ordinal; compile-off возвращает `NOT_COMPILED`, compile-disabled layout отклоняет section 63.
   - Section 63 записывается и при нулевом числе records, поэтому runtime opt-out однозначно отклоняет package. Старые 16-byte selector parts, config/header ABI и CSS1 packages сохранены.

2. **Bounded parser и selector relations.**
   - Реализованы `[name]`, `[name=value]`, `[name~=value]`, `[name|=value]`, quoted/unquoted/empty values, `>`, `+`, `:first-child`, `:lang(...)`, `:hover`, `:focus`. Attribute names используют lowercase HTML lookup, values — shared interned strings.
   - Relation flags хранятся на правом simple selector, как и прежний `DESCENDANT_BEFORE`. Child использует direct parent, adjacent — previous element sibling, descendant — iterative ancestor lookup. `first-child` игнорирует non-element nodes, lang ищет nearest `lang` ancestor.
   - Attribute selectors и каждый pseudo-class учитываются в class-level specificity. CSS2 attribute records проходят final string remap. Recovery откатывает parts/classes/lookups и CSS2 attributes; invalid rule не мешает следующему valid declaration.
   - `selector-hover` и `selector-focus` — per-element bake-local directives без mutable global state. Escape forms вне текущего subset явно отклоняются.

3. **Две deterministic package variants.**
   - Case `001214_css2_selectors` содержит **22 targets**, **9 selector records**, **80 DOM nodes**, **23 valid rules**, **26 boxes**, **22 text runs**, **22 glyphs**, **22 commands / 1 batch / 1 draw call**. Каждый package — **10 432 bytes / 25 sections**.
   - Package FNV-1a: idle `0xB6B8B41F`, active `0x1DA84646`. RGBA FNV-1a: `0xD3386AB5` и `0xAB7D82CD`. Raster comparison — **16 079 different pixels** across two captures; browser-identical contours не заявляются.
   - Все **44 computed colors**, **192 total rectangle components (96 per variant)** и **44 normalized glyph-Y/codepoint checks** совпадают с Brave Browser **159.1.101.68** при 640×480, DPR 1, `fromSurface=true`. Active capture выполняет real focus и mouse hover.
   - Raw Range Y отличается от line-box origin на 2px из-за font leading во всех 44 measurements; это записано отдельным `range_y_offsets=44`, а glyph-Y сравнивается после явной normalization, без подмены метрик.

4. **C99 API и executable evidence.**
   - Default/disabled smoke проверяет все records, colors, negative cases, malformed reserved fields, ordinal errors, two reads, runtime opt-out и compile-off `NOT_COMPILED`. Corpus проверяет repeated bake, physical preorder, reference RGBA, invalid directive и legacy profile без sections 54/63.
   - `tools/css2_selectors_evidence.py --check` — **0 differences, 0 changed**. `tools/check_manifests.py` независимо проверяет package/RGBA/browser hashes, inputs, scope и CTest registration.
   - Для quoted `:lang("fr")` Brave не применял rule в исходном fixture; тест использует unquoted `:lang(fr)`, а quoted empty/attribute values проверяются отдельно. Общий checker поймал первичный hardcoded-summary mismatch, после чего evidence был исправлен на фактические значения.

5. **Registry и offline integration.**
   - Behavior cases `000071_attribute-selectors` и `000078_selector-combinators` получили CSS2.0-specific `PASS` и linked evidence; overall CSS2.0 остаётся `IMPLEMENTING`. Добавлены manual mappings для dynamic pseudo classes.
   - Пять committed solutions содержат **191/191/258/258/258 projects**, GUIDs `...0133–0135`; native runner выполняет **158 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 214 cases / 2 361 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-2-selectors.md`, обновлённые `docs/binary-format.md`, root README и IDE documentation.

6. **Полная VS2026 verification.**
   - Полная VS2026 сборка и CTest прошли **1 369/1 369 за 104.78 s**. Все три новых CSS2 selector tests, 1 094 registry tests и прежние goldens зелёные.
   - `athena_css2_selectors_corpus` завершился за **11.48 s**, default/disabled smoke и две deterministic package/RGBA variants подтверждены на итоговом дереве.

7. **Предыдущий hosted результат.**
   - Для CSS1 acceptance `0d6e1689` hosted run **52569107479** завершился с **9/11 success и 0 failures**: MSVC/GCC/Clang Debug/Release, ASan/UBSan и manifests успешны; обе AppleClang jobs отменены инфраструктурой. Macro braces и binary RGBA fixes подтверждены.
   - Для CSS2 selectors `dce52385` hosted run **52586066236** завершился с **10/11 success и 0 failures**; только AppleClang Release отменён инфраструктурой. Дубликаты `idle.rgba` и `active.rgba` удалены отдельным cleanup commit, версионные golden outputs сохранены.

8. **Focused verification и следующий пункт.**
   - Итоговый focused gate завершился успешно за **20:26.717**: VS2013 **14:03.821**, VS2026 **3:49.993**, manifest/license **2:32.696**, whitespace **0.168 s**. Все четыре VS2013 configurations, VS2026 applications, 158 native tests, offline solutions и manifests успешны.
   - Повторные evidence и `git diff --check` проходят. Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; hosted CI проверяется на опубликованном SHA.
   - Следующий пункт — **5.2.1.2 cascade origins**: author/user/UA important order, iterative imports/media и revision-specific specificity с отдельным executable case.

## 2026-12-29 — Этап 5.1.24.4: CSS1 acceptance и profile evidence registry

1. **Полный normative inventory.**
   - Проверен pinned CSS1 revised 11 Apr 2008 inventory: **53 properties** и **6 behavior-only requirements**. Все они связаны с **23 focused executable cases** `001190–001212` через единый lookup в `tools/generate_feature_registry.py`.
   - Создано **59 profile-specific registry mappings**: 53 property rows и six behavior rows. Каждая CSS1 baseline row получила `PASS` и `SPEC_GOLDEN` reference на реальный focused JSON.
   - Поведенческие cases `000062–000067` получили overall `PASS`, поскольку CSS1 — их единственный profile. Multi-profile property cases сохраняют overall `IMPLEMENTING`, пока другие CSS revisions не имеют собственного evidence; CSS1 `PASS` не распространяется на CSS2/CSS3.

2. **Generated case evidence links.**
   - Registry generator записывает `evidence_case` и `evidence` в affected `case.txt`, добавляет profile-specific references в `coverage.txt` и English README. Generator обновил **121 файл**, повторный `--check` — **0 changed** для **1 094 cases / 4 380 generated files**.
   - `tools/check_manifests.py` проверяет CSS1 evidence fields и per-profile statuses независимо от overall case status. PASS без существующего safe evidence по-прежнему отклоняется.
   - Старые IDs, directories, inputs и FNV hashes не изменены; общий registry содержит **2 205 baseline mappings** без скрытого дублирования focused tests.

3. **Case `001213_css1_acceptance` и executable aggregate.**
   - Добавлены English case README, `docs/css-1-acceptance.md`, deterministic `acceptance-v1.json` и `acceptance-manifest.txt`. `athena_css1_acceptance_corpus` зарегистрирован в CTest без нового native project или повторного behavioral run.
   - `tools/css1_acceptance_evidence.py` проверяет точный property/behavior inventory, **59 registry links**, **55 focused CSS1 mappings**, **23 focused JSON**, `status=PASS`, zero supported/browser unexpected differences, deterministic repeated bake и physical preorder.
   - Aggregate заново генерирует registry outputs in memory и сравнивает их с committed files. Evidence FNV-1a — `0x1B3A724E`; повторный `--check` — **0 differences, 0 changed**.

4. **Исправлена стандартная атрибуция border longhands.**
   - Восемь `border-{side}-color` и `border-{side}-style` longhands не входят в pinned 53-property CSS1 inventory. Их focused mappings переведены из CSS1 в CSS Backgrounds 3 на pinned `csswg-drafts` revision с normative `#border-color`/`#border-style` anchors.
   - Реализация и cases `001204/001205` не изменены; эти forms сохранены как later-profile regression coverage и не увеличивают CSS1 property count. Общее число mappings не изменилось за счёт этой реклассификации.

5. **Документация и scope.**
   - Root README и `AGENTS.md` связывают 23 focused cases с aggregate `001213`. Старые English CSS1 docs очищены от устаревших утверждений, что shorthand, pseudo или final acceptance остаются subsequent work; добавлены ссылки на acceptance.
   - Реальные ограничения сохранены явно: full shaping, complex line breaking, additional codecs, platform font metrics и browser-identical rasterization не заявляются. `profile_acceptance=1` обозначает закрытый documented inventory, `complete_css1=0` сохраняет запрет на unrestricted browser conformance claim.

6. **Manifests и VS2026 verification.**
   - Manifest validation — **1 213 cases / 2 358 mappings**, solutions **5/5**, native runner — **156 VS2013 tests**, registry generator — **0 changed**. Общий checker включает acceptance evidence, input identities и все прежние goldens.
   - Полная VS2026 сборка и CTest прошли **1 366/1 366 за 80.07 s**. Новый `athena_css1_acceptance_corpus` прошёл за **0.96 s**, все 23 focused cases и прежние regression tests зелёные.

7. **Focused verification и WSL scan optimization.**
   - Первый итоговый focused gate завершился успешно за **17:10.327**: VS2013 **1:47.182**, VS2026 **3:57.612**, manifest/license **11:22.938**, whitespace **2.571 s**. Все native tests, applications и manifests зелёные.
   - WSL profiling подтвердил активный, но длительный duplicate scan: standalone aggregate сравнивал 4 380 generated files, после чего общий feature validator повторял тот же обход. В общем checker aggregate теперь использует `check_generator=False`, а standalone case сохраняет собственную generator проверку. Evidence и покрытие не изменены.
   - Верхнеуровневый `tests/standards/css.txt` переводится в `PASS` для documented CSS1 profile; остальные CSS profiles сохраняют свои статусы.

8. **Hosted annotations и исправления перед полной матрицей.**
   - Public Checks API для `7691db11` показал run **52549460634**: manifests `success`, compiler jobs с failure, AppleClang Debug `cancelled`. Из annotations получены фактические причины: GCC/Clang `-Wdangling-else` и Windows RGBA size/content mismatches.
   - Добавлены braces для unbraced CHECK macro bodies в display/list-style/pseudo. Новый source guard в `check_manifests.py` отклоняет повторение pattern в C sources. Targeted suites — **12/12 GCC**, **12/12 Clang**, **12/12 VS2026**, включая shorthand/pseudo corpus.
   - Golden `.rgba` files были уязвимы к CRLF conversion: `git ls-files --eol` показал text `i/lf` у shorthand и pseudo. Добавлено `/tests/cases/**/golden/*.rgba binary`; `git check-attr` подтверждает `binary: set`, `text: unset`. Пиксельное содержимое и FNV identities не изменены.
   - Первая full matrix остановлена для применения этих исправлений; повторный full run выполняется на corrected snapshot. Infrastructure cancellation не выдаётся за compiler failure.

9. **Полная corrected matrix.**
   - Полный `tools/Verify-LocalMatrix.ps1 -Full` завершился успешно за **47:52.550**. Native Visual Studio matrix — **9:48.496**, WSL compiler/sanitizer/manifest matrix — **1 979 s**, VS2022 Debug — **2:05.054**, Release — **2:51.198**.
   - GCC Debug — **1 365/1 365 за 208 s**, Clang Debug — **1 365/1 365 за 201 s**, GCC Release — **191 s**, Clang Release — **178 s**. GCC ASan/UBSan — **1 365/1 365 за 469 s**, Clang ASan/UBSan — **1 365/1 365 за 589 s**, sanitizer errors нет.
   - VS2022 Debug и Release — по **1 366/1 366**. Manifests — **1 213 cases / 2 358 mappings**, solutions **5/5**, native tests **156**, evidence и `git diff --check` успешны. Финальный WSL manifest занимает около **143 s** после удаления duplicate scan вместо **11:22.938** на первом focused run.
   - Полная corrected matrix подтверждает закрытие **5.1.24.4** и родительского **5.1 CSS1** в documented profile scope. Hosted CI проверяется отдельно на опубликованном SHA.

10. **Следующий пункт.**
   - Следующий этап — **5.2 CSS2.0**: 104 inventory properties, selectors/cascade, positioning, sizing, tables, generated content и последующий acceptance.

## 2026-12-29 — Этап 5.1.24.3: CSS1 pseudo-elements и anchor states

1. **Feature 72 и versioned pseudo records.**
   - Добавлены default-on `ATHENA_CSS1_PSEUDO_ENABLED`, independent extended runtime switch и optional section 62 v1 с 16-byte `{first_line_color, first_letter_color, node_index, first_line_rule, first_letter_rule, reserved}` records. Section 54 содержит optional word `0x0180` для features 71/72.
   - C99 `athena_css1_pseudo` валидирует element ownership, pseudo-rule flags, диапазоны и duplicates. Compile-off lookup возвращает `NOT_COMPILED`; compile-disabled layout отклоняет section 62. Legacy config/header ABI и прежние section IDs/strides сохранены.
   - Три package variants имеют по **30 sections**, **9 pseudo records** и **9 cascade records**; каждый пакет занимает **5 568 bytes**.

2. **Selectors, specificity и pseudo restrictions.**
   - Selector flags пополнены `FIRST_LINE`, `FIRST_LETTER`, `LINK`, `VISITED`, `ACTIVE` и общей `PSEUDO_MASK`. Pseudo classes добавляют один class-level specificity component; omitted anchor type имеет zero tag specificity, а явный `a` — один.
   - Unknown pseudo names и multiple pseudo-elements отклоняются. First-line/first-letter разрешены только в final selector part; anchor pseudo-classes работают и в contextual selectors.
   - Для first-line/first-letter реализован разрешённый CSS1-core `color` subset. Остальные declarations на этих pseudo selectors игнорируются без нарушения normal cascade.

3. **Linear first-line/first-letter layout и paint.**
   - First-line/first-letter используют independent cascade IDs 67/68 и не конкурируют с normal color declarations. Missing first-letter наследует цвет first-line; missing first-line использует normal color.
   - Каждый block frame хранит first-line Y и first glyph index. `append_run` применяет first-line color только к первой line block formatting context. Первый codepoint выделяется в отдельный run только при реальном first-letter rule; ordinary text не получает дополнительных runs.
   - Inline pseudo records сохраняются, но не меняют inline rendering. В fixture `a` имеет `#040506`, остальная первая строка `#010203`, последующие строки `#111111`.

4. **Deterministic anchor state model.**
   - Link/visited/active требуют `A[href]`; named anchor без `href` остаётся universal. Поддержаны explicit-type и omitted-type формы `:link`/`:visited`.
   - Bake-local directives `anchor-state link|visited|active` и `anchor-active <id>` выбирают environment и один active element. В active variant только выбранный anchor получает ACTIVE, остальные href anchors остаются LINK. Active ID проходит final string remap.
   - Некорректный `anchor-state` отклоняется без output. Legacy profile без `css1-pseudo` сохраняет cascade feature 71 и не содержит section 62.

5. **Brave и deterministic evidence.**
   - Case `001212_css1_pseudo` содержит **7 IDs, 18 DOM nodes, 8 boxes, 11 text runs, 43 glyphs и 11 commands / 1 batch / 1 draw call** при 640×480, DPR 1. Все **8 root/paragraph geometry components** и **43 glyph-Y/codepoint checks** совпадают с Brave Browser **159.1.101.68**.
   - Link pixels — `#0a0b0c`; visited — `#0d0e0f`, кроме `a.external:visited` `#161718`; active — `#101112` только у выбранного anchor; named — `#111111`. Все **3 anchor pixel states** совпадают.
   - Visited capture использует реальный local HTTP navigation. Brave privacy sanitization для `getComputedStyle` учтён: states проверяются по фактическим pixels, а не по sanitized metadata. Active capture удерживает mouse на выбранном anchor.
   - Package FNV-1a: link `0x353CCF66`, visited `0xEB83BD81`, active `0xCD2781DF`. RGBA FNV-1a: `0x2322845D`, `0x0E60247D`, `0x1D92746D`. Raster comparison фиксирует **9 094 different pixels** across three captures; browser-identical rasterization не заявляется.
   - C99 default/disabled smoke, malformed records, two reads, runtime switches, invalid-state rejection, repeated bake и physical preorder проходят. Evidence — **0 differences, 0 changed**.

6. **Offline integration и VS2026 verification.**
   - Пять committed solutions содержат **188/188/255/255/255 projects**, GUIDs `...0130–0132`; native runner выполняет **156 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 212 cases / 2 357 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-1-pseudo.md`, обновлённые `docs/binary-format.md`, root README, browser capture и IDE documentation.
   - Полная VS2026 сборка и CTest прошли **1 365/1 365 за 53.61 s**. Все три новых tests и прежние goldens зелёные.
   - Первый focused run выявил VS2013 C99 incompatibility: `snprintf` не объявлен в v120. Добавлен local `PSEUDO_SNPRINTF` mapping на `_snprintf` только для `_MSC_VER < 1900`; отдельная VS2013 Win32 Debug сборка завершилась с **0 warnings / 0 errors**, все три variants прошли.

7. **Focused verification.**
   - Повторный focused gate завершился успешно за **8:47.598**: VS2013 **4:22.230**, VS2026 **2:21.474**, manifest/license **2:03.728**, whitespace **0.151 s**.
   - Все четыре VS2013 configurations, VS2026 applications, committed offline solutions, default/disabled smoke, 156 native tests и manifests успешны. Targeted CTest после compatibility fix — **3/3 за 2.21 s**; повторные evidence и `git diff --check` проходят.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

8. **Следующий пункт.**
   - Следующий этап — **5.1.24.4 CSS1 acceptance gate**: полный inventory 53 properties и шести behavior records, linked executable registry evidence и focused VS2013/VS2026 verification перед отметкой родительского 5.1.

## 2026-12-29 — Этап 5.1.24.2: CSS1 cascade, imports, media и recovery

1. **Feature 71 и winning cascade records.**
   - Добавлены default-on `ATHENA_CSS1_CASCADE_ENABLED`, independent extended runtime switch и optional section 61 v1 с 16-byte `{node_index, rule_index, declaration_index, ids, classes, tags, flags, reserved}` records. Section 54 содержит optional word `0x0080`.
   - Record идентифицирует winning author color declaration, source rule и selector specificity. C99 `athena_css1_cascade` валидирует ownership, declaration range, important flags и duplicates; compile-off возвращает `NOT_COMPILED`, compile-disabled layout отклоняет section 61.
   - Default без author color rule хранит `ATHENA_INVALID_ID16`, без фиктивного селектора. Legacy config/header ABI и прежние IDs/strides сохранены.

2. **Iterative `@import` graph.**
   - Initial imports собираются bounded parser с quote/parenthesis handling и exact source lookup. Fixed 256-source DFS parse imported sources before importer, сохраняет rule order, выполняет shared import один раз и отклоняет cycles/missing paths до rendering.
   - Main build пропускает sources уже обработанные через graph. Дополнительный runtime CSS parser или DOM construction не требуется.
   - Binary validator принимает только `ATHENA_CSS_RULE_SUPPRESSED` и intentional import source ordering при наличии section 61. Прежние packages сохраняют строгий monotonic source order.
   - Import media qualifiers ограничены текущим profile и возвращают явный format error. Cycle/missing/suffix manifests проверяют отсутствие output.

3. **Selectors, specificity и nested media.**
   - Universal `*` теперь поддерживается с zero specificity. Descendant matching использует прежний linear parent lookup, group specificity — максимум ID/class/tag counts, затем important и source order.
   - `@media` использует fixed 16-level stack без рекурсии. `all`/`screen` активны, `print`/unknown сохраняются как suppressed и пропускаются в `gather_rules`. Open media EOF отклоняется.
   - `div#specificity` побеждает ID-only rule. Отдельно зафиксировано, что `div #specificity` выбирает потомка, а не сам div; input исправлен на compound selector для проверки specificity.
   - Cascade IDs и important flags попадают в records вместе с declaration index, поэтому smoke может проверить фактический winning rule, а не только итоговый цвет.

4. **Recovery и ASan-найденные исправления.**
   - Invalid selector пропускается с rollback parts/lookup/classes. Missing-colon/malformed declarations пропускаются до `;`/`}`. Последующие valid rules применяются, а unclosed structures остаются ошибкой.
   - WSL ASan выявил heap-buffer-overflow: universal `*` считался invalid, recovery `continue` оставался во вложенном group loop и выходил за source bytes. Universal support и явный `skip_rule` exit исправлены; minimal и полный multi-source fixture теперь проходят ASan.
   - Дополнительно исправлены enum/integer warnings для GCC `-Werror` в cascade и ранее добавленном float/border коде. Три negative manifests и legacy bake проходят ожидаемые пути.

5. **Brave и deterministic evidence.**
   - Case `001211_css1_cascade` содержит **18 IDs, 21 records, 26 rules, 3 suppressed rules, 40 DOM nodes, 20 boxes, 16 text runs и 16 glyphs** при 640×480, DPR 1. Все **18 colors** и **16 glyph X/Y** совпадают.
   - Geometry — **70/72 exact**: только inline target width 8 vs 8.796875 и height 20 vs 19. Все other boxes, including root height 320, совпадают.
   - Package содержит **16 commands / 1 batch / 1 draw call**. Размер — **8 896 bytes**, FNV-1a `0x77C94367`; reference RGBA — `0x7C6277DD`. Brave Browser **159.1.101.68**, `fromSurface=true`; evidence — **0 differences, 0 changed**.
   - Raster comparison фиксирует **1 104 different pixels**, **576 nonwhite Athena pixels** и **640 nonwhite Brave pixels**. Это documented fallback raster delta.
   - C99 smoke проверяет records, specificity, sources, malformed records, two reads и runtime switches. Compile-disabled smoke проверяет physical removal. Evidence проверяет три negative manifests, duplicate import once и legacy profile.

6. **Offline integration и VS2026 verification.**
   - Пять committed solutions содержат **185/185/252/252/252 projects**, GUIDs `...012D–012F`; native runner выполняет **154 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 211 cases / 2 355 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-1-cascade.md`, обновлённые `docs/binary-format.md`, root README и IDE documentation.
   - Полная VS2026 сборка и CTest прошли **1 362/1 362 за 49.56 s**. Все три новых tests и прежние goldens зелёные.

7. **Focused verification.**
   - Итоговый focused gate с `disable_timeout` завершился успешно за **9:19.757**: VS2013 **4:59.229**, VS2026 **2:12.439**, manifest/license **2:07.937**, whitespace **0.135 s**.
   - Все четыре VS2013 configurations, VS2026 applications, committed offline solutions, default/disabled smoke, 154 native tests и manifests успешны. Повторные evidence и `git diff --check` проходят.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

8. **Следующий пункт.**
   - Следующий этап — **5.1.24.3 pseudo/anchor behavior**: first-line/first-letter restrictions и link/visited/active states с deterministic variants и Brave evidence.

## 2026-12-29 — Этап 5.1.24.1: CSS1 width/height и white-space

1. **Independent features 69/70 и compact records.**
   - Добавлены default-on `ATHENA_CSS1_BOX_SIZE_ENABLED` и `ATHENA_CSS1_WHITE_SPACE_ENABLED` с independent runtime switches. Section 54 содержит optional word `0x0060`.
   - Section 59 v1 содержит 16-byte `{width_value, height_value, node_index, width_kind, height_kind, reserved[4]}` records. Section 60 v1 содержит 4-byte `{node_index, mode, reserved}` records. Каждая секция содержит 25 records для case.
   - C99 `athena_css1_box_size` и `athena_css1_white_space` валидируют ownership, kinds/modes, reserved, nonnegative finite values и duplicates. Compile-off lookups возвращают `NOT_COMPILED`, compile-disabled layout отклоняет соответствующую секцию. Legacy config/header ABI и прежние IDs/strides сохранены.
   - Manifest directives `css1-box-size` и `css1-white-space` независимы. Legacy bake без directives не создаёт sections 54/59/60 и сохраняет generic layout behavior.

2. **Dimensions и physical/relative units.**
   - Width/height используют cascade IDs 64/65. Реализованы auto, zero, px, pt, pc, mm, cm, in, em, ex, width percentages и explicit inherit. Default dimension не наследуется и остаётся auto.
   - Physical/relative lengths проходят bounded font-unit conversion и Q4 quantization перед float representation. Это устраняет cumulative conversion error у cm/mm без изменения координатной float модели.
   - Width percentages сохраняют numeric percent для containing-block resolution. CSS1 height percentages отклоняются. Negative dimensions и malformed declarations сохраняют предыдущее valid value.
   - `dimension-inherit` копирует specified 80×40 родителя; `dimension-default` остаётся auto. `zero` имеет width/height kind length с нулевыми values.

3. **White-space и text-node propagation fix.**
   - `normal` схлопывает whitespace и разрешает wrapping; `nowrap` схлопывает whitespace, но запрещает wrapping; `pre` сохраняет spaces/newlines и запрещает wrapping. Значение наследуется по умолчанию и через explicit inherit.
   - Исправлен промежуточный defect: computed record уже содержал `pre`, но text-node layout не получал parent mode и продолжал collapsed path. Теперь text-node style копирует preserve/nowrap из active parent frame только при включённом profile, без изменения legacy behavior.
   - Pre input `a`, два spaces, `b`, newline, `c` создаёт два runs, пять visible glyphs и две 20px lines. Normal/nowrap создают collapsed `a b c` в одной line. Parent и оба child white-space cases имеют 40px каждый, parent auto height — 80px.
   - Единственный font-dependent `ex` case перенесён в конец fixture, чтобы его метрика не создавала cumulative deltas у остальных IDs.

4. **Brave и deterministic evidence.**
   - Case `001210_css1_box_whitespace` содержит **23 IDs, 25 records per section, 48 DOM nodes, 24 boxes, 32 text runs и 44 glyphs** при 640×900, DPR 1. Все **23 computed white-space** и **44 glyph-Y/codepoints** совпадают.
   - Geometry — **89/92 exact**. Только ex width/height и связанная root height отличаются: Athena 16px против Brave 15.6875px. Остальные physical units, percent/auto/inherit, whitespace heights и line positions совпадают.
   - Package содержит **32 commands / 1 batch / 1 draw call**. Размер — **10 432 bytes**, FNV-1a `0x5B618990`; reference RGBA — `0x8A058FF5`. Brave Browser **159.1.101.68**, `fromSurface=true`; evidence — **0 differences, 0 changed**.
   - Raster comparison фиксирует **2 283 different pixels**, **1 428 nonwhite Athena pixels** и **1 246 nonwhite Brave pixels**. Это documented fallback glyph/horizontal advance delta.
   - C99 smoke проверяет records, collapsed/preserved codepoints, first/last Y, malformed sections, оба runtime switches и two reads. Оба compile-disabled smoke независимо проверяют physical feature removal.

5. **Offline integration и VS2026 verification.**
   - Пять committed solutions содержат **182/182/249/249/249 projects**, GUIDs `...0128–012C`; native runner выполняет **152 unique VS2013 tests**. Добавлены default smoke, два disabled smoke, два C++11 compile-off targets и Python corpus.
   - Manifests — **1 210 cases / 2 351 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-1-box-whitespace.md`, обновлённые `docs/binary-format.md`, root README, browser capture width/height/white-space fields и IDE documentation. `AGENTS.md` сокращён до **32 566 bytes**.
   - Полная VS2026 сборка и CTest прошли **1 359/1 359 за 49.74 s**. Все четыре новых tests и прежние goldens зелёные.

6. **Focused verification.**
   - Итоговый focused gate с `disable_timeout` завершился успешно за **9:27.125**: VS2013 **5:19.841**, VS2026 **2:01.357**, manifest/license **2:05.774**, whitespace **0.139 s**.
   - Все четыре VS2013 configurations, VS2026 applications, committed offline solutions, default/disabled smoke, 152 native tests и manifests успешны. Повторные evidence и `git diff --check` проходят.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

7. **Следующий пункт.**
   - Следующий этап — **5.1.24.2 selectors/cascade/units/recovery**: class/ID/contextual selectors, specificity, important/order, at-import/media и legacy error recovery с executable cases.

## 2026-12-29 — Этап 5.1.23: CSS1 list-style

1. **Feature 68 и compact list-style records.**
   - Добавлены default-on `ATHENA_CSS1_LIST_STYLE_ENABLED`, independent extended runtime switch и optional section 58 v1 с 8-byte `{node_index, image_id, image_resource, type, position}` records. Case одновременно включает display feature 66, поэтому section 54 содержит optional word `0x0014`.
   - Record сохраняет interned `url(...)` и resolved resource независимо: missing URL не теряет image ID, но получает invalid resource и использует computed type fallback. Runtime URL parsing не выполняется.
   - C99 `athena_css1_list_style` валидирует element ownership, ranges, image strings/resources и duplicates. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled layout отклоняет section 58. Legacy config/header ABI и прежние section IDs/strides сохранены.
   - Manifest directive `css1-list-style` включает profile только для CSS1 documents с одним из четырёх properties. Display-only legacy package сохраняет section 54 word `0x0004` и не создаёт section 58.

2. **Cascade, shorthand и resource lookup.**
   - Реализованы все девять CSS1 list types, inside/outside, embedded/missing image, default и explicit inheritance. `ol` получает decimal UA type, остальные lists по умолчанию disc/outside.
   - Longhands получили cascade IDs 60–62, shorthand — 63. Bounded three-token stack parser учитывает quotes/parentheses, reset omitted values, arbitrary order и independent per-longhand priorities. Later longhands и `!important` используют общий каскад.
   - `none` разрешается по присутствию type/image: `none url(pixel.bmp)` показывает image, `none url(missing.bmp)` не создаёт marker. Два `none` допускаются только при omitted type/image. Duplicate/excess components и invalid declarations не имеют partial effect.
   - Invalid fixture использует numeric `123`, поскольку Chromium принимает `bogus` как custom list-type ident. После замены все invalid-suppression computed values совпали с Brave.
   - Background и list markers используют общий offline `css1_image_resource` helper с linear source lookup, без нового cache. Missing resources не создают image commands.

3. **Linear text и image marker pipeline.**
   - Disc/circle/square используют U+2022/U+25E6/U+25AA. Decimal/alpha используют bounded reverse digit generation, alpha — base-26. Roman использует 13-entry subtractive lookup и forward emission. Все sequences остаются ordinary linear text/glyph records с `ATHENA_LAYOUT_TEXT_LIST_MARKER`, без дополнительных DOM nodes.
   - Outside markers восстанавливают content cursor. Inside text markers начинаются у content origin и включают trailing whitespace. Inside images продвигают content на basic marker advance.
   - Available images становятся `ATHENA_PAINT_IMAGE` commands с list-item owner, resolved resource, 1×1 dimensions и baseline Y. Runtime validator принимает non-box-sized image только при точном совпадении ownership, resource, inside/outside X и Y.
   - Исправлен первоначальный Y image marker на один pixel после реального Brave capture: все четыре координаты и цвет `0x40C080FF` теперь совпадают. Inside image content X=48 также совпадает.

4. **Brave и deterministic evidence.**
   - Case `001209_css1_list_style` содержит **58 IDs, 61 records, 96 DOM nodes, 59 boxes, 58 text runs и 87 glyphs** при 640×900, DPR 1. Все **58 type + 58 position + 58 image** и **232/232 geometry components** совпадают.
   - Все **33 normal glyph-Y** совпадают; glyph X — **28 exact + 5 documented text-marker deltas**. Все **25 text marker runs / 54 glyphs** имеют exact codepoints/owners. Четыре image pixels точно совпадают.
   - Package содержит **62 commands / 9 batches / 9 draw calls**. Размер — **19 904 bytes**, FNV-1a `0x7E9FCDC0`; reference RGBA — `0xA8AAEF95`. Brave Browser **159.1.101.68**, `fromSurface=true`; evidence — **0 differences, 0 changed**.
   - Raster comparison фиксирует **5 510 different pixels**, **3 320 nonwhite Athena pixels** и **2 656 nonwhite Brave pixels**. Это documented fallback marker/horizontal metric delta, не claim browser-identical contours.
   - C99 smoke проверяет records, sequences, ownership, image coordinates/pixels, malformed records, two reads и runtime switches. Compile-disabled smoke проверяет physical feature removal и layout rejection.

5. **Offline integration и VS2026 verification.**
   - Пять committed solutions содержат **177/177/244/244/244 projects**, GUIDs `...0125–0127`; native runner выполняет **149 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 209 cases / 2 348 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-1-list-style.md`, обновлённые `docs/binary-format.md`, root README, browser capture list-style fields и IDE documentation. `AGENTS.md` — **32 696 bytes**, ниже 32 KiB.
   - Полная VS2026 сборка и CTest прошли **1 355/1 355 за 48.24 s** с первого итогового прогона. Все три новых tests и прежние marker/background goldens зелёные.

6. **Focused verification.**
   - Итоговый focused gate с `disable_timeout` завершился успешно за **8:33.898**: VS2013 **4:35.916**, VS2026 **1:57.318**, manifest/license **2:00.512**, whitespace **0.140 s**.
   - Все четыре VS2013 configurations, VS2026 applications, committed offline solutions, default/disabled smoke, 149 native tests и manifests успешны. Повторные evidence и `git diff --check` проходят.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

7. **Следующий пункт.**
   - Следующий этап — **5.1.24 CSS1 acceptance**: selectors, cascade/important/specificity, pseudo-elements/anchor states, units, legacy error recovery и оставшиеся behavior mappings с executable evidence.

## 2026-12-29 — Этап 5.1.22: CSS1 float и clear

1. **Feature 67 и compact float/clear records.**
   - Добавлены default-on `ATHENA_CSS1_FLOAT_ENABLED`, independent extended runtime switch и optional section 57 v1 с 4-byte `{node_index, flags, reserved}` records. Section 54 advertises optional word `0x0008`.
   - Bits 0–1 кодируют left/right float, bits 2–3 — left/right/both clear; zero означает none. C99 `athena_css1_float` проверяет element ownership, reserved, exclusive directions, range и duplicates. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled layout отклоняет section 57.
   - Layout flags дополнены до `ATHENA_LAYOUT_DISPLAY_MASK = 0x007F`. `ATHENA_FEATURE_WORD_COUNT` и extension word count остаются равны 4; legacy config/header ABI и существующие section IDs/strides не изменены.
   - Manifest directive `css1-float` включает profile только для CSS1 documents с declarations `float` или `clear`. Legacy package без directive не создаёт sections 54/57.

2. **Cascade и bounded sibling placement.**
   - Реализованы `float:left/right/none`, `clear:left/right/both/none`, explicit `clear:inherit`, default float non-inheritance и invalid suppression без partial declaration effect.
   - Frame хранит constant containing-block boundaries, текущие float-constrained line boundaries и left/right float bottoms. Все данные остаются scalar fields в fixed frame stack; рекурсия, pointer-linked float lists и новые runtime caches отсутствуют.
   - Left float перемещает left boundary, right float уменьшает available right boundary. Floating element получает block-level placement и не продвигает normal-flow cursor. Explicit width сохраняется; auto width вычисляется iterative UTF-8 codepoint count через активный basic font advance.
   - Normal block сохраняет containing-block X/width, тогда как content frame ограничивает только inline line width. Это устраняет двойное применение float offset к обычному block-box.
   - При закрытии normal-flow block outstanding float boundaries/bottoms переносятся в parent frame. Последующий `clear` может опуститься ниже float, даже если normal-flow sibling короче. Cleared block восстанавливает соответствующие boundaries.
   - Независимые scenarios в fixture начинаются с `clear:both`. Документирован bounded sibling-float profile; arbitrary nested formatting contexts, полный CSS2 clearance/margin model, browser typography и полный shrink-to-fit остаются последующей работой.

3. **Legacy compatibility regression и исправление.**
   - Первый полный VS2026 прогон выявил 6 failures: `html32/html401/xhtml/html50_bake_smoke`, `css1_color_corpus` и `css1_margin_corpus`. Причина — новое clamping дочерних right boundaries применялось без проверки profile и сжимало legacy explicit-width overflow.
   - Clamp теперь выполняется только для active `css1-float` profile у non-floating elements. Повторный focused regression прошёл **9/9**, включая все шесть прежних failures и три новых float tests; старые golden packages снова совпадают byte-exact.

4. **Brave и deterministic evidence.**
   - Case `001208_css1_float_clear` содержит **38 IDs, 40 records, 80 DOM nodes, 39 boxes, 41 text runs и 80 glyphs** при 640×900, DPR 1. Все **38 computed float + 38 computed clear** и **80 codepoint/glyph-Y** совпадают.
   - Geometry — **148/152 exact**. Четыре deltas: три auto-width values и один right-float X, вызванные Athena advance 8px против Brave 8.796875px. Root height — **540px**, normal flow blocks сохраняют width 200px.
   - Long left/right fixtures создают по две 20px lines; second-line `c` positions — `(80,20)` и `(0,60)`, оба exact. `clear:none`, `clear:inherit` и invalid suppression проверены computed values и boxes.
   - Package содержит **41 command / 1 batch / 1 draw call**. Размер — **14 272 bytes**, FNV-1a `0x608F7A63`; reference RGBA — `0xCE44DA05`. Brave Browser **159.1.101.68**, `fromSurface=true`; evidence — **0 differences, 0 changed**.
   - Raster comparison фиксирует **5 459 different pixels**, **3 696 nonwhite Athena pixels** и **3 158 nonwhite Brave pixels**. Это documented fallback glyph raster/horizontal-font delta, не claim pixel-identical typography.

5. **Offline integration и VS2026 verification.**
   - Пять committed solutions содержат **174/174/241/241/241 projects**, GUIDs `...0122–0124`; native runner выполняет **147 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 208 cases / 2 344 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-1-float.md`, обновлённые `docs/binary-format.md`, root README, browser capture computed float/clear fields и IDE documentation. `AGENTS.md` — **32 667 bytes**, ниже 32 KiB; root `.obj` artifacts отсутствуют.
   - Полная VS2026 сборка и финальный CTest прошли **1 352/1 352 за 46.82 s**. Все три новых tests и прежние goldens зелёные.

6. **Focused verification.**
   - Первый gate остановился через **48.14 s** на VS2013 `C4127/C2220`: runtime `FLOAT_CHECK` содержал compile-time constant expression. Проверки размеров feature words переведены на два `ATHENA_STATIC_ASSERT`; отдельная VS2013 Win32 Debug сборка нового target завершилась с **0 warnings / 0 errors**, executable прошёл.
   - Итоговый focused gate с `disable_timeout` завершился успешно за **7:17.720**: VS2013 **3:17.758**, VS2026 **2:02.601**, manifest/license **1:57.228**, whitespace **0.120 s**.
   - Все четыре VS2013 configurations, VS2026 applications, committed offline solutions, default/disabled smoke, 147 native tests и manifests успешны. Повторные evidence и `git diff --check` проходят.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

7. **Следующий пункт.**
   - Следующий этап — **5.1.23 CSS1 list-style**: list-style-type/image/position и shorthand, marker/resource behavior, invalid/reset/inherit rules и Brave/pixel evidence.

## 2026-12-29 — Этап 5.1.21: CSS1 display

1. **Feature 66 и compact display records.**
   - Добавлены default-on `ATHENA_CSS1_DISPLAY_ENABLED`, independent extended runtime switch и optional section 56 v1 с 4-byte `{node_index, display, reserved}` records. Section 54 advertises optional word `0x0004`.
   - C99 `athena_css1_display` валидирует ownership, reserved, value range и duplicates; compile-off возвращает `NOT_COMPILED`, compile-disabled layout отклоняет section 56. Legacy config/header ABI и прежние section IDs/strides сохранены.
   - `ATHENA_LAYOUT_DISPLAY_LIST_ITEM` добавлен к block/inline flags, `ATHENA_LAYOUT_TEXT_LIST_MARKER` — к text flags. Marker runs используют `ATHENA_INVALID_ID16` только при наличии marker flag и требуют `display:list-item` owner.

2. **Cascade, block generation и suppressed subtrees.**
   - `block` и `list-item` используют общий block-level path для line generation, alignment и parent cursor. `inline` сохраняет прежнее поведение. Explicit `inherit` копирует parent display, default child не наследует его; invalid declarations не меняют значение.
   - UA defaults для `ul/ol` задают block, 16px vertical margins и 40px left padding; `li` получает list-item. Author declarations переопределяют defaults через обычный cascade.
   - Dedicated hidden-subtree range сохраняет computed display records для всех descendants, но запрещает boxes, text runs, glyphs и paint commands во всём диапазоне. Исправлен промежуточный defect, когда hidden parent пропускался, а child создавал layout. Legacy packages без directive сохраняют прежний subtree skip.

3. **Linear UL/OL markers.**
   - `append_marker` создаёт U+2022 bullet для `ul` и decimal ordinal с точкой для `ol`. Ordinal вычисляется итеративно по preceding `li` siblings, без recursion или дополнительных DOM nodes.
   - Marker glyphs размещаются outside content origin и затем cursor восстанавливается, поэтому содержимое не сдвигается. Все runs остаются линейными и используют обычный text batching.
   - Исправлен paint-owner: раньше marker command назначался parent box. Теперь builder и validator используют list-item owner, поэтому `text.node_index == box.node_index` и runtime принимает пакет без fallback.

4. **Brave и deterministic evidence.**
   - Case `001207_css1_display` содержит **25 IDs, 28 records, 52 DOM nodes, 23 boxes, 19 text runs и 54 glyphs** при 640×900, DPR 1. Все **25 computed display values** совпадают.
   - Geometry — **85/88 exact**: root list-margin delta 16px и два inline font deltas. Все **43 normal glyph-Y** совпадают; **11 marker glyphs** имеют exact codepoints/owners. `display:none` и `suppressed-item` не создают boxes или markers.
   - Package содержит **19 commands / 1 batch / 1 draw call**. Размер — **8 896 bytes**, FNV-1a `0xA95EBEE7`; reference RGBA — `0x04DF6235`. Brave Browser **159.1.101.68**, `fromSurface=true`; evidence — **0 differences, 0 changed**. Bullet contours заявлены как fallback rasterization, не pixel-identical browser circles.

5. **Offline integration и VS2026 verification.**
   - Пять committed solutions содержат **171/171/238/238/238 projects**, GUIDs `...011F–0121`; native runner выполняет **145 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 207 cases / 2 342 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-1-display.md`, обновлённые `docs/binary-format.md`, root README и IDE documentation. `AGENTS.md` — **32 635 bytes**, ниже 32 KiB; `athena.cpp` отсутствует.
   - Полная VS2026 сборка и CTest прошли **1 349/1 349 за 49.13 s**. Все три новых tests и прежние goldens зелёные.

6. **Focused verification.**
   - Итоговый focused gate с `disable_timeout` завершился успешно за **8:21.208**: VS2013 **4:30.478**, VS2026 **1:52.568**, manifest/license **1:58.022**, whitespace **0.127 s**.
   - Все четыре VS2013 configurations, VS2026 applications, committed offline solutions, default/disabled smoke и manifests успешны. Повторные evidence и `git diff --check` проходят.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

7. **Следующий пункт.**
   - Следующий этап — **5.1.22 CSS1 float и clear**: left/right/none, block/inline wrapping, parent geometry, bounded iterative placement и отдельные numbered tests для значений и взаимодействий.

## 2026-12-29 — Этап 5.1.20: CSS1 border shorthands

1. **Feature 65 без дублирования binary records.**
   - Добавлены default-on `ATHENA_CSS1_BORDER_SHORTHAND_ENABLED` и stable extended feature 65. Compiled/runtime extension поддерживает IDs 64 и 65 одновременно; legacy config/header ABI и `ATHENA_FEATURE_WORD_COUNT == 4` сохранены.
   - Manifest directive `css1-border-shorthand` активирует совместимые width/color/style profiles. Section 54 содержит zero required words и optional word `0x0003`. Существующие sections 52, 53 и 55 хранят результат; новая record section не требуется.
   - Compile-disabled feature 65 отклоняет runtime profile через extension config, но baked package остаётся renderable благодаря старым records. Default C99 smoke проверяет runtime switch, disabled smoke — physical opt-out и forward compatibility.

2. **Full/side shorthand cascade.**
   - `border` обновляет twelve per-side longhand priorities; `border-top/right/bottom/left` обновляют только три priorities своей стороны. Width/style/color atoms принимаются в любом порядке, не более одного каждой категории.
   - Missing width/style/color сбрасываются в medium/none/currentColor. Parsing завершается во temporary stack arrays до изменения priorities, поэтому malformed declarations не имеют partial effect. `!important`, later longhands и side/full reset order используют общий каскад.
   - Explicit `inherit` копирует parent widths/styles/colors/current-color flags; default child начинает с `none`. Omitted и explicit currentColor вычисляются после полного каскада. Zero width и inline baseline сохраняются.

3. **Два masked lookup defects исправлены.**
   - Document detectors для border longhands использовали длины на единицу меньше: `border-right-style`, `border-bottom-color` и аналоги без masking shorthand не активировали profiles. Все top/right/bottom/left lengths исправлены; longhand-only fixture теперь проходит.
   - `currentColor` распознавался как 11-byte token вместо 12. Исправлены все три lookup в border color/shorthand parser. Прежние cases получали правильный цвет через fallback, поэтому новый explicit fixture требовался для доказательства.
   - Border-color и border-style evidence после исправлений остаются **0 changed**, прежние binary goldens не изменились.

4. **Brave и deterministic evidence.**
   - Case `001206_css1_border_shorthand` содержит **57 IDs, 29 targets, 59 records в каждой computed section, 92 DOM nodes и 58 boxes** при 640×900, DPR 1. Все **228 style и 228 color components**, а также **85/85 nonzero used widths** совпадают.
   - Geometry — **113/116 exact**, три inline font deltas; glyph-Y — **3/3**. Package содержит **607 commands, 4 batches / 4 draw calls**. Размер — **37 376 bytes**, FNV-1a `0x40299831`; reference RGBA — `0xCF2D07C9`.
   - Fragment-center samples совпадают для **388/604 fragments**. Остальные **216 samples** — задокументированные dashed-phase и 1px dotted corner-distribution deltas на коротких сторонах, сгруппированные по девяти IDs. Все **31/31 empty-side samples** совпадают. Brave Browser **159.1.101.68**, `fromSurface=true`; evidence — **0 differences, 0 changed**.

5. **Offline integration и VS2026 verification.**
   - Пять committed solutions содержат **168/168/235/235/235 projects**, GUIDs `...011C–011E`; native runner выполняет **143 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 206 cases / 2 341 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-1-border-shorthand.md`, root README и IDE documentation. `AGENTS.md` — **32 608 bytes**, ниже 32 KiB; `athena.cpp` отсутствует.
   - Полная VS2026 сборка и CTest прошли **1 346/1 346 за 49.35 s**. Все три новых tests и прежние goldens зелёные.

6. **Focused verification.**
   - Итоговый focused gate с `disable_timeout` завершился успешно за **8:13.839**: VS2013 **4:10.564**, VS2026 **2:03.701**, manifest/license **1:59.444**, whitespace **0.115 s**.
   - Все четыре VS2013 configurations, VS2026 applications, committed offline solutions, default/disabled smoke и manifests успешны. Повторные evidence и `git diff --check` проходят.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

7. **Следующий пункт.**
   - Следующий этап — **5.1.21 CSS1 display**: block, inline, list-item и none, box generation, suppressed subtree без side effects, marker behavior, binary profile, switches и Brave comparisons.

## 2026-12-29 — Этап 5.1.19: CSS1 border-style

1. **Append-only feature extension для IDs 64–127.**
   - `ATHENA_FEATURE_WORD_COUNT` остаётся равным 4; размеры и offsets `athena_config_t`, `athena_binary_header_t` и существующих feature arrays не изменены. Stable feature 64 назначен `ATHENA_FEATURE_CSS_1_BORDER_STYLE`, default-on compile flag — `ATHENA_CSS1_BORDER_STYLE_ENABLED`.
   - Добавлены versioned 20-byte `athena_feature_extension_t`, compiled/default-on lookup, independent set/validate APIs и `athena_semantic_open_config_ex`. Legacy `athena_config_set_feature` отклоняет ID 64, а прежний `athena_semantic_open_config` автоматически использует default-on extension config.
   - Optional section 54 v1 содержит один 16-byte record с four required/four optional words. Он создаётся только при использовании extended features. Package loader проверяет unknown required bits и возвращает `NOT_COMPILED`; extended semantic open проверяет used words против runtime switches. Old packages возвращают zero record.

2. **Per-side cascade и compact border-style records.**
   - Optional section 55 v1 содержит 8-byte `{node_index, styles[4], reserved[2]}` records и C99 lookup с проверкой ownership, reserved, duplicates и значений выше `OUTSET`. Compile-off lookup возвращает `NOT_COMPILED`, compile-disabled layout отклоняет пакет.
   - Four longhands и shorthand реализуют independent per-side priorities для `none`, `hidden`, `dotted`, `dashed`, `solid`, `double`, `groove`, `ridge`, `inset`, `outset`. Explicit `inherit` копирует parent styles, default child начинает с `none`, invalid declarations не имеют partial effect.
   - `none/hidden` обнуляют used width и paint; остальные стили сохраняют whole-pixel widths. `css1-border-style` активирует совместимый border-width path, поэтому initial medium работает без явной ширины. Section 52 сохраняет stride, а solid bits означают visible sides в новом profile. Legacy solid/none behavior без directive сохранён byte-exact.

3. **Единый fragment iterator и batching.**
   - C99 `athena_css1_border_style_rect` итеративно создаёт rect fragments без allocations и runtime style cache. Baker и runtime validator вызывают один алгоритм, поэтому display list и validation не расходятся. Существующие 32-byte commands, clips и native/reference backends не получили новый ABI.
   - Solid создаёт один rect, double — outer/inner lines с правильным направлением на bottom/right. 3D styles используют integer 11/32 и 53/32 channel shading, измеренный на `#804020 → #2C160B/#D46A35`.
   - Horizontal dots распределяют endpoint spacing, vertical dots используют outer gaps и оставляют corner dots horizontal sides. Dashed применяет centered 2w/1w pattern с clipped ends. Reference profile использует rect cores; полное circular-dot anti-aliasing не заявляется.

4. **Brave и deterministic evidence.**
   - Case `001205_css1_border_style` содержит **51 ID, 26 targets, 53 records, 83 DOM nodes и 52 boxes** при 640×900, DPR 1. Все **204/204 computed components** совпадают; geometry — **101/104 exact**, три inline font deltas; glyph-Y — **3/3**.
   - Fragment-center samples совпадают для **345/353 fragments**. Четыре inline font/corner samples и четыре 32px vertical dash-phase samples зафиксированы как explicit deltas; остальные raster changes приводят evidence к failure. Все **20/20 empty-side samples** совпадают.
   - Package содержит **3 runs / 3 glyphs, 356 commands, 4 batches / 4 draw calls**. Размер — **27 264 bytes**, FNV-1a `0x1B35B4A6`; reference RGBA — `0xD716AF25`. Brave Browser **159.1.101.68**, `fromSurface=true`; repeated evidence — **0 differences, 0 changed**.

5. **Offline integration и VS2026 verification.**
   - Пять committed solutions содержат **165/165/232/232/232 projects**, GUIDs `...0119–011B`; native runner выполняет **141 unique VS2013 test**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 205 cases / 2 336 mappings**, solutions **5/5**. Добавлены English case README, `docs/css-1-border-style.md`, обновлённые `docs/binary-format.md`, root README и IDE documentation. `AGENTS.md` — **32 750 bytes**, ниже 32 KiB; `athena.cpp` отсутствует.
   - Полная VS2026 сборка и CTest прошли **1 343/1 343 за 47.99 s**. Все три новых tests, прежние binary/layout goldens и border-color regression зелёные.

6. **Focused verification.**
   - Первый background gate был остановлен внешним лимитом 300 s во время VS2026 links; compiler/unresolved errors в логе отсутствовали. Повтор с `disable_timeout` завершился успешно за **5:00.612**: VS2013 **1:10.212**, VS2026 **1:53.873**, manifest/license **1:56.381**, whitespace **0.133 s**.
   - Все четыре VS2013 configurations, VS2026 applications, committed offline solutions, default/disabled smoke и manifests успешны. Повторные evidence и `git diff --check` проходят. Правила обновлены: длительные background compiler jobs используют `disable_timeout`.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

7. **Следующий пункт.**
   - Следующий этап — **5.1.20 CSS1 border shorthands**: border-top/right/bottom/left и полный border с reset/set width-style-color, independent per-longhand priorities, invalid suppression и сохранением sections 52–55.

## 2026-12-29 — Этап 5.1.18: CSS1 border-color

1. **Feature 63 и compact per-side color records.**
   - Добавлены default-on `ATHENA_CSS1_BORDER_COLOR_ENABLED`, independent runtime switch и optional section 53 v1. 20-byte record содержит node index, зарезервированное поле для natural 4-byte alignment и four RGBA32 values. C99 lookup проверяет ownership, reserved и duplicates; compile-off возвращает `NOT_COMPILED`.
   - Manifest directive `css1-border-color` выбирает новый profile; без него section 53 отсутствует и прежний currentColor paint сохраняется. Runtime disable отклоняет section 53, compile-disabled consumer возвращает `NOT_COMPILED`.
   - Four longhands и shorthand используют independent per-side cascade priorities. Named/hex/RGB/percentage values разбираются прямо из raw bytes без `std::string` и interning; out-of-range RGB/percentage channels ограничиваются диапазоном. `transparent` даёт RGBA 0, malformed declarations не меняют предыдущее значение.

2. **CurrentColor, inheritance и paint.**
   - `currentColor` вычисляется после полного каскада, поэтому наследуется именно ключевое слово, а не устаревший RGBA родителя. Explicit `inherit` копирует resolved parent RGBA; default child использует собственный `color`.
   - Border paint получает отдельные top/right/bottom/left RGBA. При отсутствии section 53 сохраняется прежний `box.color`; inline vertical borders по-прежнему не меняют baseline или line height.
   - Runtime validator проверяет каждую border rect по per-side color record вместе с геометрией. Некорректная сторона больше не может пройти как background или другой border.

3. **Brave и deterministic evidence.**
   - Case `001204_css1_border_color` содержит **39 IDs, 20 targets, 41 records, 65 nodes и 40 boxes** при 640×900, DPR 1. Все **80/80 computed colors** совпадают; local geometry — **77/80 exact**, три documented inline font deltas. Glyph-Y совпадает **3/3**.
   - Все **80/80 per-side pixel samples** совпадают. Package содержит **3 runs / 3 glyphs, 83 commands, 4 batches / 4 draw calls**. Размер — **15 232 bytes**, FNV-1a `0xD4CF1359`; reference RGBA — `0x485D4315`.
   - Brave Browser **159.1.101.68**, `fromSurface=true`; evidence runner подтверждает **0 differences, 0 changed**. C99 smoke проверяет raw records, pixels, malformed inputs, two reads, physical/runtime opt-outs; repeated bake и reference RGBA детерминированы.

4. **Compatibility и offline integration.**
   - Feature 63 занял последний свободный bit существующего four-word bitmap. Три compatibility fixtures, которые использовали bit 63 как неизвестный feature, переведены на корректные success expectations и соответствующие two-read paths.
   - Пять committed solutions содержат **162/162/229/229/229 projects**, GUIDs `...0116–0118`; native runner выполняет **139 unique VS2013 tests**. Добавлены default/disabled smoke, C++11 compile-off target и Python corpus.
   - Manifests — **1 204 cases / 2 331 mappings**, solutions **5/5**, evidence — **0 changed**. Добавлены English case README, `docs/css-1-border-color.md`, root README и IDE documentation. `AGENTS.md` — **32 691 byte**, ниже 32 KiB; `athena.cpp` отсутствует.

5. **Focused и полная verification.**
   - Полная VS2026 сборка успешна за **47.075 s**. Первый CTest выявил четыре ожидаемых compatibility failures из-за ставшего известным bit 63; после исправления fixtures focused tests и полный CTest прошли **1 340/1 340 за 45.10 s**.
   - Итоговый focused gate — **7:53.097**: VS2013 **3:52.428**, VS2026 **2:05.510**, manifest/license **1:55.028**, whitespace **0.115 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны.
   - Повторные evidence и manifests успешны; `git diff --check` проходит. Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась.

6. **Следующий пункт.**
   - Следующий этап — **5.1.19 CSS1 border-style**. Поскольку feature IDs 0–63 заняты, сначала необходим append-only versioned feature-extension contract с новыми runtime switches и сохранением `ATHENA_FEATURE_WORD_COUNT == 4`, существующих header arrays и public/binary ABI.

## 2026-12-29 — Этап 5.1.17: CSS1 border-width

1. **Feature 62 и compact border records.**
   - Добавлены default-on `ATHENA_CSS1_BORDER_WIDTH_ENABLED`, independent runtime switch и optional section 52 v1. 12-byte record содержит node index, four non-negative Q4 widths, four solid bits и zeroed reserved byte. C99 lookup валидирует flags/ownership/reserved/duplicates; compile-off возвращает `NOT_COMPILED`.
   - Manifest directive `css1-border-width` выбирает новое поведение; без него section 52 отсутствует. Runtime disable отклоняет section 52, compile-disabled layout отклоняет пакет.
   - Four longhands и shorthand используют independent per-side priorities. `thin/medium/thick` принимаются в каждом component и отображаются в 1/3/5px. Initial width — medium, initial style — none. Negative/percent/`auto` подавляют declaration. Explicit `inherit` копирует width/style; implicit inheritance отсутствует.

2. **Whole-pixel border boxes и rect paint.**
   - Used widths получаются усечением Q4 до whole CSS pixels. `1ex` даёт Athena 8px против Brave 7px из-за pre-quantized 7.84375px; `1pt` хранится как 1.3125px, но used value в обоих — 1px.
   - Content width/height включают padding+borders. Auto width сначала вычитает horizontal borders, затем добавляет их, поэтому outer width равна containing width. Border+padding сдвигают text origin; inline vertical borders не меняют baseline или line height.
   - Baker испускает до четырёх rect commands: top/bottom включают углы, right/left — среднюю высоту. `source_index == box_index`, цвет — currentColor. Zero/`none` стороны не создают commands.
   - Runtime validator проверяет каждую border rect по node record, whole-pixel geometry и color; malformed rect не проходит как background. `none` width больше не участвует в layout.

3. **Brave и deterministic evidence.**
   - Case `001203_css1_border_width` содержит **47 IDs, 24 targets, 49 records, 96 commands и 4 glyphs** при 640×900, DPR 1. **92 exact computed components + 4 `ex` deltas**, **91 exact local-geometry components + 5 deltas**, **4/4 exact glyph-Y**.
   - Остальные geometry deltas — два `ex` и три inline font metrics. Все **96 side pixel samples** совпадают; samples размещены на 0.5px внутри border для корректной работы с fractional origins.
   - Package содержит **96 commands в 4 batches / 4 draw calls**. Размер — **16 448 bytes**, FNV-1a `0xFAC8EB5F`; reference RGBA — `0xDB8C2525`. C99 smoke проверяет border pixels, **4 visible glyphs**, malformed records, two reads и switches. Repeated bake, physical preorder и deterministic RGBA успешны.

4. **Offline integration и manifests.**
   - Пять committed solutions содержат **159/159/226/226/226 projects**, GUIDs `...0113–0115`; native runner выполняет **137 unique VS2013 tests**. Добавлены default/disabled smoke и Python corpus.
   - Manifests — **1 203 cases / 2 326 mappings**, включая пять mappings для longhands/shorthand; solutions **5/5**, evidence — **0 changed**. `AGENTS.md` — **32 714 bytes**, ниже 32 KiB. Добавлены English case README, `docs/css-1-border-width.md`, root README и IDE documentation.

5. **Focused и полная verification.**
   - Полная сборка сначала выявила minimal-profile `C4505` для border helper при выключенном paint. Helper получил те же outer feature guards, что и decoration path; повторная сборка и minimal target успешны.
   - Полный VS2026 CTest — **1 337/1 337**, **54.14 s**. Все три новых tests и прежние goldens зелёные.
   - Итоговый focused gate — **8:55.207**: VS2013 **4:36.462**, VS2026 **2:11.304**, manifest/license **2:07.267**, whitespace **0.159 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны; border default/disabled smoke проходят в каждой конфигурации.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Следующий пункт.**
   - Следующий этап — **5.1.18 CSS1 border-color**: four longhands, shorthand, per-side currentColor и custom colors, border paint, compact binary records и Brave/pixel comparisons.

## 2026-12-29 — Этап 5.1.16: CSS1 padding

1. **Feature 61 и compact padding records.**
   - Добавлены default-on `ATHENA_CSS1_PADDING_ENABLED`, independent runtime switch и optional section 51 v1. 12-byte record содержит node index, four Q4 values, four percent bits и zeroed reserved byte. C99 lookup отклоняет negative values, upper flags, malformed ownership и duplicates; compile-off возвращает `NOT_COMPILED`.
   - Manifest directive `css1-padding` выбирает новое поведение; без него section 51 отсутствует. Runtime disable отклоняет section 51, compile-disabled layout отклоняет пакет.
   - Four longhands и shorthand используют independent per-side priorities. Parsing завершается во временные stack arrays до изменения сторон, поэтому negative/`auto`/malformed declarations не имеют partial effect. Explicit `inherit` копирует specified values/percent flags; implicit inheritance отсутствует.

2. **Content boxes и inline baseline.**
   - Non-negative lengths и percentages вычисляются во время bake; vertical percentages также зависят от containing block content width. Specified width/height получают resolved padding снаружи, auto width остаётся ограниченной containing block.
   - Parent 10% padding от 200px равен 20px, inherited child 10% от parent content 80px равен 8px. Default child имеет нулевой padding. Nested auto heights и outer widths совпадают с Brave.
   - Inline horizontal padding двигает следующий текст. Vertical padding расширяет outer inline box, но не двигает baseline и не увеличивает line height: все три glyph Y одинаковы, outer box выступает на 12px вверх и 4px вниз.

3. **Brave и deterministic evidence.**
   - Case `001202_css1_padding` содержит **39 IDs, 20 targets, 41 records и 22 glyphs** при 640×900, DPR 1. **72 exact computed components + 8 Q4 deltas**, **73 exact local-geometry components + 7 deltas**, **20 exact local glyph-Y + 2 deltas**.
   - `ex` — Athena 8px, Chromium 7.84375px; `pt` — Q4 1.3125px, Chromium computed 1.33333px/Range 1.328125px. Inline deltas: advance 8px/8.796875px и padded box height 36px/35px. Все **22 DOM-order/codepoint checks** и inline advance/baseline relationships успешны.
   - Package содержит **22 runs, 22 glyphs, 22 commands и 1 draw call**. Размер — **13 248 bytes**, FNV-1a `0xA7D4C6C4`; reference RGBA — `0x003CDACC`. C99 smoke проверяет specified/resolved values, **22 visible glyphs**, malformed records, two reads и switches. Repeated bake, physical preorder и deterministic RGBA успешны.

4. **Offline integration и manifests.**
   - Пять committed solutions содержат **156/156/223/223/223 projects**, GUIDs `...0110–0112`; native runner выполняет **135 unique VS2013 tests**. Добавлены default/disabled smoke и Python corpus.
   - Manifests — **1 202 cases / 2 321 mappings**, включая пять mappings для longhands/shorthand; solutions **5/5**, evidence — **0 changed**. `AGENTS.md` — **32 734 bytes**, ниже 32 KiB. Добавлены English case README, `docs/css-1-padding.md`, root README и IDE documentation.

5. **Focused и полная verification.**
   - Полная VS2026 сборка успешна; полный CTest — **1 334/1 334**, **55.82 s**. Все три новых tests и прежние goldens зелёные.
   - Итоговый focused gate — **8:30.732**: VS2013 **4:26.517**, VS2026 **2:06.519**, manifest/license **1:57.575**, whitespace **0.103 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны; padding default/disabled smoke проходят в каждой конфигурации.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Следующий пункт.**
   - Следующий этап — **5.1.17 CSS1 border-width**: four longhands, shorthand, thin/medium/thick и non-negative lengths с compact binary records, border paint и Brave/pixel comparisons.

## 2026-12-29 — Этап 5.1.15: CSS1 margins

1. **Feature 60 и compact margin records.**
   - Добавлены default-on `ATHENA_CSS1_MARGIN_ENABLED`, independent runtime switch и optional section 50 v1. 12-byte record содержит node index, four signed Q4 values, four percent bits, four auto bits и zeroed reserved byte. C99 lookup валидирует ownership/reserved/duplicates и percent+auto conflict; compile-off возвращает `NOT_COMPILED`.
   - Manifest directive `css1-margin` выбирает новое поведение; без него section 50 отсутствует. Runtime disable отклоняет section 50, compile-disabled layout отклоняет пакет.
   - Все four longhands и one-to-four-component shorthand используют independent per-side priorities. Shorthand сначала разбирается во временные stack arrays, поэтому invalid declaration не меняет часть сторон. Explicit `inherit` копирует specified values/flags; implicit inheritance отсутствует.

2. **Used geometry, auto и collapsing.**
   - Percentages, включая vertical, вычисляются от containing block content width. Specified width использует content-box semantics: padding добавляется к outer box width без изменения percentage basis.
   - Horizontal `auto` margins делят positive remaining space: 80px block в 200px container получает 60/60, одиночный auto left с 10px right получает 110px. Binary records сохраняют auto/percent flags, boxes — resolved float margins.
   - Sibling collapsing реализует max positive, более отрицательное из двух negative и сумму mixed signs; gaps — 24, −8 и 12px. Parent/child collapsing явно не входит в текущий support slice.
   - Inline vertical margins не двигают glyphs и не увеличивают line box, horizontal влияют на следующий текст. Negative-left case полностью обрезает один reference glyph; остальные 28 видимы.

3. **Brave и deterministic evidence.**
   - Case `001201_css1_margins` содержит **50 IDs, 27 targets, 52 records и 29 glyphs** при 640×900, DPR 1. **100 exact computed components + 8 Q4 deltas**, **101 exact local-geometry components + 7 deltas**, **27 exact local glyph-Y + 2 deltas**.
   - `ex` — Athena 8px, Chromium 7.84375px; `pt` — Q4 1.3125px, Chromium computed 1.33333px/Range 1.328125px. Остальные geometry deltas относятся к inline advance 8px/8.796875px и inline box/Range height 20px/19px. Все **29 DOM-order/codepoint checks** успешны.
   - Package содержит **29 runs, 29 glyphs, 29 commands и 1 draw call**. Размер — **16 640 bytes**, FNV-1a `0x6EFC5F7C`; reference RGBA — `0xF0EC6214`. C99 smoke проверяет specified/used values, **28 visible + 1 fully clipped glyph**, malformed records, two reads и switches. Repeated bake, physical preorder и deterministic RGBA успешны.

4. **Offline integration и manifests.**
   - Пять committed solutions содержат **153/153/220/220/220 projects**, GUIDs `...010D–010F`; native runner выполняет **133 unique VS2013 tests**. Добавлены default/disabled smoke и Python corpus.
   - Manifests — **1 201 cases / 2 316 mappings**, включая пять mappings для longhands/shorthand; solutions **5/5**, evidence — **0 changed**. `AGENTS.md` — **32 745 bytes**, ниже 32 KiB. Добавлены English case README, `docs/css-1-margins.md`, root README и IDE documentation.

5. **Focused и полная verification.**
   - Во время разработки найден и исправлен branch-order defect: legacy `property == 6` перехватывал percentage/auto shorthand до нового parser. Legacy length-only branch теперь выбирается только при выключенном margin profile; diagnostic checks удалены, основной и legacy-subset bakes успешны.
   - Полная VS2026 сборка успешна; полный CTest — **1 331/1 331**, **51.17 s**. Все три новых tests и прежние goldens зелёные.
   - Итоговый focused gate — **7:46.484**: VS2013 **4:03.193**, VS2026 **1:51.000**, manifest/license **1:52.159**, whitespace **0.116 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны; margin default/disabled smoke проходят в каждой конфигурации.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Следующий пункт.**
   - Следующий этап — **5.1.16 CSS1 padding**: four longhands, shorthand, non-negative lengths/percentages, inheritance, content-box geometry и invalid handling с compact binary records и Brave/reference comparisons.

## 2026-12-29 — Этап 5.1.14: CSS1 vertical-align

1. **Feature 59 и compact vertical-align records.**
   - Добавлены default-on `ATHENA_CSS1_VERTICAL_ALIGN_ENABLED`, independent runtime switch и optional section 49 v1. 8-byte record содержит node index, signed Q4 offset, kind/percentage bits и zeroed reserved field. C99 lookup валидирует keyword/length/percent flags, ownership, reserved и duplicates; compile-off возвращает `NOT_COMPILED`.
   - Manifest directive `css1-vertical-align` включает новое поведение; без него section 49 отсутствует и legacy layout сохраняется. Runtime disable отклоняет section 49, compile-disabled layout отклоняет пакет.
   - Реализованы baseline, sub, super, text-top, text-bottom, middle, top, bottom, signed lengths, percentages и explicit `inherit`. Свойство по умолчанию не наследуется; invalid declaration сохраняет предыдущее valid value.

2. **Inline line boxes и baked placement.**
   - Brave capture для monospace 16 px установил reference metrics: sub опускает на 4.1875 px, super поднимает на 6.328125 px, middle опускает на 1.078125 px; percentages вычисляются от own computed line-height 20 px.
   - Baker отслеживает максимальные upward/downward extents, сдвигает baseline при увеличении upward extent и не учитывает его повторно в block height. Nested inline physical offsets складываются, включая explicit inherited offsets.
   - `top`/`bottom` разрешаются после завершения line box. Для deferred placement используются temporary 4-byte-per-glyph records только в baker; package содержит финальные run/glyph/paint Y без runtime placement cache или изменения существующих strides.
   - Run и glyph получают одинаковое смещение, поэтому paint/geometry совпадают. Новые wrapping guards и frame initialization изолированы от packages без feature 59; прежние HTML/CSS goldens подтверждены полным CTest.

3. **Brave и deterministic evidence.**
   - Case `001200_css1_vertical_align` содержит **43 IDs, 24 targets, 18 line boxes и 60 glyphs**. **22 exact computed + 2 Q4 deltas**, **22 exact relative Y + 2 deltas**, **16 exact line heights + 2 deltas**.
   - Q4 deltas: `ex` — Athena 8 px, Chromium 7.84375 px; `pt` — Athena 1.3125 px, Chromium computed 1.33333 px/Range 1.328125 px. Абсолютный Y даёт **36 exact + 24 accumulation deltas**; relative comparison отделяет unit precision от смещения последующих строк. Все **60 DOM-order/horizontal checks** успешны.
   - Package содержит **45 records, 60 runs, 60 glyphs, 60 commands и 1 draw call**. Размер — **17 216 bytes**, FNV-1a `0x5B005FAB`; reference RGBA — `0x68EF3945`. C99 smoke проверяет **60 visible glyphs**, malformed records, two reads и switches. Repeated bake, physical preorder и deterministic RGBA успешны.

4. **Offline integration и manifests.**
   - Пять committed solutions содержат **150/150/217/217/217 projects**, GUIDs `...010A–010C`; native runner выполняет **131 unique VS2013 test**. Добавлены default/disabled smoke и Python corpus.
   - Manifests — **1 200 cases / 2 311 mappings**, solutions **5/5**, evidence — **0 changed**. `AGENTS.md` — **32 759 bytes**, ниже 32 KiB. Добавлены English case README, `docs/css-1-vertical-align.md`, root README, coverage и IDE documentation.

5. **Focused и полная verification.**
   - Полная VS2026 сборка успешна; полный CTest — **1 328/1 328**, **56.63 s**. Все три новых tests и прежние binary/layout regressions зелёные.
   - Итоговый focused gate — **8:34.887**: VS2013 **4:24.966**, VS2026 **2:10.652**, manifest/license **1:59.124**, whitespace **0.130 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны; новые default/disabled smoke проходят в каждой конфигурации.
   - Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Следующий пункт.**
   - Следующий этап — **5.1.15 CSS1 margins**: four longhands, shorthand reset/expansion, percentages, inheritance, collapsing и invalid handling с compact binary records и Brave/reference comparisons.

## 2026-12-29 — Этап 5.1.13: CSS1 text-indent

1. **Feature 58 и signed Q4 indent records.**
   - Добавлены default-on `ATHENA_CSS1_INDENT_ENABLED`, independent runtime switch и optional section 48 v1. 8-byte record содержит node index, signed Q4 indent, percent flag и zeroed reserved field. C99 lookup валидирует flags/ownership/reserved/duplicates и возвращает `NOT_COMPILED` при physical opt-out.
   - Manifest directive `css1-indent` выбирает новое поведение; без него section 48 отсутствует. Runtime disable отклоняет section 48, compile-disabled layout отклоняет indented package.

2. **First-line layout, percentages и alignment composition.**
   - Реализованы positive/negative lengths `px/pt/pc/mm/cm/in/em/ex`, unitless zero, positive/negative percentages, default/explicit inheritance и invalid suppression. Percent values вычисляются от content width block container.
   - Indent применяется только к first cursor block; wrapped и forced-break lines начинаются с исходного left. Center/justify используют фактический cursor и remaining width, поэтому indent не применяется дважды.
   - Общий wrap fix запрещает перенос trailing whitespace отдельно: следующее слово переносится вместо него. Это сохраняет binary-compatible run widths и совпадение трёх строк `aa bb`, `cc ee`, `ff` с Brave.

3. **Brave и deterministic evidence.**
   - Case `001199_css1_text_indent` содержит **16 exact computed values + 2 documented deltas** и **97 exact glyph positions + 2 deltas**. `ex` — Athena 8px, Chromium 7.84375px; `pt` — Q4 1.3125px, Chromium computed 1.33333px/Range 1.328125px.
   - Package содержит **20 records, 60 runs, 99 glyphs, 60 commands и 1 draw call**. Package size — **12 800 bytes**, FNV-1a `0x7CE129C1`; reference RGBA — `0x3C7D29E5`.
   - C99 smoke проверяет **78 visible non-space glyphs**, включая partially clipped negative-indent glyph, malformed records, two reads и switches. Repeated bake, physical preorder и deterministic RGBA успешны.

4. **Offline integration и regressions.**
   - Пять committed solutions содержат **147/147/214/214/214 projects**, GUIDs `...0107–0109`; native runner выполняет **129 unique VS2013 tests**. Добавлены default/disabled smoke и Python corpus.
   - Regressions — **37/37**, **64.28 s**. Manifests — **1 199 cases / 2 310 mappings**, solutions **5/5**, evidence — **0 changed**. `AGENTS.md` — **32 765 bytes**, ниже 32 KiB.

5. **Focused и полная verification.**
   - Первый focused run выявил HTML4.01 regression: новый trailing-whitespace guard отключил wrap при `profile == 0`. Условие исправлено: legacy wraps все glyphs, новые profiles пропускают только trailing whitespace. `strict-v1.athb` снова совпадает побайтово, CSS1 indent evidence сохраняется.
   - Итоговый focused gate — **3:31.852**: VS2013 **1:07.412**, VS2026 **35.693 s**, manifest/license **1:48.620**, whitespace **0.112 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны.
   - Полный VS2026 CTest — **1 325/1 325**, **59.31 s**. Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Документация и следующий пункт.**
   - Добавлены English case README и `docs/css-1-text-indent.md`; root README, offline IDE README, manifest и coverage mapping обновлены. Browser capture получил `textIndent`, а evidence учитывает wrap boundaries и center composition.
   - Следующий этап — **5.1.14 CSS1 vertical-align**: baseline, sub/super, text-top/text-bottom, middle, top/bottom и signed lengths с compact binary/layout records и Brave/reference comparisons.

## 2026-12-29 — Этап 5.1.12: CSS1 text-align

1. **Feature 57 и binary alignment records.**
   - Добавлены default-on `ATHENA_CSS1_ALIGN_ENABLED`, independent runtime switch и optional section 47 v1. 8-byte record содержит node index, left/center/right/justify mode и zeroed reserved fields. C99 lookup валидирует mode/ownership/reserved/duplicates и возвращает `NOT_COMPILED` при physical opt-out.
   - Manifest directive `css1-align` выбирает новое поведение; без него section 47 и run widths остаются legacy. Runtime disable отклоняет section 47, compile-disabled layout отклоняет aligned package.

2. **Line-level layout и justified whitespace.**
   - Frame хранит first glyph index текущей строки. Center/right сдвигают glyphs и run origins один раз после исключения trailing whitespace. Justify распределяет remaining width только по внутренним whitespace glyphs; final line и forced breaks остаются left.
   - Alignment выполняется только для block containers, поэтому inline descendants не сдвигаются повторно. Существующее Q4 `athena_layout_text_t.reserved` хранит justified run widths для paint и decoration без изменения ABI или temporary line buffer.

3. **Brave и deterministic evidence.**
   - Case `001198_css1_text_align` содержит **14 exact computed modes + 87 exact glyph positions**. Natural wrap добавляет по **4.8125px** к двум пробелам первой строки; последняя строка left. Center start Brave округляется до целого CSS pixel и учитывается в oracle.
   - Package содержит **16 records, 52 runs, 87 glyphs, 52 commands и 1 draw call**. Package size — **10 560 bytes**, FNV-1a `0x49EAF390`; reference RGBA — `0xC8F89BD5`.
   - C99 smoke проверяет **68 visible non-space glyphs**, все Q4 run/paint widths, malformed records, two reads и switches. Repeated bake, physical preorder и deterministic RGBA успешны.

4. **Offline integration и regressions.**
   - Пять committed solutions содержат **144/144/211/211/211 projects**, GUIDs `...0104–0106`; native runner выполняет **127 unique VS2013 tests**. Добавлены default/disabled smoke и Python corpus.
   - Regressions — **34/34**, **67.80 s**. Manifests — **1 198 cases / 2 309 mappings**, solutions **5/5**, evidence — **0 changed**. `AGENTS.md` — **32 736 bytes**, ниже 32 KiB.

5. **Focused и полная verification.**
   - Первый focused run обнаружил HTML4.01 regression: text-node style ошибочно активировал legacy per-word centering для `<th>`. Копирование удалено; `strict-v1.athb` снова совпадает побайтово, HTML4.01 bake и CSS1 align evidence проходят.
   - Итоговый focused gate — **4:01.577**: VS2013 **1:10.358**, VS2026 **56.213 s**, manifest/license **1:54.606**, whitespace **0.383 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны.
   - Полный VS2026 CTest — **1 322/1 322**, **59.26 s**. Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Документация и следующий пункт.**
   - Добавлены English case README и `docs/css-1-text-align.md`; root README, offline IDE README, manifest и coverage mapping обновлены. Browser capture получил `textAlign`, а evidence учитывает natural/forced break и center pixel snapping.
   - Следующий этап — **5.1.13 CSS1 text-indent**: signed lengths, percentages, first-line-only indentation, inheritance и invalid handling с compact binary/layout records и Brave/reference comparisons.

## 2026-12-29 — Этап 5.1.11: CSS1 text-transform

1. **Feature 56 и compact binary records.**
   - Добавлены default-on `ATHENA_CSS1_TRANSFORM_ENABLED`, independent runtime switch и optional section 46 v1. 8-byte record содержит node index, exclusive mode flags none/capitalize/uppercase/lowercase и zeroed reserved fields. C99 lookup валидирует mode/ownership/reserved/duplicates и возвращает `NOT_COMPILED` при physical opt-out.
   - Manifest directive `css1-transform` выбирает новое поведение; без него section 46 отсутствует и glyphs остаются исходными. Runtime disable отклоняет section 46, compile-disabled layout отклоняет transformed package.

2. **Cascade и baked Unicode mappings.**
   - Реализованы `none`, `capitalize`, `uppercase`, `lowercase`, case-insensitive keywords, default/explicit inheritance и invalid suppression. Capitalize меняет только первый codepoint каждого слова и сохраняет остальные символы.
   - One-to-one mappings для ASCII, Latin-1, basic Greek и Cyrillic выполняются во время bake в `append_word`/preformatted path. Run widths и binary strides не меняются; matched binary не выполняет Unicode processing или DOM string rewriting. Multi-codepoint mappings и полный Unicode case database в support claim не входят.

3. **Brave и deterministic evidence.**
   - Case `001197_css1_text_transform` содержит **18 exact computed modes + 18 exact rendered innerText comparisons**. Brave Range используется для geometry, но DOM Range text остаётся исходным, поэтому rendered oracle использует `innerText`.
   - Проверены смешанный ASCII, `HElLo WOrLd` для capitalize, Latin-1 accents, Greek и Cyrillic, inheritance, mixed-case keyword и invalid declarations. Package содержит **20 records, 54 runs, 187 transformed glyphs, 54 commands и 1 draw call**.
   - Package — **13 120 bytes**, FNV-1a `0x3F458E2A`; reference RGBA — FNV-1a `0x0534B475`. C99 smoke проверяет каждый из **187 codepoints** и **187 visible glyphs**, malformed records, two reads и switches. Non-ASCII использует documented fallback raster; whole-font browser identity не заявляется.

4. **Offline integration и regressions.**
   - Пять committed solutions содержат **141/141/208/208/208 projects**, GUIDs `...0101–0103`; native runner выполняет **125 unique VS2013 tests**. Добавлены default/disabled smoke и Python corpus.
   - Regressions — **31/31**, **60.98 s**. Manifests — **1 197 cases / 2 308 mappings**, solutions **5/5**, evidence — **0 changed**. `AGENTS.md` — **32 755 bytes**, ниже 32 KiB.

5. **Focused и полная verification.**
   - Focused gate — **7:13.053**: VS2013 **3:21.939**, VS2026 **1:58.778**, manifest/license **1:52.178**, whitespace **0.142 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны.
   - Полный VS2026 CTest — **1 319/1 319**, **51.93 s**. Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Документация и следующий пункт.**
   - Добавлены English case README и `docs/css-1-text-transform.md`; root README, offline IDE README, manifest и coverage mapping обновлены. Browser capture получил `textTransform`, per-character text и rendered `innerText` для корректного visual-text oracle.
   - Следующий этап — **5.1.12 CSS1 text-align**: left/right/center/justify, line-level measurement, inheritance и invalid handling с отдельными binary/layout records и Brave/reference comparisons.

## 2026-12-29 — Этап 5.1.10: CSS1 text-decoration

1. **Feature 55 и binary decoration records.**
   - Добавлены default-on `ATHENA_CSS1_DECORATION_ENABLED`, independent runtime switch и optional section 45 v1. 8-byte record содержит node index, bit flags underline/overline/line-through/blink и два zeroed reserved fields. C99 lookup валидирует flags/ownership/reserved/duplicates и возвращает `NOT_COMPILED` при physical opt-out.
   - Manifest directive `css1-decoration` выбирает новое поведение; без него section 45 отсутствует и package содержит только text commands. Runtime disable отклоняет section 45, compile-disabled paint отклоняет decoration rects.

2. **Cascade, inline propagation и paint validation.**
   - Реализованы `none`, комбинации трёх line values в любом порядке, duplicate/unknown rejection, explicit `inherit`, `!important` и invalid suppression. Records не наследуются неявно. При paint ancestor flags распространяются на inline descendants; `none` потомка не отменяет линию предка.
   - Каждый line type получает цвет ближайшего owner, поэтому parent underline и child overline могут различаться. Decoration использует обычный RECT primitive со source text index, run advance width и offsets −1/+9/+16 px. Loader проверяет source, geometry, owner color и ancestor flags; произвольные RECT с source index отклоняются.

3. **Blink и Brave/reference evidence.**
   - `athena_css1_text_decoration_visible` вычисляет deterministic 500 ms phase от caller timestamp без global clock/cache; non-blink text всегда видим. Brave принимает computed `blink`, но оставляет текст статичным; начальная видимая фаза совпадает.
   - Case `001196_css1_text_decoration` содержит **17 exact computed matches, 19 records, 17 runs, 68 glyphs, 16 lines, 33 commands и 26 draw calls**. **20 exact Brave/Athena pixel samples** подтверждают 16 линий и 4 отсутствия линий, включая owner colors и child overrides.
   - Package — **9 536 bytes**, FNV-1a `0x8CB7A17C`; reference RGBA — FNV-1a `0x733AE3A5`. C99 smoke проверяет **68 visible glyphs**, geometry, pixels, blink boundaries 0/499/500/999/1000 ms, malformed records, two reads и switches. Browser/Athena whole-font raster identity не заявляется.

4. **Offline integration и regressions.**
   - Пять committed solutions содержат **138/138/205/205/205 projects**, GUIDs `...00FE`, `...00FF`, `...0100`; native runner выполняет **123 unique VS2013 tests**. Добавлены default/disabled smoke и Python corpus.
   - Regressions — **28/28**, **55.36 s**. Manifests — **1 196 cases / 2 307 mappings**, solutions **5/5**, evidence — **0 changed**. `AGENTS.md` — **32 758 bytes**, ниже 32 KiB. Variant warnings для minimal/spacing-disabled guards исправлены и полная VS2026 сборка повторно прошла.

5. **Focused и полная verification.**
   - Focused gate — **8:39.384**: VS2013 **4:48.774**, VS2026 **1:55.317**, manifest/license **1:55.165**, whitespace **0.110 s**. Все четыре VS2013 configurations, applications и committed offline solutions успешны.
   - Полный VS2026 CTest — **1 316/1 316**, **53.51 s**. Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Документация и следующий пункт.**
   - Добавлены English case README и `docs/css-1-text-decoration.md`; root README, offline IDE README, manifest и coverage mapping обновлены. Browser capture получил decoration computed fields и Range y/height в дополнение к x/width.
   - Следующий этап — **5.1.11 CSS1 text-transform**: none/capitalize/uppercase/lowercase, Unicode boundaries, inheritance и invalid handling с отдельными binary/glyph records и Brave/reference comparisons.

## 2026-12-29 — Этап 5.1.9: CSS1 word-spacing и letter-spacing

1. **Feature 54 и compact binary records.**
   - Добавлены default-on `ATHENA_CSS1_SPACING_ENABLED`, independent runtime switch и optional section 44 v1. Каждая 8-byte запись содержит 16-bit node index, signed Q4 word/letter values и zeroed reserved field. C99 `athena_css1_text_spacing` валидирует version/stride/ownership/reserved/duplicates и возвращает `NOT_COMPILED` при physical opt-out.
   - Manifest directive `css1-spacing` выбирает новое поведение; без него section 44 не создаётся. Runtime disable отклоняет section 44, compile-disabled layout отклоняет nonzero spacing width, а legacy packages сохраняют прежнюю width formula.

2. **Cascade, units и glyph advances.**
   - Реализованы `normal`, unitless zero, positive/negative lengths, `px/pt/pc/mm/cm/in/em/ex`, default/explicit inheritance, child reset и invalid suppression. Word spacing добавляется к whitespace advance, letter spacing — к каждому glyph advance. Word measurement и wrapping используют скорректированный advance.
   - Фактическая advance width каждого text run сохраняется как unsigned Q4 в существующем `athena_layout_text_t.reserved`, только при наличии section 44. Структура остаётся 28 bytes; glyph positions, paint widths и zoom variants используют запечённые значения без новых allocations или runtime CSS parsing.

3. **Brave и deterministic rendering evidence.**
   - Case `001195_css1_text_spacing` содержит **14 IDs, 16 records, 42 text runs, 42 glyphs и 42 commands**. Brave Browser 159.1.101.68 предоставляет computed styles и per-character Range rectangles при 640×480/DPR 1.
   - **26/28 computed values exact + 2 documented deltas**: `ex` — Athena 8px при `0.5em`, Chromium 7.84375px; `1pt` — Q4 1.3125px, Chromium computed 1.33333px/Range interval 1.328125px. После удаления fixed-font advance delta — **39/42 glyph offsets exact + 3 связанных deltas**, unexpected differences нет.
   - Все commands объединяются в **1 batch / 1 draw call**. C99 smoke проверяет **28 visible non-space glyphs**, geometry, paint widths, malformed records, two reads и switches. Package — **8 704 bytes**, FNV-1a `0x520451BC`; RGBA — FNV-1a `0x7627EBB5`. Браузерная и Athena растровая типографика не объявляется pixel-identical; conformance сравнивается по Range geometry.

4. **Offline integration и regressions.**
   - Пять committed solutions содержат **135/135/202/202/202 projects**, новые GUIDs `...00FB–00FD`; native runner выполняет **121 unique VS2013 test**. Добавлены default/disabled smoke и Python corpus.
   - Regressions — **25/25**, **59.76 s**. Manifests — **1 195 cases / 2 306 mappings**, solutions **5/5**, evidence — **0 changed**. `AGENTS.md` сокращён до **32 746 bytes**, ниже лимита 32 KiB.

5. **Focused и полная verification.**
   - Focused gate — **8:08.537**: VS2013 **4:14.663**, VS2026 **2:01.707**, manifest/license **1:52.005**, whitespace **0.146 s**. VS2013 default/disabled spacing smoke прошёл во всех четырёх configurations; applications и committed offline solutions успешны.
   - Полный VS2026 CTest — **1 313/1 313**, **54.51 s**. Полная WSL/hosted matrix по cadence на этом промежуточном пункте не запускалась; локальные VS2013/VS2026 gates и все evidence зелёные.

6. **Документация и следующий пункт.**
   - Добавлены English case README и `docs/css-1-text-spacing.md`; root README, offline IDE README, test manifest и два CSS1 coverage mappings обновлены. Browser capture tool получил opt-in `--text-metrics` с direct-text Range rectangles.
   - Следующий этап — **5.1.10 CSS1 text-decoration**: none/underline/overline/line-through/blink, inheritance и invalid handling с отдельными binary/paint records и Brave/reference evidence.

## 2026-12-28 — Этап 5.1.8: CSS1 background shorthand

1. **Bounded shorthand tokenization и resource interning.**
   - Реализован parser максимум восьми tokens с учётом quotes/parentheses: color, `none`/`url(...)`, repeat, fixed/scroll и one/two position components в любом порядке. URL и остальные tokens интернируются на CSS parse stage и разрешаются через binary lookup без host pointers.
   - Shorthand сначала сбрасывает color/image/repeat/attachment/position, затем применяет значения. `none` восстанавливает transparent, no image, repeat both, scroll и zero percentage positions. Invalid token отклоняет весь shorthand атомарно, без partial updates.

2. **Independent longhand priorities и rendering.**
   - Каждый expanded longhand получает независимый cascade priority. `!important` сохраняет color/image даже при последующем non-important shorthand; declarations после shorthand изменяют только собственный component. Fixed flags сохраняются при position parsing и viewport clipping.
   - Full example: hex color + embedded URL + no-repeat + fixed + right bottom. Reset, color-only, repeat-offset и invalid cases также реализованы. Feature 52/53 независимо отклоняют sections 42/43 при runtime disable; bake без directives их не создаёт.

3. **Brave и reference evidence.**
   - Case содержит **8 exact computed results**, sections 42/43 по **10 records**, **72 commands, 8 batches, 4 clips и 8 draw calls**. `shorthand-repeat` содержит 65 tiles из-за fractional offset и корректного partial-tile coverage.
   - **14 pixel assertions** сравнивают Athena reference RGBA и Brave `fromSurface=true`: reset, important color, fixed viewport clipping, repeat offsets и color-only. Package — **6 656 bytes**, FNV-1a `0x4D694303`; reference RGBA — FNV-1a `0x0B57EE32`.
   - C99 smoke проверяет records, coordinates, pixels, two reads и independent switches; compile-disabled API возвращает `NOT_COMPILED`. Repeated bake, physical preorder и deterministic RGBA успешны.

4. **Offline integration и regressions.**
   - Пять committed solutions содержат **132/132/199/199/199 projects** с shorthand GUIDs `...00F9–00FA`. Native runner выполняет **119 unique VS2013 tests**, default/disabled consumers и corpus успешны.
   - Regressions — **22/22**, **51.63 s**. Manifests — **1 194 cases / 2 304 mappings**, solutions **5/5**, evidence — **0 changed**. `git diff --check` и root-artifact audit успешны.

5. **Focused и полная verification.**
   - Focused gate — **3:08.576**: VS2013 **55.272 s**, VS2026 **27.443 s**, manifest/license **1:45.778**, whitespace **0.083 s**. Applications и offline solutions успешны.
   - Полный VS2026 CTest — **1 310/1 310**, **49.69 s**. Для `6f383c7` hosted CI — **9/11 success**; оба AppleClang jobs отменены до steps, остальные compilers/sanitizers успешны. Новый SHA проверяется отдельно после публикации.

6. **Документация и следующий пункт.**
   - Добавлены `docs/css-1-background-shorthand.md` и English case README; root README, test manifest и coverage mapping обновлены. `AGENTS.md` сокращён и остаётся ниже **32 KiB**.
   - Следующий этап — **5.1.9 CSS1 word-spacing и letter-spacing**: normal/length/negative values, units, inheritance, compact glyph-advance records и Brave/reference comparisons.

## 2026-12-28 — Этап 5.1.7: CSS1 background-position и attachment

1. **Signed Q4 positions без изменения binary layout.**
   - Section 43 v1 сохраняет 12-byte records: node/image IDs, signed Q4 X/Y positions, repeat/attachment/position bit flags и reserved field. Новых strides или C99 structure changes нет.
   - `athena_css1_background` валидирует image strings, ownership, flags и duplicates. Feature 53 и `css1-background` directive сохраняют independent compile/runtime behavior и legacy packages.

2. **Position parsing и вычисление origins.**
   - Реализованы percentages, signed lengths `px/pt/pc/mm/cm/in/em/ex`, `left/right/top/bottom/center`, one-value expansion и keyword order. Percentages вычисляются от remaining dimension после вычитания 1×1 image; single value задаёт X и центрирует Y. Invalid declarations сохраняют прежнее значение.
   - `scroll` использует element padding box, `fixed` — viewport с clipping к element. Repeat grid сдвигается до полного покрытия области: положительный offset 10×5 даёт 1024 tiles, отрицательный -3×-2 — **1206 tiles** с учётом краёв.
   - Paint validator повторяет те же origin/grid calculations и принимает только ожидаемые tile commands. HTML `<img>` сохраняет прежнее правило.

3. **Brave и reference evidence.**
   - Case содержит **15 records**, **2242 commands, 14 batches, 14 clips и 14 draw calls**. **14 exact comparisons + 1 ex delta**: Athena fallback — 10px, Chromium x-height — 8.94531px.
   - **28 origin/center assertions** проверяют natural positions, negative repeat coverage и fixed viewport clipping. Fractional positions сравниваются по nearest pixel center, без скрытия geometry differences.
   - Package — **78 208 bytes**, FNV-1a `0x9B590D8F`; reference RGBA — FNV-1a `0x02F798D5`. Repeated bake, physical preorder, two reads и runtime switches успешны.

4. **Offline integration и regressions.**
   - Добавлены default/disabled consumers и corpus. Пять committed solutions содержат **130/130/197/197/197 projects** с position GUIDs `...00F7–00F8`; native runner выполняет **117 unique VS2013 tests**.
   - Regressions — **19/19**, **51.13 s**. Manifests — **1 193 cases / 2 303 mappings**, solutions **5/5**, evidence — **0 changed**. `git diff --check` и root-artifact audit успешны.

5. **Focused и полная verification.**
   - Focused gate — **6:32.964**: VS2013 **2:59.757**, VS2026 **1:47.116**, manifest/license **1:45.979**, whitespace **0.112 s**. Applications, disabled consumers и offline solutions успешны.
   - Полный VS2026 CTest — **1 307/1 307**, **48.90 s**. Для `d8e1912` hosted CI — **10/11 success**; AppleClang Debug отменён до steps, остальные jobs успешны. Новый SHA проверяется отдельно после публикации.

6. **Документация и следующий пункт.**
   - Добавлены `docs/css-1-background-position.md` и English case README; root README, test manifest и отдельные coverage mappings для position/attachment обновлены. `AGENTS.md` — **32 766 bytes**.
   - Следующий этап — **5.1.8 CSS1 background shorthand**: полный reset/set parser, independent longhand priorities, resource interning и rendering evidence.

## 2026-12-28 — Этап 5.1.6: CSS1 background-image и repeat

1. **Feature 53 и versioned background records.**
   - Добавлены `ATHENA_FEATURE_CSS_1_BACKGROUND=53`, `ATHENA_CSS1_BACKGROUND_ENABLED` и optional section 43 v1. 12-byte record хранит node/image string IDs, signed Q4 position fields для следующего этапа, repeat/attachment/position bit flags и zeroed reserved field.
   - `athena_css1_background` валидирует ownership, image strings, flags и duplicates. Compile/runtime switches независимы; `css1-background` выбирает versioned document behavior. Bake без directive не создаёт section 43 и сохраняет legacy images.

2. **Natural-size images, tiling и clipping.**
   - `background-image` поддерживает `none` и `url(...)` через embedded dependency graph; implicit inheritance отсутствует. Default repeat выставляет обе axis bits, repeat-x/y выбирает одну, no-repeat очищает обе. Invalid repeat игнорируется, повторный `none` удаляет image.
   - No-repeat создаёт один natural 1×1 image command. Repeat на box 64×16 создаёт **1024 tiles**, repeat-x — **64**, repeat-y — **16**. HTML `<img>` сохраняет прежний stretch path.
   - Paint validation отдельно проверяет CSS1 tile records/координаты, оставляя старое `<img>` правило неизменным. Все background tiles получают border-box clips. C99 smoke включает `ATHENA_RENDER_RUNTIME_BMP` и проверяет geometry, pixels, two reads и switches.

3. **Brave и reference evidence.**
   - Case `001192_css1_background` содержит **11 exact comparisons** для image/repeat и **13 records**. Package содержит **3154 commands, 7 batches, 7 clips и 7 draw calls**; count соответствует полному tiling, без скрытых text commands.
   - **20 origin/center assertions** сравнивают Athena reference RGBA и реальный Brave `fromSurface=true` capture, включая parent background у initial child и white space вокруг no-repeat tile. Browser PNG SHA-256 и DOMRects проверены.
   - Package — **105 344 bytes**, FNV-1a `0x828476BD`; reference RGBA — **1 228 800 bytes**, FNV-1a `0xFB4422C5`. Repeated bake, physical preorder и deterministic RGBA успешны.

4. **Offline integration и regressions.**
   - Добавлены default/disabled consumers и corpus. Пять committed solutions теперь содержат **128/128/195/195/195 projects** с уникальными background GUIDs `...00F4–00F6`. Native runner выполняет **115 unique VS2013 tests**.
   - Regressions — **16/16**, **60.51 s**. Manifests — **1 192 cases / 2 301 mappings**, solutions **5/5**, evidence — **0 changed**. `git diff --check` и root-artifact audit успешны.

5. **Focused и полная verification.**
   - Focused gate — **6:53.686**: VS2013 **3:10.752**, VS2026 **1:55.707**, manifest/license **1:47.125**, whitespace **0.102 s**. Applications, offline solutions и disabled consumers успешны.
   - Полный VS2026 CTest — **1 304/1 304**, **49.51 s**. Для `ec6a8f2` hosted CI — **9/11 success**; оба AppleClang jobs отменены до steps, остальные compilers/sanitizers успешны. Новый SHA проверяется отдельно после публикации.

6. **Документация и следующий пункт.**
   - Добавлены `docs/css-1-background.md` и English case README; root README, test manifest и отдельные coverage mappings для image/repeat обновлены. `AGENTS.md` сокращён до **32 741 bytes**.
   - Следующий этап — **5.1.7 CSS1 background-position/attachment/shorthand**: percentage/length/keyword positions, fixed/scroll и independent longhand priorities с сохранением record layout.

## 2026-12-28 — Этап 5.1.5: CSS1 color и background-color

1. **Feature 52 и versioned RGBA records.**
   - Добавлены `ATHENA_FEATURE_CSS_1_COLOR=52`, `ATHENA_CSS1_COLOR_ENABLED` и optional section 42 v1. Каждый 12-byte record содержит 16-bit node index, zeroed reserved field и два RGBA8 values — foreground/background. `athena_css1_color` валидирует stride/version/ownership/duplicates, compile-disabled API возвращает `NOT_COMPILED`.
   - Feature доступен по умолчанию, а manifest directive `css1-color` выбирает новые semantics на document level. Без directive section 42 не создаётся и старые packages остаются byte-identical. HTML1.0 compatibility bake повторно подтвердил прежние **17 024 bytes**.

2. **CSS1 parsing и inheritance.**
   - Реализованы все **16 named colors**, `#rgb/#rrggbb`, comma-separated `rgb()` с integer/percentage channels, whitespace, clipping 0–255/0–100% и nearest-integer RGBA8 conversion. Named keywords и `rgb()` ASCII case-insensitive.
   - Foreground наследуется по умолчанию, background начинается transparent и наследуется только через explicit inherit. Malformed declarations игнорируются без override предыдущего valid value. CSS1 `color: transparent` сохраняет red, тогда как Chromium вычисляет transparent black — единственный profile delta.
   - Parent color/background хранятся как immutable cascade baselines. Для feature 52 default foreground приводится к корректному `0x000000FF`; прежние profiles не меняют свой color path.

3. **Brave и reference rendering evidence.**
   - Case `001191_css1_color` содержит **36 IDs и 38 records**. **35 exact foreground/background pairs + 1 documented delta**. Brave metadata включает computed color/backgroundColor и DOMRects.
   - Добавлены **19 center-pixel samples** для пустых colored blocks: Athena reference RGBA и реальный Brave PNG сравниваются с RGBA8 oracle независимо от glyph rasterization и UA layout. Headless `fromSurface=false` дал пустой offscreen, поэтому golden обязательно использует `fromSurface=true` и проверяет PNG SHA-256.
   - Package — **14 400 bytes**, FNV-1a `0x7CA9FE04`; reference RGBA — **1 228 800 bytes**, FNV-1a `0x15157745`. Repeated bake и physical preorder успешны, два sequential reads и runtime switches проверены.

4. **Offline integration и исполняемые проверки.**
   - CMake получил default/disabled consumers и corpus; пять committed solutions теперь содержат **125/125/192/192/192 projects**. Для color implementation и consumers назначены уникальные GUIDs `...00F1–00F3` после обнаружения конфликта нового GUID с `athena_document_bake_smoke`.
   - Native runner registration включает **113 unique VS2013 tests**; default/disabled color consumers реально выполняются во всех four configurations. C++20 implementation компилирует новый C99 API через общий header.
   - Regressions — **13/13**, **62.88 s**. Manifests — **1 191 cases / 2 299 mappings**, evidence — **0 changed**, solutions **5/5**.

5. **Focused и полная verification.**
   - Focused gate — **2:44.697**: VS2013 **28.619 s**, VS2026 **28.331 s**, manifest/license **1:47.643**, whitespace **0.104 s**. Applications, offline solutions и HTML1.0 compatibility checks успешны.
   - Полный VS2026 CTest — **1 301/1 301**, **53.82 s**. `git diff --check` и root-artifact audit успешны. Для `d857d6b` hosted CI — **10/11 success**; AppleClang Release отменён до steps, остальные jobs успешны. Новый SHA проверяется отдельно после публикации.

6. **Документация и следующий пункт.**
   - Добавлены `docs/css-1-color.md` и English case README; root README, test manifest и две coverage mappings для color/background-color обновлены. `AGENTS.md` остаётся **32 765 bytes**.
   - Следующий этап — **5.1.6 CSS1 background images и shorthand**: image/repeat/attachment/position, resource modes, versioned records и rendering evidence.

## 2026-12-28 — Этап 5.1.4: CSS1 font shorthand и line-height

1. **Bounded shorthand parser и cascade.**
   - Добавлен общий stack-only parser `font`: optional style/variant/weight в любом порядке, mandatory size, optional `/line-height` и оставшийся family list. Family substring интернируется во время CSS parsing и находится через existing binary lookup, без allocations при computed lookup.
   - Shorthand раскрывается в шесть longhands с независимыми priorities. `!important` и post-shorthand overrides работают отдельно для family/weight/style/variant/size/line-height. Добавлен immutable parent baseline и для relative font-weight.
   - Non-CSS1 profiles сохраняют прежний `parse_dimension` и integer layout path; новые shorthand/line-height declarations активируются только в CSS1 profile.

2. **Section 41 и точные относительные вычисления.**
   - Добавлены `ATHENA_PACKAGE_SECTION_CSS_1_LINE_HEIGHT=41`, 8-byte records `{node_index,height_q4,number_q8,flags}` и C99 `athena_css1_line_height`. Flags различают normal/resolved length/numeric factor; feature 51 управляет sections 39/40/41 совместно.
   - Numeric line-height наследует factor, lengths/percentages — computed length. Internal cascade хранит precise float size/ratio, serialized records остаются bounded Q4/Q8. Relative line-height пересчитывается от финального font-size независимо от порядка declarations.
   - Layout использует computed line height для block/inline frames. Нулевые font sizes разрешены validator только при наличии section 40, прежние packages сохраняют старое правило. C99 fixture получил отдельный bounded 40 960-byte buffer при package 40 640 bytes.

3. **Brave evidence и layout checks.**
   - Case расширен до **70 IDs и по 72 records в трёх sections**. **63 exact Brave matches + 7 documented deltas**, включая новый relative-weight cascade delta. Real capture содержит family/weight/style/variant/size/lineHeight для каждого ID.
   - Проверены reset defaults, arbitrary optional-token order, family lists, slash percentages/lengths, numeric-factor inheritance, missing-family invalidation, negative line-height suppression, `!important`, post-shorthand overrides и final-size relative cascade.
   - C99 smoke проверяет **8 block heights**, включая 24, 28.8125, 30 и 0 px, two sequential reads и runtime switches; compile-disabled API возвращает `NOT_COMPILED`. Package — **40 640 bytes**, FNV-1a `0xF9A209FE`, repeated bake byte-identical, physical preorder валиден.

4. **Verification и опубликованные результаты.**
   - CSS1 smoke/disabled/corpus — **3/3**; общие regressions — **10/10**, **52.64 s**. Manifests — **1 190 cases / 2 297 mappings**, evidence — **0 changed**, solutions **5/5**.
   - Focused gate — **9:08.097**: VS2013 **3:16.669**, VS2026 **2:01.278**, manifest/license **3:50.019**, whitespace **0.131 s**. Applications, 111 VS2013 tests и все committed solutions успешны.
   - Полный VS2026 CTest — **1 298/1 298**, **57.27 s**. `git diff --check` и root-artifact audit успешны. Для `f231902` hosted CI — **9/11 success**; оба AppleClang jobs отменены до steps, остальные compilers/sanitizers успешны. Новый SHA проверяется отдельно после публикации.

5. **Документация и следующий пункт.**
   - Обновлены English root README, `docs/css-1-font.md`, case README, test manifest и отдельная coverage mapping для shorthand/line-height. `AGENTS.md` остаётся **32 745 bytes**.
   - Следующий этап — **5.1.5 CSS1 color и background**: longhands/shorthand, RGB/named colors, transparent, images, repeat, attachment, position, versioned records и rendering evidence.

## 2026-12-28 — Этап 5.1.3: CSS1 font-size и parent-relative cascade

1. **Versioned Q4 representation и C99 API.**
   - Добавлена optional section `ATHENA_PACKAGE_SECTION_CSS_1_FONT_SIZE=40`, version 1. Каждый 8-byte record содержит `node_index`, `size_q4` в 1/16 CSS pixel и два zeroed 16-bit reserved fields; section 39 v2 и существующие DOM/C99 layouts не изменены.
   - `athena_css1_font_size` проверяет version/stride/flags/reserved/node ownership/duplicates и возвращает direct computed value без allocations или pointer fixups. Feature 51 управляет sections 39 и 40 совместно; compile-disabled API возвращает `NOT_COMPILED`, runtime disabling отклоняет обе sections.

2. **CSS1 values и корректный cascade baseline.**
   - Реализованы семь absolute keywords с fixed UA table 9/10/13/16/18/24/32 px, adjacent-step `smaller/larger`, `px/pt/pc/mm/cm/in/em/ex`, percentages, unitless zero и explicit inherit. Negative/malformed declarations игнорируются, Q4 precision сохраняется до legacy integer layout rounding.
   - Для `em`, `ex`, percentage, relative keywords и inherit сохраняется неизменяемый parent computed size. Regressions `20px; 1.5em` и `20px; inherit` исключают использование предыдущей declaration того же element. Bounded `ex` fallback — `0.5` parent size.
   - Новый parser применяется только к CSS1 profile; прежний `parse_dimension` path остальных profiles восстановлен после source audit. Проверки overflow/NaN исключают выход за `uint16_t` Q4. Package compatibility и повторяемость подтверждены.

3. **Brave oracle и profile deltas.**
   - `capture_brave.py` сохраняет `fontSize` вместе с family/weight/style/variant. Получен новый реальный capture **Brave Browser 159.1.101.68**, 640×480 DPR 1; browser pixels не подменяются Athena output.
   - Case содержит **51 ID и по 53 records в sections 39/40**. **45 exact Brave matches + 6 documented deltas**: два relative-weight mapping, CSS1 normal versus `all-small-caps`, Chromium 1.2 scaling для smaller/larger и font-metric ex versus CSS1 half-em fallback.
   - Generic-family fixture получил explicit 16 px, чтобы family comparison не зависел от Chromium fixed-pitch default preference. Package — **25 792 bytes**, FNV-1a `0xCAAE5411`; repeated bake byte-identical, physical preorder валиден.

4. **Исполняемые проверки и публикация результата.**
   - CSS1 C99 smoke/disabled/corpus — **3/3**. Общие regressions — **10/10**, **50.73 s**. Evidence regeneration — **0 changed**; manifests — **1 190 cases / 2 296 mappings**, solutions **5/5**.
   - Focused gate — **5:32.175**: VS2013 **2:00.794**, VS2026 **1:44.901**, manifest/license **1:46.382**. Applications и 111 VS2013 tests успешны.
   - Полный VS2026 CTest — **1 298/1 298**, **51.06 s**. `git diff --check` и root-artifact audit успешны. Для предыдущего `2b67eb3` hosted CI — **10/11 success**; AppleClang Debug отменён до steps, все остальные compilers/sanitizers успешны. Новый SHA проверяется отдельно после публикации.

5. **Документация и следующий пункт.**
   - Обновлены English root README, `docs/css-1-font.md`, case README, test manifest и две отдельные coverage mappings для базовых font longhands и font-size. `AGENTS.md` остаётся **32 745 bytes**.
   - Следующий этап — **5.1.4 CSS1 font shorthand**: reset/set semantics, `/line-height`, family lists, bounded tokenization и versioned computed records.

## 2026-12-28 — Этап 5.1.2: CSS1 font-style/font-variant и selector groups

1. **Section 39 version 2 и computed flags.**
   - Section 39 переведена на version 2: прежнее reserved field хранит `normal/italic/oblique` и `normal/small-caps` flags без изменения 8-byte record, DOM node или C99 struct layouts. Reader принимает v1 и v2, directory validation обновлён.
   - Добавлены `athena_css1_font_style` и compile/runtime behavior feature 51. Compile-disabled API возвращает `NOT_COMPILED`, runtime disabling отклоняет section.

2. **CSS1 selector lists.**
   - Добавлен `ATHENA_CSS_SELECTOR_GROUP_START`: alternatives одного rule используют общие declarations и maximum specificity, `PART_LAST` завершает каждую alternative. Relative declarations не применяются повторно.
   - Исправлены global part/lookup indices, descendant semantics у group start, directory и semantic invariants. Все changes остаются linear vectors и bounded iterative matching.

3. **Computed values и deltas.**
   - Case расширен до **27 computed values + 29 records**. Добавлены inherited/explicit inherit, italic/oblique, small-caps, selector groups и invalid declarations. Package — **14 144 bytes**, repeated bake и physical preorder успешны.
   - **24 Brave matches + 3 deltas**: numeric-step `400 → 500`, `700 → 800` и CSS1-only `normal` versus modern `all-small-caps`. Полный CSS1 и glyph rasterization не заявляются.

4. **Evidence и regressions.**
   - C99 smoke, disabled smoke и Python corpus — **3/3**; общие regressions — **10/10**, **55.18 s**. Manifests — **1 190 cases / 2 295 mappings**, evidence — **0 changed**.
   - Добавлены English case README и обновлён `docs/css-1-font.md`. Для `8b42a06` hosted CI имеет **9/11 success**; оба AppleClang jobs отменены до запуска steps. Следующий этап — CSS1 font-size.

5. **Focused и полная VS2026 verification.**
   - Focused gate — **3:37.266**: VS2013 **57.714 s**, VS2026 **44.396 s**, manifest/license **1:55.023**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 298/1 298**, **50.57 s**. Regressions — **10/10**, **55.18 s**. Legacy semantic bake и selector bytes подтверждены.

## 2026-12-28 — Этап 5.1.1: CSS1 font-family/font-weight

1. **Computed cascade и versioned representation.**
   - Добавлены feature 51 и optional section 39 с **8-byte records** `{node_index, family_id, weight, reserved}`. Records создаются существующим iterative layout cascade до display filtering, поэтому hidden elements сохраняют computed values.
   - `athena_css1_font` и `athena_css1_font_family` возвращают direct records/borrowed strings без allocations. Default family — `"Times New Roman"`, numeric weight — 100–900. Старые semantic image и C99 struct layouts не меняются.

2. **CSS1 behavior и profile deltas.**
   - Реализованы family lists/generic families, inherited/explicit inherit, normal/bold, numeric 100–900, bolder/lighter с numeric-step 100 и clamp 100–900, `bolder: 900 → 900`. Invalid 1001 игнорируется и не перекрывает валидное правило.
   - Две разницы с Chromium зафиксированы явно: `400 → 500` и `700 → 800`. Остальные **15 computed values** совпадают с Brave; `bolder: 900 → 900` подтверждён. Полный CSS1 и glyph rasterization не заявляются.

3. **Evidence и C99 switches.**
   - Case `001190_css1_font`: **17 computed + 17 browser comparisons**, **15 exact + 2 deltas**, **19 font records**, package **7 872 bytes**. Repeated bake и physical preorder успешны.
   - Runtime disabling feature 51 отклоняет section; compile-disabled API возвращает `NOT_COMPILED`. Два sequential reads проверены. C99 smoke, disabled smoke и Python corpus — **3/3**.
   - Manifests — **1 190 cases / 2 295 mappings**, evidence — **0 changed**. Добавлены `docs/css-1-font.md` и English case README.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **8:35.310**: VS2013 **3:45.317**, VS2026 **2:09.375**, manifest/license **2:40.442**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 298/1 298**, **64.57 s**. Regressions — **10/10**, **67.50 s**. Для `cab93e2` hosted CI имеет **10/11 success**; AppleClang Release отменён до запуска steps. Следующий этап — CSS1 font-style/font-variant.

## 2026-12-28 — Этап 4.11.42: versioned public/system DOCTYPE metadata

1. **Общий parser и optional section 38.**
   - Существующий DOCTYPE parser выделен в stack-only `html5_doctype_read` и переиспользуется tokenizer и semantic baker. PUBLIC, SYSTEM и quoted identifiers обрабатываются без новых allocations.
   - Добавлены `ATHENA_PACKAGE_SECTION_DOM_DOCTYPE=38` и 8-byte records `{node_index, public_id, system_id, reserved}`. **24-byte DOM node**, DOM v3, старые packages и C99 struct layouts не меняются. Metadata IDs проходят общий string remap, section добавляется и в stream output.

2. **C99 API и binary compatibility.**
   - `athena_semantic_doctype` возвращает borrowed UTF-8 views, empty views при отсутствии IDs и `INVALID_ARGUMENT` для non-DOCTYPE nodes. Metadata validation проверяет stride/version/flags/node ownership/string IDs/duplicates без allocations и pointer fixups.
   - Простой DOCTYPE не создаёт section 38 и возвращает empty views. Runtime disabling feature 50 отклоняется, re-enabling успешно. Каждый новый package — **896 bytes**, две sequential reads.

3. **WPT, Brave и regression fixes.**
   - `tests6#47` снят с DOCTYPE exclusion: **765 supported / 0 pending / 168 exclusions**, 150 Brave fixtures в основном tree case.
   - Добавлены PUBLIC-only, SYSTEM-only и PUBLIC+SYSTEM packages с тремя независимыми Brave captures. Все **3/3 DOM comparisons** совпадают. `athena_doctype_smoke` и `athena_doctype_corpus` успешны.
   - Сохранены malformed DOCTYPE recovery `tests2#62`, 114 tokenizer cases и весь full named-entity corpus. Expected-tree reader научился читать quoted public/system fields без изменения upstream input.

4. **Evidence и regressions.**
   - `html50_doctype_evidence.py --check`, entity/tree/document checks и manifests успешны: **1 189 cases / 2 294 mappings**, **0 changed**. Regressions — **7/7**, **50.26 s**.
   - Добавлены `docs/html-5.0-doctype.md` и English case README. Следующий этап — CSS 5.x по `TASKS.md`.

5. **Focused и полная VS2026 verification.**
   - Focused gate — **7:21.029**: VS2013 **3:22.328**, VS2026 **1:57.062**, manifest/license **2:01.466**, whitespace **0.154 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 295/1 295**, **54.78 s**, включая `athena_doctype_smoke` и `athena_doctype_corpus`. Для предыдущего `52f7500` hosted CI имеет **10/11 success**; AppleClang Release отменён до запуска steps. Следующий этап — CSS1 5.1.

## 2026-12-28 — Этап 4.11.41: complete WHATWG named character references

1. **Pinned источник и генератор.**
   - Добавлен WHATWG `entities.json`: **2231 names**, **145 896 bytes**, SHA-256 `8fb666504815040d7dbcbc848848492815e03c6e991bf2d8464193f8e861484d`, revision `dfb63a41172a0a91253f9165cf6db69cd6a396ca`. Сохранены CC BY 4.0 и BSD-3-Clause license notices.
   - `tools/generate_html50_entities.py` детерминированно создаёт `tools/html50_entities.inc`, complete HTML document и независимый expected DOM из JSON, не из Athena output.

2. **Cache-friendly lookup и decoder.**
   - Semicolon/legacy forms объединены в **2125 sorted records** с **14 004-byte name blob**. Record — ровно **10 bytes**: 16-bit offset, 8-bit length, flags и два unsigned 21-bit codepoints; layout закреплён `static_assert`.
   - Реализованы case-sensitive binary search, longest-name matching, legacy semicolonless rules и attribute boundaries. Два codepoints и non-BMP values проходят через существующий bounded scratch. Устаревший четырёхэлементный lookup удалён.

3. **Исполняемые доказательства.**
   - Case `001188_html50_entities`: **2231 text + 2231 attribute comparisons / 0 differences**, включая **106 legacy**, **93 multi-codepoint** и **133 non-BMP forms**. Complete package — **9 536 bytes**, deterministic repeated bake и physical preorder успешны.
   - Boundary package совпал с **Brave Browser 159.1.101.68** без differences. `athena_html50_entity_corpus` зарегистрирован; regressions — **5/5**, **56.79 s**.
   - `generate_html50_entities.py --check`, `html50_entity_evidence.py --check` и manifests успешны: **1 188 cases / 2 293 mappings**, **0 changed**. Binary format и C99 ABI не меняются.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **3:12.709**: VS2013 **32.210 s**, VS2026 **35.001 s**, manifest/license **2:05.390**, whitespace **0.089 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 293/1 293**, **50.19 s**, включая новый entity corpus. Для `82c4870` hosted CI имеет 9 успешных jobs; AppleClang Release отменён до запуска steps, AppleClang Debug ожидает runner. Следующий этап — versioned public/system DOCTYPE metadata.

## 2026-12-28 — Этап 4.11.40: tests26 recovery corpus

1. **Pinned `tests26.dat` без parser changes.**
   - Добавлены **20 inputs**, **8 865 bytes**, SHA-256 `d55d24dfca2444fba759d59346cbab21f7e70340dbb14e2c7af8da3d44abd4ab`: **12 supported + 8 namespace exclusions**.
   - Все supported `nobr`, malformed-markup и nested-button cases совпали на первом differential. Общий inventory — **933 inputs: 764 supported / 0 pending / 169 exclusions**, включая один Chromium delta.

2. **Brave fixtures и evidence.**
   - Добавлены `tests26-01`–`tests26-10`, `tests26-15`, `tests26-16` из pinned inputs; `tests26-15` автоматически включает `html5-comments`.
   - Всего **150 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1. Physical preorder и deterministic repeated bakes успешны. Binary format и C99 ABI не меняются.
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **55.35 s**.

3. **Следующие HTML5 gaps явно запланированы.**
   - `4.11.41` — полный pinned WHATWG named character reference lookup. Исходный WHATWG HTML commit `dfb63a41172a0a91253f9165cf6db69cd6a396ca`, source **8 184 422 bytes**, SHA-256 `127c1fc3b2b77fb15bfc4ff06a024a22015e9cc9d5f2960d301154d78d2d4054`.
   - `4.11.42` — versioned public/system DOCTYPE metadata для `tests6#47`. SVG/MathML foreign-content tree construction назначен этапу 8.1; скрытых corpus skips не остаётся.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:49.885**: VS2013 **30.373 s**, VS2026 **30.064 s**, manifest/license **1:49.346**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **64.88 s**. Все 764 supported packages, 150 browser comparisons и registry tests успешны. Следующий этап — полный named character reference lookup.

## 2026-12-28 — Этап 4.11.39: tests25 void and keygen corpus

1. **Pinned `tests25.dat` без parser changes.**
   - Добавлены **26 inputs**, **3 586 bytes**, SHA-256 `f2e08fda6d15a08faf9ff0001ec38560d942069cee6b4e264aeedbbacde7da8d`; все совпали на первом differential.
   - Void elements, explicit body и keygen start/end recovery проверены. Общий inventory — **913 inputs: 752 supported / 0 pending / 161 exclusions**, включая один documented Chromium delta.

2. **Brave fixture для каждого input.**
   - Fixtures `tests25-01`–`tests25-26` созданы из pinned `.dat` без ручного изменения source; manifests автоматически включают document/comment features по expected tree.
   - Всего **138 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1. Physical preorder и deterministic repeated bakes успешны. Binary format и C99 ABI не меняются.

3. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **53.94 s**.
   - Следующий `tests26.dat`: **20 inputs: 12 supported + 8 namespace exclusions**, **8 865 bytes**, SHA-256 `d55d24dfca2444fba759d59346cbab21f7e70340dbb14e2c7af8da3d44abd4ab`; supported discovery уже завершён без differences.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **3:01.670**: VS2013 **34.713 s**, VS2026 **32.346 s**, manifest/license **1:54.490**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **53.27 s**. Для `eb75e8d` hosted CI — **11/11 success**. Следующий этап — `tests26.dat`.

## 2026-12-28 — Этап 4.11.38: tests24 named entities and Chromium delta

1. **Pinned corpus и bounded named-entity lookup.**
   - Добавлены **8 inputs**, **929 bytes**, SHA-256 `fdd5c21f60f42235ded224a03e7182d289088328f460525adaf3c14e772a24ac`. Начальный discovery — **0 supported / 8 pending**.
   - Статический lookup из четырёх записей добавляет `NotEqualTilde` (`U+2242 U+0338`), `ThickSpace` (`U+205F U+200A`), `NotSubset` (`U+2282 U+20D2`) и `Gopf` (`U+1D53E`) через существующий bounded scratch. Semicolon обязателен; полный named-entity standard не заявляется.

2. **Upstream/Chromium delta без изменения oracle.**
   - Семь upstream comparisons совпадают. `tests24#3` ожидает empty body, тогда как Brave Browser 159.1.101.68 без trailing newline сохраняет `U+205F U+200A` в body.
   - Delta явно записан в `excluded` reason и `upstream_chromium_deltas=1`. Все восемь fixtures имеют отдельные manifests/captures и **0 Brave DOM differences**. Общий inventory — **887 inputs: 726 supported / 0 pending / 161 exclusions / 112 Brave documents**.

3. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **54.02 s**. Binary format и C99 ABI не меняются.
   - Для предыдущего `d19e848` hosted CI завершён: **11/11 success**. Следующий `tests25.dat`: **26 supported inputs**, **3 586 bytes**, SHA-256 `f2e08fda6d15a08faf9ff0001ec38560d942069cee6b4e264aeedbbacde7da8d`; discovery уже завершён без differences.

4. **Полная native/WSL matrix по cadence.**
   - Общее время — **23:50.305**. Native VS2013–VS2026 — **5:45.619**; WSL — **15:49.294**. GCC/Clang Debug — **89/87 s**, Release — **100/97 s**, ASan+UBSan — **280/183 s**; каждый WSL CTest — **1 291/1 291**.
   - VS2022 Debug и Release — **1 292/1 292** каждый, Release **46.70 s**. Applications, committed solutions, manifests, sanitizer contract и whitespace успешны. Следующий этап — `tests25.dat`, parser changes не требуются.

## 2026-12-28 — Этап 4.11.37: tests22–23 adoption corpora

1. **Pinned corpora без parser changes.**
   - Добавлены `tests22.dat` (**5 inputs**, **4 243 bytes**, SHA-256 `78488328181d0f82f34b1a5e9e456ff7c713b3ff86dab6ace1530f6f07d5370d`) и `tests23.dat` (**5 inputs**, **3 478 bytes**, SHA-256 `2e4752ff4ef898e4a0cf9a450e481440095163d45075a662846a062552afe148`).
   - Все десять cases совпали на первом differential: deep adoption chains, formatting reconstruction и duplicate formatting attributes. Общий inventory — **879 inputs: 719 supported / 0 pending / 160 exclusions**.

2. **Brave fixture для каждого input.**
   - Добавлены `tests22-01`–`tests22-05` и `tests23-01`–`tests23-05` с manifests и captures. Всего **104 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Physical preorder и deterministic repeated bakes успешны. Binary format и C99 ABI не меняются.

3. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **40.94 s**.
   - Следующий `tests24.dat`: **8 named-entity inputs**, **929 bytes**, SHA-256 `fdd5c21f60f42235ded224a03e7182d289088328f460525adaf3c14e772a24ac`. Начальный discovery — **0 supported / 8 pending**. Для `ThickSpace` без trailing newline зафиксирован Chromium DOM с non-ASCII whitespace в body; upstream oracle изменяться не будет.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:42.762**: VS2013 **27.415 s**, VS2026 **27.464 s**, manifest/license **1:47.735**, whitespace **0.131 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **41.38 s**. Для `e613ad4` hosted CI имеет **8/11 success**; AppleClang Debug/Release и MSVC Release ещё выполняются или ожидают runner. Следующий этап — `tests24.dat` и полная native/WSL matrix по cadence.

## 2026-12-28 — Этап 4.11.36: tests21 namespace inventory

1. **Pinned `tests21.dat` без parser changes.**
   - Добавлены **23 inputs**, **5 092 bytes**, SHA-256 `b1a67420c79a5131002fefc987084ffb6b6094a3a74b272c6f545a47df06452c`: **1 supported HTML CDATA-comment + 22 namespace exclusions**.
   - `tests21#3` совпал на первом differential. Общий inventory — **869 inputs: 709 supported / 0 pending / 160 exclusions**, physical preorder и deterministic repeated bakes успешны.

2. **Brave и evidence.**
   - Добавлен `tests21-03` с `html5-comments` и real Brave capture. Всего **94 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1. Binary format и C99 ABI не меняются.
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **38.72 s**.

3. **Следующие adoption corpora.**
   - `tests22.dat`: **5 supported inputs**, **4 243 bytes**, SHA-256 `78488328181d0f82f34b1a5e9e456ff7c713b3ff86dab6ace1530f6f07d5370d`.
   - `tests23.dat`: **5 supported inputs**, **3 478 bytes**, SHA-256 `2e4752ff4ef898e4a0cf9a450e481440095163d45075a662846a062552afe148`. Оба discovery завершены без differences и namespace exclusions.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:39.010**: VS2013 **27.289 s**, VS2026 **27.772 s**, manifest/license **1:43.831**, whitespace **0.101 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **39.28 s**. Для `a9c4d4f` hosted CI имеет 7 успешных jobs; AppleClang Release, AppleClang Debug, MSVC Release и Clang Debug ещё выполняются или ожидают runner.

## 2026-12-28 — Этап 4.11.35: tests20 scope and form recovery

1. **Pinned `tests20.dat` и четыре recovery rules.**
   - Добавлены **64 inputs**, **13 524 bytes**, SHA-256 `07f7661690c4cd7cc0bbb0f1b9c1e1d65135e07c4dde8bbf106692f687e7d33d`: **49 full-document candidates + 15 namespace exclusions**. Начальный discovery — **45 supported / 4 pending / 15 exclusions**.
   - Button end tag закрывает element через scope; option/optgroup start закрывает только текущий matching element. Form state сохраняется после `</table>` до form end tag, synthetic `</p>` в quirks table проходит foster insertion.

2. **Inventory и независимые fixtures.**
   - Все **708/708 supported comparisons** совпадают, прежние 659 сохранены. Общий inventory — **846 inputs / 138 exclusions**, deterministic repeated bake и physical preorder успешны.
   - Добавлены `tests20-40`, `tests20-42`, `tests20-48`, `tests20-51`. Всего **93 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1. Binary format и C99 ABI не меняются.

3. **Evidence и следующие corpora.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **37.89 s**.
   - Для `14b5d6c` подтверждены **11/11 hosted success**, включая оба AppleClang jobs.
   - `tests21.dat`: **23 inputs: 1 supported + 22 namespace exclusions**, **5 092 bytes**, SHA-256 `b1a67420c79a5131002fefc987084ffb6b6094a3a74b272c6f545a47df06452c`. `tests22.dat`: **5 supported inputs без exclusions**, **4 243 bytes**, SHA-256 `78488328181d0f82f34b1a5e9e456ff7c713b3ff86dab6ace1530f6f07d5370d`; оба discovery завершены без differences.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:42.059**: VS2013 **27.819 s**, VS2026 **28.399 s**, manifest/license **1:45.720**, whitespace **0.106 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **39.24 s**. Следующий этап — `tests21.dat`; parser changes не требуются.

## 2026-12-28 — Этап 4.11.34: tests19 frameset and foster recovery

1. **Pinned corpus и recovery общих insertion rules.**
   - Добавлены **107 inputs**, **24 102 bytes**, SHA-256 `cb2f0875d14da9d96f939b7d549953f8f26e70ea14861935d07d828ab04e0e1d`: **94 full-document candidates + 13 namespace exclusions**. Начальный discovery — **38 supported / 56 pending / 13 exclusions**.
   - Реализованы ранний `</p>`, Ruby implied end tags с сохранением `rtc`, heading scope, implied head после leading comment, in-head metadata без formatting reconstruction и plaintext formatting reconstruction.

2. **Frameset и линейная память.**
   - Добавлен `frameset-ok` state для non-whitespace text, explicit body и normative start-tag lookup. Frameset-замена использует существующий body node, удаляет его непрерывный preorder-диапазон потомков и выполняет bounded index remapping без рекурсии или дополнительного дерева.
   - `basefont/bgsound` стали HTML5 void elements. Explicit body и disallowed start tags сохраняют body, whitespace и пустые formatting containers допускают frameset replacement.

3. **Fostered adoption и physical preorder.**
   - `common`, `furthest_block` и `format_node` обновляются из open stack после subtree moves; старые physical IDs больше не используются для последующих операций.
   - Append в `html5_move_subtree` вставляет перед следующим sibling предка через `html5_append_position`, поэтому logical DOM и physical preorder совпадают. Итог — **782 inputs: 659 supported / 0 pending / 123 exclusions**, deterministic repeated bakes.

4. **Brave и evidence.**
   - Добавлены 13 fixtures для Ruby/heading/frameset/adoption/plaintext. Всего **89 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1. Binary format и C99 ABI не меняются.
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **36.59 s**.
   - Для `1a13f0d` hosted CI — **9/11 success**; оба AppleClang jobs отменены до запуска steps. Следующий `tests20.dat`: **64 inputs: 49 full-document + 15 exclusions**, **13 524 bytes**, SHA-256 `07f7661690c4cd7cc0bbb0f1b9c1e1d65135e07c4dde8bbf106692f687e7d33d`.

5. **Focused и полная VS2026 verification.**
   - Focused gate — **2:42.777**: VS2013 **27.842 s**, VS2026 **28.303 s**, manifest/license **1:46.504**, whitespace **0.111 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **38.20 s**. Все 659 supported packages, 89 browser comparisons и registry tests сохранены. Следующий этап — `tests20.dat`, начальный discovery **45 supported / 4 pending / 15 exclusions**.

## 2026-12-28 — Этап 4.11.33: tests18 recovery corpus

1. **Pinned `tests18.dat` и исправление parser recovery.**
   - Добавлены **36 inputs**, **12 119 bytes**, SHA-256 `5d0019ae43bb4e0b0da9f2e1d57ac0618a607bd8a1324b163ec7a23a1dc120f3`: **33 supported + 3 namespace exclusions**.
   - `plaintext` корректно выделяется из scripting-off `noscript`, содержимое template сохраняется, raw/select foster relocation использует фактический следующий sibling предка. Logical DOM и physical preorder согласованы.
   - Общий inventory — **675 inputs: 565 supported / 0 pending / 110 exclusions**, deterministic repeated bake и physical preorder проверяются для каждого supported package.

2. **Независимые Brave fixtures.**
   - Добавлены `tests18-05`, `tests18-15`, `tests18-16`, `tests18-29`, `tests18-30` с отдельными manifests и captures. `tests18-05` использует `html5-scripting-off` и реальный DevTools scripting-off capture согласно `#script-off` upstream.
   - Всего **76 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1. Binary format и C99 ABI не меняются.

3. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **31.64 s**.
   - Следующий `tests19.dat` получен из pinned WPT revision: **107 inputs**, **24 102 bytes**, SHA-256 `cb2f0875d14da9d96f939b7d549953f8f26e70ea14861935d07d828ab04e0e1d`. Начальный discovery — **38 supported / 56 pending / 13 exclusions**.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:38.071**: VS2013 **27.790 s**, VS2026 **27.948 s**, manifest/license **1:42.210**, whitespace **0.105 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **31.90 s**. Для предыдущего `8c50171` hosted CI имеет **10/11 success**; `AppleClang / Release` отменён до запуска steps, остальные jobs успешны. Новый SHA будет проверен после публикации.

## 2026-12-28 — Этап 4.11.32: complete tests17 corpus

1. **Pinned `tests17.dat` и supported inventory.**
   - Добавлены **13 full-document inputs**, **2 819 bytes**, SHA-256 `0567680775f58a5b2ad24e234f41d53f68fb2fc3ef7809bebaec0920e2f13c89`.
   - Все **532/532 supported comparisons** совпадают на первом differential без parser changes. Table/select insertion, trailing text и physical preorder проверены.

2. **Brave fixture для каждого input.**
   - Добавлены `tests17-01`–`tests17-13` с отдельными manifests и real DOM captures. Всего **71 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Binary format и C99 ABI не меняются. Следующий этап — `tests18.dat`: **33 full-document candidates + 3 namespace exclusions**, SHA-256 `5d0019ae43bb4e0b0da9f2e1d57ac0618a607bd8a1324b163ec7a23a1dc120f3`.

3. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **24.11 s**.
   - Для `d9147c1` подтверждены **8/11 hosted success**; AppleClang jobs ожидают runner. Ошибок в завершённых jobs нет. Следующий пункт — 4.11.33, `tests18.dat`.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:36.959**: VS2013 **26.851 s**, VS2026 **27.365 s**, manifest/license **1:42.629**, whitespace **0.093 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **26.78 s**. Regressions — **4/4**, **24.11 s**. Все packages и registry tests сохранены. Следующий этап — `tests18.dat`.

## 2026-12-28 — Этап 4.11.31: script/form/full-document recovery

1. **Pinned corpora и начальный inventory.**
   - Добавлены `tests14.dat` (**7**), `tests15.dat` (**14**) и `tests16.dat` (**197**) с pinned SHA-256 из `TASKS.md`.
   - Начальный differential — **473 supported / 46 pending / 107 exclusions**. Основная причина — отсутствие script data escaped/double-escaped states. Дополнительно найдены after-body metadata, root comments, noscript-off iframe и form-in-table cases.

2. **Script data state machine.**
   - В raw scanner добавлены normal/escaped/double-escaped states. `<script>` внутри comment включает double escaping, `</script>` из double-escaped возвращает escaped и не закрывает element, `-->`/`--!>` обрабатываются раздельно по режиму.
   - Все script cases `#39–48/#64–72/#138–147/#161–169` теперь совпадают. Physical preorder, raw bytes и RCDATA entity behavior сохранены.

3. **Остальные recovery-правила и итоговый inventory.**
   - Premature `</body>` требует body для последующего metadata; premature `</html>` создаёт implied head/body перед root comment, сохраняя physical preorder и frameset behavior.
   - `form` добавлен в table-related lookup: вторая форма размещается внутри table, `</form>` удаляет form из stack без закрытия table/descendants.
   - Scripting-off iframe обрабатывается через existing `html5-scripting-off`; noscript-off metadata фиксируется в Brave через DevTools до навигации.
   - Итог — **519 supported / 0 pending / 107 exclusions** из 626 inputs, deterministic repeated bakes и physical preorder включены.

4. **Шесть новых Brave fixtures.**
   - after-body-meta, root-comment, script-double, script-bang, noscript-off-iframe и form-table. Всего **58 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Следующий этап — `tests17.dat`–`tests26.dat` с отдельными full-document и namespace inventories.

5. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **21.54 s**.
   - Предыдущий `c11e96a` получил **10/11 hosted success**; AppleClang Release отменён на macOS runner и не имеет compiler/test failure. Остальные jobs успешны.
   - Следующий пункт — `tests17.dat`–`tests26.dat`, начиная с 13 full-document inputs из `tests17.dat`.

6. **Focused и полная VS2026 verification.**
   - Focused gate — **2:36.984**: VS2013 **27.514 s**, VS2026 **27.982 s**, manifest/license **1:41.797**, whitespace **0.091 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **24.38 s**. Regressions — **4/4**, **21.54 s**. Все packages и registry tests сохранены. Следующий этап — `tests17.dat`–`tests26.dat`.

## 2026-12-28 — Этап 4.11.30: namespace-only corpora

1. **Pinned `tests11.dat` и `tests12.dat`.**
   - Добавлены **13 + 2 inputs** с SHA-256 `276190e2a7b97e8fcf3bd863a4b4b5346b555a8336c00143cb1d0e8956b94a07` и `e6c506cea74979a0d6ca47f6b175c7b6177d6e57db708920a89694e31dfd8a42`.
   - Все 15 records требуют SVG/MathML namespaces и явно excluded. Supported inventory остаётся **301**, общий — **0 pending / 107 exclusions** из 408. Новых parser changes или unsupported hidden skips нет.
   - **52 Brave documents** сохранены; новых fixtures нет, поскольку supported inputs не добавились. Следующий этап — full-document `tests14.dat`–`tests16.dat`.

2. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **14.90 s**.
   - Следующий пункт — 4.11.31: `tests14.dat` (**7 inputs**), `tests15.dat` (**14**) и `tests16.dat` (**197**) с pinned hashes в `TASKS.md`.

3. **Focused и полная VS2026 verification.**
   - Focused gate — **2:36.012**: VS2013 **26.735 s**, VS2026 **27.765 s**, manifest/license **1:41.406**, whitespace **0.093 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **19.63 s**. Regressions — **4/4**, **14.90 s**. Все packages и registry tests сохранены. Следующий этап — `tests14.dat`–`tests16.dat`.

## 2026-12-28 — Этап 4.11.29: tests10 namespace inventory

1. **Pinned `tests10.dat` и supported frameset cases.**
   - Добавлены **54 inputs**, **16 458 bytes**, SHA-256 `2d2624a819c323661e396d864ac23440053127b5ea7adb44a5904f5ceee5fa64`, FNV-1a `0x12091492`.
   - `tests10#21/#22` (frameset+SVG) совпадают без parser changes. Остальные **52 records** требуют SVG/MathML namespaces и явно excluded, не fragment records.
   - Итог — **301 supported / 0 pending / 92 exclusions** из 393 inputs, physical preorder и deterministic repeated bakes включены.

2. **Brave fixtures и следующий corpus.**
   - Добавлены frameset-svg-open и frameset-svg-closed. Всего **52 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Следующий этап — `tests11.dat` и `tests12.dat`: **13 + 2 namespace-only exclusions** с отдельными pinned hashes в `TASKS.md`.

3. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **14.81 s**.
   - Для `36b1a50` подтверждены **7/11 hosted success**; MSVC/Clang Release выполняются, AppleClang jobs ожидают runner. Ошибок в завершённых jobs нет.
   - Следующий пункт — 4.11.30, `tests11.dat` и `tests12.dat`; затем full-document `tests14.dat`–`tests16.dat`.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:40.650**: VS2013 **30.257 s**, VS2026 **28.651 s**, manifest/license **1:41.629**, whitespace **0.089 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **19.63 s**. Regressions — **4/4**, **14.81 s**. Все packages и registry tests сохранены. Следующий этап — namespace-only `tests11.dat` и `tests12.dat`.

## 2026-12-28 — Этап 4.11.28: tests9 namespace exclusions

1. **Pinned `tests9.dat` и два supported cases.**
   - Добавлены **27 inputs**, **10 391 bytes**, SHA-256 `857820f088506a6d20ea6acefbf19c0a6c4de87a39b24988878066397516b36f`, FNV-1a `0xC280696D`.
   - `tests9#22/#23` (frameset+MathML) совпадают без parser changes. Остальные **25 records** требуют SVG/MathML namespace representation и явно excluded, а не присвоены fragment runner.
   - Итог — **299 supported / 0 pending / 40 exclusions** из 339 inputs, deterministic repeated bakes и physical preorder включены.

2. **Brave frameset+MathML fixtures.**
   - Добавлены frameset-math-open и frameset-math-closed. Всего **50 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Следующий этап — `tests10.dat`: **2 full-document + 52 foreign-content namespace exclusions**, SHA-256 `2d2624a819c323661e396d864ac23440053127b5ea7adb44a5904f5ceee5fa64`.

3. **Evidence, regressions и cadence.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Regressions — **4/4**, **14.51 s**.
   - После `4.11.27` накопилось 10 пунктов с последней полной matrix. Перед публикацией `4.11.28` выполняются обязательные полная native/WSL compiler/sanitizer matrix и hosted CI по опубликованному SHA; focused gate недостаточен для завершения этого этапа.

4. **Промежуточные результаты полной matrix.**
   - Visual Studio native matrix — **3:47.295**: VS2013 four-configuration, VS2017, VS2019, VS2022 и VS2026 успешны. Compiler/test errors отсутствуют.
   - WSL GCC Debug, Clang Debug, GCC Release и Clang Release — по **1 291/1 291** в каждой configuration. Sanitizer jobs и заключительный manifest gate выполняются; этап пока не публикуется.

5. **Полная matrix и финальная verification.**
   - Общая full matrix — **12:55.848**: Visual Studio native **3:47.295**, WSL matrix **7:45.094**, остальные gates включены. GCC/Clang Debug/Release и GCC/Clang ASan+UBSan — по **1 291/1 291** в каждой configuration.
   - VS2022 Debug — **1 292/1 292**, **35.186 s**; Release — **1 292/1 292**, **36.262 s**. Полный VS2026 CTest — **1 292/1 292**, **20.70 s**. Compiler, sanitizer, leak и manifest errors отсутствуют.
   - Focused gate — **2:36.333**, regressions — **4/4**, **14.51 s**. Manifests — **1 187 cases / 2 292 mappings**, evidence — **0 changed**. После публикации проверяется hosted CI по полному SHA; следующий этап — `tests10.dat`.

## 2026-12-28 — Этап 4.11.27: complete tests8 corpus

1. **Pinned `tests8.dat` и exact inventory.**
   - Добавлены **10 full-document inputs**, **2 664 bytes**, SHA-256 `f3c8b1baece162e7e8c394540cdf9057266bb738bb0ad539a9d9b2f9d365f162`, FNV-1a `0xAE46534C`.
   - Все **297/297 supported comparisons** совпадают на первом differential без новых parser changes; 15 explicit exclusions сохранены. Multiline text, foster formatting и nested adoption проверяют physical preorder и deterministic repeated bakes.

2. **Brave DOM для каждого `tests8` input.**
   - Добавлены отдельные `tests8-01`–`tests8-10` fixtures и manifests, поэтому каждый upstream case имеет независимый browser reference.
   - Все **48 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1. Binary format и C99 ABI не меняются.
   - Следующий этап — mixed `tests9.dat`: **2 full-document + 25 foreign-content namespace exclusions**, pinned SHA-256 `857820f088506a6d20ea6acefbf19c0a6c4de87a39b24988878066397516b36f`.

3. **Focused и полная VS2026 verification.**
   - Focused gate — **2:37.017**: VS2013 **27.128 s**, VS2026 **27.978 s**, manifest/license **1:41.807**, whitespace **0.096 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **19.56 s**. Regressions — **4/4**, **14.22 s**. Manifests — **1 187 cases / 2 292 mappings**, evidence — **0 changed**. Следующий этап — `tests9.dat`.

## 2026-12-28 — Этап 4.11.26: tests7 after-body fragment

1. **`tests7#28` и fragment inventory.**
   - `001180_html50_fragments` использует shared `tests7.dat` и добавляет `<body>X</body></body>` в html context. Полный corpus — **105/105 exact comparisons**, прежние 104 сохранены.
   - After-body fragment behavior уже соответствовал pinned expected tree; дополнительных parser changes и новых feature flags не потребовалось.

2. **Brave и reproducible evidence.**
   - Получен отдельный detached `innerHTML` capture для `tests7#28`. Всего **23 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Source SHA-256, context и browser environment проверяются. Повторные packages deterministic, physical preorder/subtree links корректны. Binary format и C99 ABI не меняются.
   - Следующий этап — `tests8.dat`, **10 full-document inputs**, SHA-256 `f3c8b1baece162e7e8c394540cdf9057266bb738bb0ad539a9d9b2f9d365f162`.

3. **Evidence и regression checks.**
   - `html50_fragment_evidence.py --check`, `comment_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. `tests7#28` source SHA-256 и browser environment проверены.
   - Tokenizer/adoption/fragment/tree regressions — **4/4**, **13.87 s**. Все 287 full-document и 105 fragment comparisons сохранены.
   - Следующий пункт — 4.11.27, `tests8.dat`. Для последующих stages загружены `tests9.dat` (**2 full + 25 namespace exclusions**) и `tests10.dat` (**2 full + 52 namespace exclusions**) с pinned hashes в `TASKS.md`.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:38.094**: VS2013 **27.029 s**, VS2026 **27.520 s**, manifest/license **1:43.441**, whitespace **0.096 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **19.53 s**. Все packages, corpora и registry tests сохранены. Следующий этап — `tests8.dat`.

## 2026-12-28 — Этап 4.11.25: tests7 raw/select/hidden-input recovery

1. **Pinned `tests7.dat` и начальный differential.**
   - Добавлены **34 inputs**, **7 339 bytes**, SHA-256 `aeb9569589c809b1a563c0b163173e8cf980a6a4028cb7c210f19c181b56999a`, FNV-1a `0x081FC961`.
   - Начальный discovery — **280 supported / 7 pending / 15 exclusions**. Fragment record уточнён машинным guard: это `tests7#28`, full-document `#26/#27` поддержаны.

2. **Общий raw foster relocation.**
   - Preorder insertion для fostered raw text обобщён с `plaintext` на RCDATA/RAWTEXT/PLAINTEXT. Для RCDATA entities декодируются, для raw text сохраняются bytes. `tests7#2` с title перед table теперь имеет корректные logical DOM и subtree links.

3. **Select и hidden-input table rules.**
   - Start `input` при открытом full-document select закрывает select и затем обрабатывается в body; synthetic fragment behavior не изменяется.
   - `html5_hidden_input` использует 16-bit attribute indices и case-insensitive exact value `hidden`, сохраняя исходный case атрибута. `type=" hidden"` с пробелом идёт foster path, настоящий hidden остаётся в table.
   - Итог — **287 supported / 0 pending / 15 exclusions**, physical preorder и deterministic repeated bakes включены.

4. **Brave fixtures.**
   - Добавлены foster-raw, select-input, hidden-input и hidden-space. Всего **38 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Следующий этап — `tests7#28` fragment record, затем `tests8.dat`. Public/system DOCTYPE и полный HTML5 не объявляются.

5. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Fragment mapping `tests7#28` проверен отдельно от full-document `#26/#27`.
   - Tokenizer/adoption/fragment/tree regressions — **4/4**, **12.24 s**. Все 287 full-document и 104 fragment comparisons сохранены.
   - Следующий пункт — 4.11.26, `tests7#28`; затем 4.11.27, `tests8.dat` с **2 664 bytes**, SHA-256 `f3c8b1baece162e7e8c394540cdf9057266bb738bb0ad539a9d9b2f9d365f162`.

6. **Focused и полная VS2026 verification.**
   - Focused gate — **2:38.077**: VS2013 **27.486 s**, VS2026 **28.209 s**, manifest/license **1:42.268**, whitespace **0.098 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **19.52 s**. Все packages и registry tests сохранены. Следующий этап — `tests7#28` fragment record.

## 2026-12-28 — Этап 4.11.24: tests6 fragment contexts

1. **Shared upstream input и multiline reader.**
   - `001180_html50_fragments` использует тот же `tests6.dat` из `001186_html50_tree` без копии. Добавлены 13 records: div/caption/colgroup/frameset/body/tr/td/tbody/table/html.
   - Corpus reader сохраняет multiline `#data` и multiline expected text вместо первой строки. Это необходимо для `tests6#7` с leading newline и не меняет expected output из Athena.
   - Начальный differential — **103/104**; `tests6#27` сохранял non-whitespace `foo` в colgroup. Добавлен scoped suppression, итог — **104/104 exact comparisons**, прежние 91 сохранены.

2. **Brave innerHTML oracle для всех новых contexts.**
   - Получены 13 новых captures через detached `element.innerHTML = source`. Всего **22 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Metadata включает context, source size и SHA-256. Повторные packages deterministic, physical preorder/subtree links проверены.
   - `tests6#47` с public/system DOCTYPE остаётся только в full-document exclusion list и не смешивается с fragment records. Binary format и C99 ABI не меняются.

3. **Evidence и regression checks.**
   - `html50_fragment_evidence.py --check`, `comment_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Все 22 browser hashes и source SHA-256 проверяются.
   - Tokenizer/adoption/fragment/tree regressions — **4/4**, **12.14 s**. Все 254 full-document и 104 fragment comparisons сохранены.
   - Следующий пункт — 4.11.25, `tests7.dat`: **34 inputs = 33 full-document + 1 fragment**, **7 339 bytes**, SHA-256 `aeb9569589c809b1a563c0b163173e8cf980a6a4028cb7c210f19c181b56999a`.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:36.359**: VS2013 **27.200 s**, VS2026 **27.958 s**, manifest/license **1:41.092**, whitespace **0.089 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **19.18 s**. Все packages, full-document/fragment corpora и registry tests сохранены. Следующий этап — `tests7.dat`.

## 2026-12-28 — Этап 4.11.23: tests6 table/form/frameset recovery

1. **Pinned `tests6.dat` и inventory.**
   - Добавлены **52 inputs**, **11 065 bytes**, SHA-256 `be16c74d2a9862283262968439c95b9bfce6182ea61055a3c886c28d14f3e01a`, FNV-1a `0x35626CCA`.
   - Начальный discovery — **245 supported / 10 pending / 13 fragment records**. Добавлен отдельный explicit exclusion `tests6#47` для public/system DOCTYPE metadata; input не отбрасывается молча.

2. **Form, button, table и colgroup.**
   - `</form>` удаляет form из open stack через bounded index removal без закрытия descendants; следующий `div` остаётся внутри предыдущего div, как в Chromium.
   - Повторный `button` закрывает предыдущий. Повторный `table` закрывает предыдущий только при table insertion context, поэтому nested tables внутри `td` сохраняются.
   - `colgroup` добавлен в foster target lookup: non-whitespace text размещается перед table, а не внутри colgroup.

3. **Frameset и DOCTYPE.**
   - Однотокенный bounded defer для `param/source/track` сохраняет ordinary body insertion, но отбрасывает void element при непосредственном frameset. `body_required` сохраняет after-head metadata recovery `tests1#93` и не блокирует frameset после premature `</html>`.
   - Empty DOCTYPE поддержан через feature 50/DOM v3. Public/system identifiers по-прежнему не сериализуются и получают явный exclusion.
   - Итог — **254 supported / 0 pending / 14 explicit exclusions** из 268 inputs, physical preorder и deterministic repeated bakes включены.

4. **Brave fixtures.**
   - Добавлены form-recovery, button-recovery, table-recovery, colgroup-text, frameset-void и empty-doctype. Всего **34 Brave Browser 159.1.101.68 documents / 0 DOM differences**, 640×480 DPR 1.
   - Следующий этап — 13 `tests6` fragment records в `001180`; full HTML5 и public/system DOCTYPE не объявляются.

5. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Public/system exclusion и fragment labels проверяются машинно.
   - Tokenizer/adoption/fragment/tree regressions — **4/4**, **11.07 s**. 13 fragment records распределены по existing div/caption/colgroup/frameset/body/tr/td/tbody/table/html contexts; новых CLI names не требуется.
   - Предыдущий `5fcb78b` получил hosted **11/11 success**. Следующий пункт — 4.11.24, эти 13 records в `001180_html50_fragments` без дублирования upstream `tests6.dat`.

6. **Focused и полная VS2026 verification.**
   - Focused gate — **2:37.171**: VS2013 **27.076 s**, VS2026 **28.416 s**, manifest/license **1:41.547**, whitespace **0.096 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **18.53 s**. Все packages, forms/media и registry tests сохранены. Следующий этап — `tests6` fragment records.

## 2026-12-28 — Этап 4.11.22: tests5 raw-text and scripting modes

1. **Pinned corpus и начальный differential.**
   - Добавлен `tests5.dat`: **17 inputs**, **3 160 bytes**, SHA-256 `bf80b927082290541781844906abdcb72f091488f7a11e8b7d9ac00076dd4fce`, FNV-1a `0x9741E7A7`.
   - Начальный discovery — **214/216 exact matches**, `#11` (`p/xmp`) и `#17` (scripting-off noscript) оставались. Прежние 199 full-document comparisons сохранены.

2. **Raw blocks и явный scripting mode.**
   - `xmp/plaintext` добавлены в block lookup, поэтому `p` закрывается до raw block. Это не меняет quirks-mode table rule.
   - Offline `html5-scripting-off` передаётся отдельным internal bool через `parse_manifest` в semantic builder; default остаётся scripting-on. Public config, feature IDs, package flags и ABI не меняются.
   - Scripting-on сохраняет RAWTEXT `noscript`; scripting-off разбирает comments через feature 49. Duplicate directive и HTML5.1 misuse возвращают `invalid argument` в двух negative checks.
   - Итог — **216/216 exact comparisons / 0 pending / 0 excluded**, deterministic repeated bakes и physical preorder включены.

3. **Brave on/off oracle и фактическая настройка.**
   - Добавлены raw-recovery, xmp-recovery, noscript-on и noscript-off fixtures: всего **28 Brave documents / 0 DOM differences**.
   - Первый off-capture с одним `--disable-javascript` показал RAWTEXT и был отклонён. `Emulation.setScriptExecutionDisabled(value=true)` до `Page.navigate` дал ожидаемый comment `</noscript>`; оба механизма теперь применяются в isolated off-capture.
   - Metadata сохраняет `scripting=off`, runner проверяет этот режим. Полный HTML5 и scripting execution не объявляются реализованными.

4. **Evidence и regression checks.**
   - `html50_tree_evidence.py --check`, `document_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Два scripting-mode negative checks проходят.
   - Tokenizer/adoption/fragment/tree regressions — **4/4**, **9.66 s**. Все 216 full-document и 91 fragment comparisons сохранены.
   - Следующий пункт — 4.11.23, `tests6.dat`: **52 inputs = 39 full-document + 13 representation exclusions**, **11 065 bytes**, SHA-256 `be16c74d2a9862283262968439c95b9bfce6182ea61055a3c886c28d14f3e01a`.

5. **Focused и полная VS2026 verification.**
   - Focused gate — **2:34.695**: VS2013 **26.814 s**, VS2026 **27.619 s**, manifest/license **1:40.149**, whitespace **0.091 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **18.41 s**. Все packages и registry tests сохранены. Следующий этап — `tests6.dat`, с 13 fragment records, назначенными отдельному runner.

## 2026-12-28 — Этап 4.11.21: raw-text fragment contexts

1. **Pinned `tests4.dat` и расширенный inventory.**
   - Добавлены **9 fragment inputs** из той же WPT revision: **1 308 bytes**, SHA-256 `792f9bb43b2b233a43b126d456550d17beb533ce0af4a4d24e34f09a68fd44e5`, FNV-1a `0xA774E14B`.
   - `001180_html50_fragments` расширен с 82 до **91 exact comparisons / 0 pending / 1 explicit SVG exclusion**. Full-document `tests1–3` inventory остаётся **199/199** без смешивания форматов.

2. **Raw-text initialization и offline interface.**
   - `parse_html5` инициализирует raw/RCDATA/PLAINTEXT из synthetic context. `raw_name` остаётся null, поэтому весь fragment считывается как text и `</script>` не закрывает synthetic context; comment markup в script остаётся ordinary text.
   - Offline whitelist пополнен `textarea/style/plaintext/head/title/script`. `head` продолжает markup parsing, остальные contexts используют соответствующий raw mode. Negative profile/context/duplicate checks сохранены.
   - `html50_fragment_evidence.py --discover` выводит фактические matches/differences без изменения golden. Результат — **91/91**, physical preorder и subtree links проверены.

3. **Независимый Brave fragment oracle.**
   - `capture_brave.py --fragment-context <name> --fragment-source <file> --dom` выполняет `element.innerHTML = source` на detached element и записывает childNodes как synthetic html children. Metadata включает context, source size и SHA-256; прежние captures без options не меняются.
   - Все **9 Brave Browser 159.1.101.68** captures при 640×480 DPR 1 совпадают с Athena: **0 DOM differences**, повторные packages byte-identical. Binary format и C99 ABI не меняются.

4. **Evidence и regression checks.**
   - `html50_fragment_evidence.py --check`, `comment_evidence.py --check` и manifests успешны: **1 187 cases / 2 292 mappings**, **0 changed**. Комментарий evidence ссылается на обновлённые 91 fragment comparisons.
   - Tokenizer/adoption/fragment/tree regressions — **4/4**, **8.92 s**. Все 17 contexts и три negative option checks проходят.
   - Следующий пункт — 4.11.22, `tests5.dat`: **17 full-document inputs**, **3 160 bytes**, SHA-256 `bf80b927082290541781844906abdcb72f091488f7a11e8b7d9ac00076dd4fce`.

5. **Focused и полная VS2026 verification.**
   - Focused gate — **2:35.135**: VS2013 **27.179 s**, VS2026 **27.699 s**, manifest/license **1:40.134**, whitespace **0.107 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **18.42 s**. Прежние packages, full-document corpus и registry tests сохранены.
   - Предыдущий `a15e625` имеет **10/11 hosted success**; AppleClang Release ожидает macOS runner. Следующий этап — `tests5.dat` с отдельными scripting-on/off records.

## 2026-12-28 — Этап 4.11.20: pinned tests3 tree corpus

1. **Новый upstream inventory.**
   - Добавлен неизменный `tests3.dat` из WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d`: **24 inputs**, **4 601 bytes**, SHA-256 `c4b4d8e0ea3d978c49d1e6a985d427164858b71ec980153c4526ed0c398f43b9`, FNV-1a `0xF0991049`.
   - Начальный discovery: **196/199 exact matches**, три pending (`#3/#12/#24`), прежние 175 comparisons сохранены. Multiline expected text обрабатывается тем же независимым reader.

2. **Restored head и physical preorder.**
   - `html5_restore_head` сообщает о фактическом восстановлении. После raw/void metadata parser возвращается в after-head mode, поэтому последующие comments остаются children of html, а не head.
   - `html5_push_body_token` использует bounded insertion перед существующим sibling, когда ordinary append нарушил бы preorder. Style/script вставляются в head перед comments без второго root и с корректными links/subtree ends.

3. **Numeric LF и quirks-mode table.**
   - Stack-only numeric-reference lookup пропускает ровно один decoded leading LF в `pre/listing/textarea`, включая `&#x0a;`; следующий LF сохраняется. Строки и дополнительные allocations не создаются.
   - DOCTYPE tracking отделён от optional document-node serialization. В quirks mode `<p><table>` сохраняет table внутри p; в standards mode p закрывается, как и прежде.
   - Все **199/199 tests1–3 inputs** совпадают с pinned oracle: **0 pending / 0 excluded**, physical preorder и deterministic repeated bake включены.

4. **Новые Brave fixtures.**
   - Добавлены head-recovery, pre-reference и quirks-table. Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1: все **24 documents / 0 DOM differences**.
   - Новых feature IDs, binary sections и C99 ABI changes нет. PASS относится к трём pinned corpora; полный HTML5 и foreign-content/public-system DOCTYPE не объявляются.

5. **Evidence и regression checks.**
   - Pinned source hash повторно проверен byte-for-byte против загруженного upstream file. `html50_tree_evidence.py --check` и `document_evidence.py --check` возвращают **0 changed**; manifests — **1 187 cases / 2 292 mappings**.
   - Tokenizer/adoption/fragment/tree regressions — **4/4**, **8.13 s**. Полный tree corpus CTest учитывает все 199 inputs и 24 browser comparisons.
   - Предыдущий `38b9389` получил hosted **11/11 success**, включая AppleClang Release. Следующий пункт — 4.11.21, `tests4.dat` с девятью fragment contexts в `001180`.

6. **Focused и полная VS2026 verification.**
   - Focused gate — **2:37.313**: VS2013 **28.531 s**, VS2026 **27.688 s**, manifest/license **1:40.991**, whitespace **0.089 s**. Applications, 111 VS2013 tests и 5/5 committed solutions успешны.
   - Полный VS2026 CTest — **1 292/1 292**, **17.96 s**. Все прежние packages, forms/media/render behavior и registry tests сохранены. Следующий этап — `tests4.dat` fragment parsing.

## 2026-12-28 — Этап 4.11.19: complete tests1/tests2 tree recovery

1. **Frameset, document restoration и scoped closing.**
   - Full-document frameset сохраняет только whitespace text, подавляет non-whitespace content и игнорирует `frame` вне frameset. After-frameset whitespace остаётся child of `html`.
   - `html5_ensure_html` и after-body path восстанавливают существующие html/body и links вместо второго root. Повторный `<html>` объединяет только новые attributes; повторный DOCTYPE игнорируется.
   - `li/dt/dd` закрывают scoped `p` перед обычным list-item recovery. Длинные whitespace runs вставляются сегментами, без посимвольного repeated merge.

2. **Raw-text, plaintext и malformed nodes.**
   - HTML5 raw-end использует ASCII case folding и требует whitespace, `/` или `>` delimiter; incomplete uppercase `</SCRipt` на EOF остаётся raw text. Отдельный helper не меняет legacy HTML raw-end behavior.
   - Fostered `plaintext` вставляет raw text через существующий bounded relocation path. Исправлен физический preorder: `plaintext + text` предшествует table при сохранении logical DOM и sibling/subtree links.
   - Malformed DOCTYPE с `<`-name обрабатывается итеративно. Ordinary text больше не объединяется с comment/PI/DOCTYPE node; trailing `-->` остаётся отдельным text node.
   - Independent expected-tree reader сохраняет multiline text records. Исправлены oracle cases `tests2#46/#48`; expected output не генерируется из Athena.

3. **Полный reviewed inventory и Brave.**
   - `001186` теперь содержит **175 supported / 0 pending / 0 excluded** из pinned `tests1.dat` и `tests2.dat`. Каждый input проходит exact DOM, physical preorder/subtree links и repeated deterministic bake.
   - Добавлены семь fixtures: frameset-content, list-recovery, after-body, raw-end, plaintext, malformed и root-attributes. Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1: все **21 documents / 0 DOM differences**.
   - Evidence `--check` возвращает **0 changed**; `document_evidence.py --check` и manifests успешны. Manifest — **1 187 cases / 2 292 mappings**. Новые feature IDs, sections и C99 ABI не требуются. PASS ограничен двумя pinned files, полный HTML5/foreign-content/public-system DOCTYPE не объявляется.

4. **Regression диагностика и semantic goldens.**
   - Первый focused gate обнаружил дополнительный text node в `001169`: после корректного after-body recovery trailing `\n` сохраняется в существующем body. Нефильтрованный Brave body tail подтверждает `\n` для index и recovery.
   - Index обновлён до **180 nodes / 25 856 bytes / `0xFE1A2457`**, recovery — **26 nodes / 3 776 bytes / `0x2B0D1301`**. Implied/tokens и все layout/glyph/command/RGBA values сохранены byte-identical. Это semantic bugfix без format/ABI change.
   - Tokenizer/adoption/fragment/tree regressions — **4/4**; HTML5 C99/C++11/C++20/deterministic bake smokes — **4/4**. `html50_evidence.py`, document evidence и manifests regenerates проверены успешно. Предыдущий `8b7bd18` получил hosted **11/11 success**.

5. **Вся trailing-whitespace группа и полный CTest.**
   - Диагностический CTest выявил ещё 10 deterministic bake targets той же причины. Каждый новый package проверен: non-whitespace DOM не изменился, trailing body text совпадает с реальным Brave, form/control behavior и rendering проверяются исполняемыми consumers.
   - Обновлены forms — **13 504 / `0xF08E5ED4`**, values — **9 920 / `0x765FE9EB`**, constraints — **11 200 / `0x3283F6BA`**, pattern — **9 664 / `0x90688A21`**, activated — **8 064 / `0xFC817AD5`**, snapshots — **6 336 / `0x888C3065`**, controls — **7 424 / `0xEEDE24AB`**, media — **3 456 / `0x7417E263`**, temporal — **9 536 / `0x0D968B36`**, HTML5.2 delta — **4 032 / `0x74FFF04E`**.
   - Values и temporal получают по одному text node; остальные объединяют trailing whitespace с существующим text node. Numeric string IDs могут меняться через interning; non-whitespace DOM и поведение сохраняются.
   - Полный VS2026 CTest после обновления всех 12 packages — **1 292/1 292**, **17.68 s**. Manifests — **1 187 cases / 2 292 mappings**, reproducible evidence и documentation guards успешны.

6. **Финальный gate и следующий corpus.**
   - Focused VS2013/VS2026 gate завершён успешно за **2:38.759**: VS2013 **27.970 s**, VS2026 **30.134 s**, manifest/license **1:40.520**, whitespace **0.120 s**. Applications, 111 VS2013 tests и 5/5 committed solutions проходят.
   - Следующий пункт — 4.11.20: pinned `tests3.dat`, **24 inputs**, та же WPT revision. Исходный файл получен: **4 601 bytes**, SHA-256 `c4b4d8e0ea3d978c49d1e6a985d427164858b71ec980153c4526ed0c398f43b9`, FNV-1a `0xF0991049`.

## 2026-12-28 — Этап 4.11.18: additional upstream tree corpus

1. **Pinned `tests2.dat` и полный inventory.**
   - Добавлены неизменные 63 inputs из WPT/html5lib `tests2.dat` с той же revision `4ad746aa56904f76f7ae069c404c66de1e30564d` и BSD-3-Clause license.
   - Differential runner читает оба файла и формирует **175 inputs: 157 supported / 18 pending / 0 excluded**. Исходные 112 inputs остаются полностью совместимыми, regressions нет.
   - 45 новых exact matches проверяют physical preorder, sibling links, subtree ends и deterministic repeated bake. Все 18 pending inputs явно перечислены с фактическими differences; полный HTML5 не объявляется.

2. **Evidence и следующий этап.**
   - `tests2#5–8/#13/#19/#26–28/#34/#45/#46/#48/#54/#56–58/#62` остаются `IMPLEMENTING` с причинами в JSON. Они не считаются PASS и не скрываются.
   - Следующий пункт — 4.11.19: frameset suppression, after-body restoration, duplicate doctype, scoped list closing и malformed raw-text/table recovery.
   - Manifest обновлен до **1 187 cases / 2 292 mappings**; 14 Brave fixtures и C99 document-node tests сохранены. Binary format и C99 ABI не меняются после уже опубликованного DOM v3.

3. **Verification текущего дерева.**
   - Focused VS2013/VS2026 gate завершён успешно за **3:15.718**; manifests, applications и repository whitespace проверки проходят.
   - Полный VS2026 CTest — **1 292/1 292**, **24.80 s**. Повторные `html50_tree_evidence.py --check` и `document_evidence.py --check` возвращают **0 changed**.
   - Для предыдущего `69d59a3` получены **10/11 hosted success**; AppleClang Release ожидает macOS runner. Следующий пункт — 4.11.19 с фактическими 18 pending cases.

## 2026-12-28 — Этап 4.11.17: full-document nodes

1. **Feature 50 и DOM section version 3.**
   - Добавлены default-on `ATHENA_HTML50_DOCUMENT_NODES_ENABLED`, optional feature **50**, package flag `0x0020` и DOM v3. Node stride 24 bytes и старые packages/ABI не изменены; новые flags — `DOCTYPE=0x0010`, `PI=0x0020`, существующий `COMMENT=0x0008`.
   - `DOCTYPE` хранит lowercase `name_id`, PI — target в `name_id` и optional data в `text_id`, comment — raw text. Public/system identifiers вне scope. Отдельной section не требуется.
   - `athena_semantic_open_config` проверяет feature 50 для v3 и feature 49 только при наличии comments. Compile-disabled v3 возвращает `NOT_COMPILED`; runtime-disabled возвращает `UNSUPPORTED_FEATURE`. Package flags mask обновлён для `0x0020`.

2. **Full-document parsing и весь upstream corpus.**
   - Реализованы simple DOCTYPE, valid/invalid PI targets, before/inside/after-body comments, implied html/head/body при document nodes перед пустым document, bogus `<!` на EOF и leading-whitespace handling при создании body.
   - `html50_dom.py --document` сравнивает full document с DOCTYPE type 10, PI type 7 и comment type 8. Comparator учитывает leaf nodes и canonical-LF metadata hashes.
   - Все **112/112 tests1 inputs** совпадают с pinned WPT/html5lib expected trees: **0 pending / 0 excluded / 0 differences**. Полный HTML5, foreign content и public/system DOCTYPE не объявляются.

3. **C99 case и реальный Brave.**
   - `001187_html50_document_nodes` проверяет 17 nodes, 16 sections, 2 sequential reads, runtime switches, compile-disabled и repeated/reordered/CRLF bake. Package — **1 216 bytes**, FNV-1a **`0xDF7C8B27`**.
   - Все **14 fixtures** совпадают с реальным **Brave Browser 159.1.101.68**, 640×480 DPR 1, **0 DOM differences**. Новые C99/disabled/corpus/C++20 bake targets — **4/4**, прежние HTML5/tokenizer/adoption/fragment regressions — **8/8**.
   - Manifest — **1 187 cases / 2 292 mappings**, **122 projects VS2013/2017**, **189 modern**, **111 VS2013 tests**, **5/5 solutions**. `AGENTS.md` — **32 734 bytes**, ниже 32 KiB.

4. **Focused и полная compiler matrix.**
   - Focused gate — **6:37.561**: VS2013 **3:03.841**, VS2026 **1:53.910**, manifest/license **1:39.672**, whitespace **0.122 s**. Полный VS2026 CTest — **1 292/1 292**, **24.16 s**.
   - Полная native matrix — **7:41.679**, включая VS2013 Win32/x64 Debug/Release и VS2017/2019/2022/2026. WSL matrix — **16:13.639**: GCC/Clang Debug/Release и GCC/Clang ASan+UBSan по **1 291/1 291** в каждой configuration. Compiler/sanitizer/leak errors отсутствуют.
   - VS2022 Debug и Release — **1 292/1 292** каждый, **1:12.405** и **1:27.674**. Общая full matrix — **26:41.217**. Manifest подтвердил **1 187 cases / 2 292 mappings**, все applications и 5/5 solutions.
   - Предыдущий `94811a9` получил hosted **11/11 success**. Следующий пункт — 4.11.18, дополнительные upstream tree corpora.

## 2026-12-28 — Этап 4.11.16: nested table anchors with trailing formatting

1. **Fostered-anchor recovery.**
   - Диагностика `tests1#31` показала, что после owning table close исходный `a` остаётся в open stack и поглощает trailing `b/X/C`. Простое удаление любого active anchor вызвало regression `tests1#79`, где обычный trailing text должен остаться в исходном anchor.
   - Добавлен per-parser `fostered_anchor_`: flag устанавливается только при реальном foster insertion start `a`. После owning table close такой anchor удаляется из open stack, но остаётся в active list для reconstruction. Обычный trailing text не меняет parent.
   - `tests1#31` теперь совпадает exactly, `tests1#79` и весь прежний adoption corpus сохранены. Все **92 html-root inputs** проходят с **0 pending**; representation exclusions остаются явными.

2. **Brave и regression evidence.**
   - Full `#31` fixture проверен реальным **Brave Browser 159.1.101.68**, 640×480 DPR 1. Все **13 fixtures / 0 DOM differences**, повторные packages byte-identical.
   - HTML5/tokenizer/adoption/fragment regressions — **8/8**, corpus CTest — **1/1**, evidence `--check` — **0 changed**. Manifest — **1 186 cases / 2 290 mappings**.
   - Debug instrumentation удалена. Binary format/C99 ABI не изменены; full HTML5 и excluded document representations не объявляются.

3. **Focused и полная VS2026 verification.**
   - Focused gate — **2:42.462**: VS2013 **28.095 s**, VS2026 **28.511 s**, manifest/license **1:45.736**, whitespace **0.100 s**. Полный VS2026 CTest — **1 288/1 288**, **17.44 s**. Compiler warnings/errors отсутствуют.
   - Следующий пункт — 4.11.17: full-document comments, processing instructions и DOCTYPE representation.

## 2026-12-28 — Этап 4.11.15: scoped block closing и table-owned markers

1. **Scoped block end tags.**
   - Block closing теперь использует `html5_close_scoped`, тогда как table/select/raw-text сохраняют отдельные close paths. `</div>` внутри `marquee` больше не закрывает внешний block через scope boundary; trailing `X` остается внутри `marquee`.
   - WPT `tests1#26` совпадает exactly, прежние table/list/inline regressions сохранены.

2. **Table-owned marker remapping.**
   - `cell_marker_table_` хранится в per-parser state и обновляется через `html5_shift` при foster insertion и `html5_reorder_index` при adoption subtree moves. Индекс больше не устаревает при reorder.
   - Nested `</table>` не очищает marker внешней cell; closing owning table очищает его корректно. WPT `tests1#102` совпадает, final anchor становится sibling внешнего `a`, а не его ребёнком.
   - Временная anchor diagnostics удалена. Промежуточный GCC ASan+UBSan run не обнаружил sanitizer errors; оставшееся отличие было логическим и разрешено remapping, а не скрыто.

3. **Evidence и оставшийся inventory.**
   - `001186` — **91 supported / 1 pending / 20 excluded**; только `tests1#31` остаётся для следующего этапа с trailing `b/X/C`.
   - Добавлены scoped/anchors fixtures. Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1: все **12 fixtures / 0 DOM differences**, повторные packages byte-identical.
   - Regressions — **8/8**, corpus CTest — **1/1**, evidence `--check` — **0 changed**. Manifest — **1 186 cases / 2 289 mappings**. Binary format/C99 ABI не изменены; полный corpus PASS не объявляется.

4. **Focused, полная VS2026 и hosted verification.**
   - Focused gate — **3:05.348**: VS2013 **32.706 s**, VS2026 **32.191 s**, manifest/license **2:00.299**, whitespace **0.131 s**. Полный VS2026 CTest — **1 288/1 288**, **18.09 s**. Compiler warnings/errors отсутствуют.
   - Предыдущий `f4ba3f9` получил hosted **11/11 success**, включая MSVC/GCC/Clang/AppleClang Debug/Release и оба sanitizer jobs.
   - Следующий пункт — 4.11.16, последний `tests1#31` с nested anchors и trailing formatting.

## 2026-12-28 — Этап 4.11.14: extended nested adoption

1. **Case folding и фактическая диагностика.**
   - Временная diagnostics на `tests1#71` показала корректные open/active stacks, но `found=0` и ранний выход до furthest block. Причина: `equal_literal(..., fold_case=true)` приводил к lowercase только первый operand, поэтому canonical `b` не совпадал с uppercase token `B`.
   - `equal_literal` теперь складывает оба operands через ASCII fold при включенном mode; `html5_named` использует case-insensitive matching для HTML5. Debug code удалён до regressions/publication.
   - После исправления `found=1`, `in_scope=1`, furthest block найден, clone/reparent operations формируют expected DOM. WPT `#71–#76` совпадают exactly без регрессий в прежнем adoption corpus.

2. **WPT и Brave evidence.**
   - `001186` — **89 supported / 3 pending / 20 excluded**. Остались только table-formatting `#26/#31/#102`.
   - Longest uppercase fixture проверен реальным **Brave Browser 159.1.101.68**, 640×480 DPR 1. Все **10 fixtures / 0 DOM differences**, повторные packages byte-identical.
   - Regressions — **8/8**, corpus CTest — **1/1**, evidence `--check` — **0 changed**. Manifest — **1 186 cases / 2 287 mappings**. Binary format/C99 ABI не изменены; полный HTML5/adoption PASS не объявляется.

3. **Focused и полная VS2026 verification.**
   - Focused gate — **2:45.465**: VS2013 **30.291 s**, VS2026 **30.466 s**, manifest/license **1:44.605**, whitespace **0.085 s**. Полный VS2026 CTest — **1 288/1 288**, **17.08 s**. Compiler warnings/errors отсутствуют.
   - Следующий пункт — 4.11.15, scoped block closing и table-owned active-formatting markers.

## 2026-12-28 — Этап 4.11.13: table active-formatting markers

1. **Scoped marker cleanup.**
   - `</table>` ищет существующий marker и очищает active formatting только при наличии последующих active entries. Cell-level `i` больше не восстанавливается вне table; `X` остается в outer `b`.
   - Первый blanket variant выявил regression `adoption02#4`: marker от fostered `marquee` без последующих active entries нельзя удалять. Ограниченный lookup сохранил прежний WPT corpus и все supported packages.

2. **WPT и Brave evidence.**
   - `tests1#21` совпадает exactly: `td/i` пуст, table остается в outer `b`, trailing `X` также в outer `b`, без дополнительного `i` вне table.
   - Добавлен markers fixture. Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1: все **9 fixtures / 0 DOM differences**, повторные packages byte-identical.
   - `001186` — **83 supported / 9 pending / 20 excluded**. Regressions — **8/8**, corpus CTest — **1/1**, evidence `--check` — **0 changed**. Manifest — **1 186 cases / 2 286 mappings**. Binary format/C99 ABI не изменены.

3. **Focused и полная VS2026 verification.**
   - Focused gate — **2:43.070**: VS2013 **27.359 s**, VS2026 **28.843 s**, manifest/license **1:46.771**, whitespace **0.080 s**. Полный VS2026 CTest — **1 288/1 288**, **17.25 s**. Compiler warnings/errors отсутствуют.
   - Следующий пункт — 4.11.14, extended nested adoption с точечной диагностикой open/active stacks.

## 2026-12-28 — Этап 4.11.12: nested select recovery

1. **Nested select и active formatting.**
   - Start-tag `select` при уже открытом select закрывает текущий element и не создает nested node. `option`/`optgroup` теперь проходит ordinary active-formatting reconstruction перед close/insert.
   - Нормативный HTML5 special-list не содержит `optgroup`/`option`; оба удалены из `html5_special_node`. Поэтому `</b>` использует no-furthest-block close и сохраняет option внутри восстановленного `b`, вместо лишнего subtree move.
   - WPT `tests1#30/#100` совпадают exactly, все прежние 80 supported и 114 tokenizer comparisons сохранены.

2. **Brave и reproducible evidence.**
   - Select fixture повторяет `<select><b><option><select><option></b></select>X`. Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1, подтвердил original и reconstructed `b/option` ветки и trailing text.
   - Все **8 fixtures / 0 DOM differences**, повторные пакеты byte-identical. Новые captures записываются с LF, hashes вычисляются по canonical LF.
   - `001186` — **82 supported / 10 pending / 20 excluded**. Corpus CTest — **1/1**, evidence `--check` — **0 changed**, regressions — **8/8**. Manifest — **1 186 cases / 2 285 mappings**. Полный HTML5/adoption PASS не объявляется.

3. **Focused и полная VS2026 verification.**
   - Focused gate — **2:48.996**: VS2013 **32.525 s**, VS2026 **29.886 s**, manifest/license **1:46.469**, whitespace **0.096 s**. Полный VS2026 CTest — **1 288/1 288**, **17.23 s**. Compiler warnings/errors отсутствуют.
   - Следующий пункт — 4.11.13: table active-formatting markers и расширенные adoption cases.

## 2026-12-28 — Этап 4.11.11: table colgroup recovery и after-body end tags

1. **Enclosing table и colgroup transitions.**
   - Для `td/th` и explicit table sections используется enclosing real table даже когда foster context отключён внутри cell. Это восстанавливает sibling cells и не помещает следующий `span/th` в предыдущий `td`.
   - `col` получает implied `colgroup`; explicit caption/colgroup/tbody/thead/tfoot выносятся на уровень nearest table. Повторные colgroups внутри cell/body корректно закрывают предыдущую section. WPT `#87/#108/#109` совпадают exactly.

2. **After-body и stray recovery.**
   - `html5_restore_body` восстанавливает существующие html/body и last-child links без выделения памяти или второго root. Stray `</br>` перед документом создает корректную implied structure, а в table context использует foster insertion перед table.
   - `</body>` и `</html>` внутри real table игнорируются. Premature `</html>` до body закрывает head, поэтому последующие `meta/p` размещаются в body. WPT `#93/#110/#111` совпадают exactly.

3. **Corpus и Brave verification.**
   - `001186` — **80 supported / 12 pending / 20 excluded**, регрессий в прежних 74 нет. HTML5/tokenizer/adoption/fragment regressions — **8/8**, corpus CTest — **1/1**, evidence `--check` — **0 changed**.
   - Добавлены tables/recovery/strays fixtures. Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1: все **7 browser comparisons / 0 differences**, повторные пакеты byte-identical.
   - Manifest — **1 186 cases / 2 283 mappings**. Binary format/C99 ABI не изменены; полный HTML5/tree-construction PASS не объявляется.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:49.458**: VS2013 **28.399 s**, VS2026 **29.494 s**, manifest/license **1:51.467**, whitespace **0.082 s**. Полный VS2026 CTest — **1 288/1 288**, **17.17 s**. Compiler warnings/errors отсутствуют.
   - Предыдущий commit `229376a` подтвердил canonical-LF fix hosted: manifests и завершённые compiler/sanitizer jobs успешны. AppleClang Release не был получен runner после нескольких попыток из-за macOS arm64 capacity; compiler/test output отсутствует, это infrastructure cancellation.
   - Следующий пункт — 4.11.12, nested select recovery и active-formatting reconstruction.

## 2026-12-28 — Этап 4.11.10: heading/list scopes, inline end-tags и frame void

1. **Scoped tree-construction rules.**
   - Новый heading перед h1–h6 закрывает уже открытый heading через compact `html5_heading` lookup; WPT `#22/#95/#106` совпадают exactly.
   - `html5_close_inline` останавливается на `html5_special_node`, а table/select/raw-text/block closing сохраняет специальные paths. `html5_close_list_item_start` разрешает address/div/p, но не пересекает nested-list barriers. WPT `#60/#104` совпадают.
   - `frame` добавлен в void lookup: sibling/nested frames и `noframes` больше не становятся детьми предыдущего frame. WPT `#105` совпадает, прежние fragment и frameset regressions сохранены.

2. **WPT и Brave evidence.**
   - `001186` расширен с **68 до 74 exact comparisons**; остальные **18 pending / 20 exclusions** явно учтены. Регрессий в прежних supported нет.
   - Frameset fixture расширен до sibling/nested frames и `noframes`. Новый scopes fixture содержит sibling headings, nested list и `b/cite/div` с текстом `CD`.
   - Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1: все **4 fixtures / 0 DOM differences**. Каждый package повторно запекается byte-identical.

3. **Проверка до focused gate.**
   - HTML5/tokenizer/adoption/fragment regressions — **8/8**; corpus CTest — **1/1**; повторный evidence `--check` — **0 changed**.
   - Manifest — **1 186 cases / 2 279 mappings**. C99 ABI, feature bitmap и binary format не изменены; полный HTML5/tree-construction PASS не объявляется.

4. **Hosted CRLF/LF portability fix и verification.**
   - Hosted run для `505a913` выявил `HTML 5.0 tree reproducible evidence mismatch` во всех configurations. Причина подтверждена локально: FNV browser metadata считался по CRLF working copy, тогда как Git checkout хранит LF. Например, `browser-eof` имел raw `0xA903E68E` и canonical-LF `0x5526BCE6`.
   - Добавлен общий `metadata_content_id` с CRLF→LF normalization для generator/validator; `capture_brave.py` теперь записывает новые metadata с `newline="\n"`. Повторные проверки на CRLF и LF рабочих копиях дают **0 changed** и идентичные manifests.
   - Focused gate — **2:40.478**: VS2013 **28.628 s**, VS2026 **28.377 s**, manifest/license **1:43.374**, whitespace **0.082 s**. Полный VS2026 CTest — **1 288/1 288**, **16.92 s**. Compiler warnings/errors отсутствуют.
   - Следующий пункт — 4.11.11, table colgroup recovery и after-body end tags.

## 2026-12-28 — Этап 4.11.9: processing boundary, after-head recovery и frameset root

1. **Tokenizer и head recovery.**
   - Проверка processing opener теперь допускает ровно два оставшихся byte: terminal `<?` возвращает processing token вместо literal `<?` text. Все **114** прежних tokenizer differentials сохранены.
   - `html5_restore_head` восстанавливает existing head и last-child links линейным bounded traversal для after-head metadata. `link` больше не вставляется между head/body; `</p>` в head игнорируется. WPT `tests1#40/#86/#92` совпадают exactly.

2. **Full-document frameset.**
   - Frameset перед body создается после implied head, а не внутри body. `html5_ensure_body` обнаруживает existing frameset и не добавляет body после его явного закрытия. Прежний fragment-specific frameset path сохранён.
   - Добавлен `<frameset><frame></frameset>` fixture. Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1, подтвердил `head/frameset/frame`; Athena comparison — **0 differences**, повторный bake byte-identical.

3. **Corpus и regressions.**
   - `001186` — **68 supported / 24 pending / 20 excluded**; четыре новых exact WPT comparisons, регрессий в предыдущих 64 нет. Всего **3 Brave DOM comparisons / 0 differences**.
   - HTML5 smoke/C++11/C++20/disabled/bake/tokenizer/adoption/fragment regressions — **8/8**. Corpus CTest — **1/1**, evidence `--check` — **0 changed**.
   - Manifest — **1 186 cases / 2 275 mappings**. Public C99 ABI, feature bitmap и binary format не изменены; полный HTML5/tree-construction PASS не объявляется.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **2:44.321**: VS2013 **29.460 s**, VS2026 **29.806 s**, manifest/license **1:44.951**, whitespace **0.081 s**. Compiler warnings/errors отсутствуют.
   - Полный VS2026 Debug build успешен; полный CTest — **1 288/1 288**, **17.49 s**. Следующий пункт — 4.11.10, heading/list scopes, inline end-tags и frame void.

## 2026-12-28 — Этап 4.11.8: EOF document structure и image alias

1. **Bounded HTML5 tree-construction fixes.**
   - Full-document EOF создает implied `head/body` через существующие bounded helpers, если документ ещё не завершён. Empty document `tests1#62` и structural cases `#4/#5/#7/#8` получают корректное дерево.
   - `</body>` и `</html>` до начала body игнорируются. EOF после реального закрытия документа не создает второй `html`; regression test первоначально обнаружил такой лишний root, после исправления все четыре прежних HTML5 packages снова byte-identical.
   - Case-insensitive start-tag `image` заменяется на `img` до обычного body/void/intern path. Fragment behavior, C99 ABI, feature bitmap и binary format не изменены.

2. **Upstream и реальный Brave evidence.**
   - `001186_html50_tree` расширен с **51 до 64 exact WPT comparisons**; остальные **28 pending / 20 exclusions** явно сохранены. Регрессий в исходных 51 supported нет.
   - Добавлены `<html><head>` и `<p><IMAGE></p>` fixtures. Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1, подтвердил implied `head/body` и `p/img`; оба Athena DOM comparisons имеют **0 differences**.
   - `html50_tree_evidence.py` повторно запекает fixtures, сравнивает пакеты и canonical DOM с committed browser metadata, используя repository-relative pair paths для Windows drive letters. Обычные tests не требуют browser или network.

3. **Проверка до focused gate.**
   - Повторный corpus/evidence `--check` — **64 supported / 0 differences / 0 changed**; новый CTest — **1/1**. HTML5 smoke/C++11/C++20/disabled/deterministic bake regressions — **5/5**.
   - Manifest — **1 186 cases / 2 272 mappings**, **119 projects VS2013/2017**, **185 modern**, **109 native tests**, **5/5 solutions**. `AGENTS.md` — **32 650 bytes**. Полный HTML5/tree-construction PASS не объявляется.

4. **Focused и полная VS2026 verification.**
   - Focused gate — **3:35.886**: VS2013 **1:04.284**, VS2026 **28.776 s**, manifest/license **2:02.672**, whitespace **0.137 s**. Compiler warnings/errors отсутствуют.
   - Полный VS2026 Debug build успешен; полный CTest — **1 288/1 288**, **17.86 s**. Все прежние packages, renderer/application и corpus regressions проходят.
   - Следующий пункт — 4.11.9: processing boundary, after-head recovery и full-document frameset.

## 2026-12-28 — Этап 4.11.7: pinned tree-construction corpus

1. **Upstream inventory и независимый oracle.**
   - Добавлен `001186_html50_tree` с неизменным WPT/html5lib `tests1.dat` из revision `4ad746aa56904f76f7ae069c404c66de1e30564d` и BSD-3-Clause license. Все **112 inputs** учтены: **51 supported exact DOM comparison / 41 pending / 20 explicit exclusions**.
   - `tools/html50_tree_evidence.py` самостоятельно читает expected trees, канонизирует attribute order и сравнивает с фактическим `athena_bake --semantic` output. Ожидаемые деревья не генерируются из Athena.
   - Exclusions относятся к document-level DOCTYPE/PI, full-document comments и другим отдельным document representations. Pending inputs остаются `IMPLEMENTING`; полный HTML5/tree-construction/foreign-content PASS не объявляется.

2. **Linear validation и deterministic execution.**
   - Каждый supported package проверяет exact element names/children/text, physical preorder, parent ranges, sibling links и subtree ends. Повторный bake сравнивается байт-в-байт.
   - Новое совпадение pending input требует явного обновления reviewed support list; supported mismatch, unaccounted label и nondeterministic output завершают runner ошибкой. `--discover` показывает фактические deltas без изменения evidence.
   - Work dirs изолированы по platform/PID. C99 ABI, binary package format и matched loading не изменены.

3. **Интеграция и документация.**
   - Добавлены `athena_html50_tree_corpus`, English case/docs, coverage mappings и machine-readable inventory guards. Повторные `--bake --check` дают **51/51 supported, 0 differences, 0 changed**; focused CTest — **1/1**.
   - Manifest — **1 186 cases / 2 270 mappings**, **119 projects VS2013/2017**, **185 modern**, **109 native tests**, **5/5 solutions**. Прежние fragment docs исправлены на фактические **82 supported / 0 pending** и feature 49 comment case.
   - `AGENTS.md` — **32 650 bytes**, ниже 32 KiB. Build artifacts остаются только в `build/`.

4. **Фактическая verification.**
   - Focused gate — **6:55.942**: VS2013 **3:07.964**, VS2026 **2:01.998**, manifest/license **1:45.888**, whitespace **0.076 s**. Compiler errors/warnings отсутствуют.
   - Полная VS2026 Debug сборка успешна; полный CTest — **1 288/1 288**, **26.84 s**. `athena_conformance --smoke` проверил **1 186 cases**, native windows, navigation и zero-diff visuals.
   - Предыдущий portability fix `f711dcb` получил hosted **11/11 success**, включая GCC/Clang ASan+UBSan и оба AppleClang jobs. Следующий пункт — 4.11.8, EOF document structure и `image`→`img`.

## 2026-12-28 — Этап 4.11.6: GCC portability fix

- Hosted run [`52187700242`](https://github.com/wh1t3lord/athena/actions/runs/52187700242) для `08aeed2` выявил GCC `-Werror=extra`: смешивание enum и unsigned в conditional expression при вычислении `allowed_flags` в semantic DOM validation.
- Оба результата conditional expression приведены к `uint16_t`; behavior, package format и ABI не изменены.
- VS2013 Win32 Debug compile-disabled/default consumers и package directory — успешно; VS2026 Debug — **5/5 focused tests**; WSL GCC ASan+UBSan — **5/5 focused tests**, включая deterministic bake. Compiler/sanitizer failures после исправления отсутствуют.

## 2026-12-28 — Этап 4.11.6: versioned comment nodes

1. **Feature 49 и DOM section version 2.**
   - Добавлены default-on `ATHENA_HTML50_COMMENTS_ENABLED`, optional feature **49**, `ATHENA_PACKAGE_HTML5_COMMENTS=0x0010` и `ATHENA_DOM_NODE_COMMENT=0x0008`. Manifest `html5-comments` включает feature и version 2 только для comment-bearing packages; остальные packages и goldens остаются version 1 и byte-identical.
   - Comment node хранит raw text как `TEXT | COMMENT`, `name_id=INVALID`, а не element/tag. `name_id` и text flags проходят semantic validation только в version 2. Directory/writer/loader принимают version 2 исключительно для `ATHENA_PACKAGE_SECTION_DOM`; остальные section versions не изменены.
   - `athena_semantic_open_config` проверяет runtime feature: disable возвращает `UNSUPPORTED_FEATURE`. Compile-disabled version 2 возвращает `NOT_COMPILED`. Прежний `athena_semantic_open` остаётся default-on wrapper, matched loading по-прежнему делает два reads без parsing или allocations.

2. **After-body behavior и evidence.**
   - `</html><!--abc-->` получает implied `head`, `body` и comment после body. Fragment-specific `</html>` отмечает after-body, даже когда end tag игнорируется. Comment text не проходит entity decoding.
   - Реальный **Brave Browser 159.1.101.68**, 640×480 DPR 1: canonical fragment DOM **0 differences**. `html50_dom.py --fragment` сравнивает children браузерного `html` плюс siblings после него; прежние full-document comparisons сохраняют прежний comment filtering.
   - `001185_html50_comments`: C99, compile-disabled, C++20 repeated/reordered/CRLF bake и воспроизводимый JSON/manifest. Пакет — **1 024 bytes**, 23 sections, after-body `abc`. Evidence `--check` — **0 changed**.
   - `001180_html50_fragments` — **82 supported / 0 pending / 1 explicit SVG exclusion**. Full HTML5/foreign-content conformance не объявляется. Manifest — **1 185 cases / 2 268 mappings**, **119 projects VS2013/2017**, **185 modern**, **109 native tests**, **5/5 solutions**. `AGENTS.md` — **32 637 bytes**, ниже 32 KiB.

3. **Native verification и version regressions.**
   - C99 подтверждает feature 49 в `optional_features[3]`, DOM v2, raw `abc`, after-body order и runtime disable. Compile-disabled consumer получает `NOT_COMPILED`, C++20 bake повторяет golden, evidence и real Brave comparison успешны.
   - `000023_package_directory` обновлён: DOM v2 принимается, неизвестная версия CSS по-прежнему отклоняется. Это сохраняет negative version check без ложного ожидания отказа для нового supported version.
   - Focused gate — **6:22.952**: VS2013 **2:40.929**, VS2026 **1:50.916**, manifest/license **1:50.749**, whitespace **0.343 s**. Полный VS2026 Debug CTest — **1 287/1 287**, **61.37 s**.
   - WSL Clang Debug — **1 286/1 286**, **26.69 s**; Clang ASan+UBSan с leak detection и `halt_on_error` — **1 286/1 286**, **37.07 s**. Compiler warnings, sanitizer и leak reports отсутствуют; `git diff --check` успешен, artifacts не публикуются.

## 2026-12-28 — Этап 4.11.5: frameset-root fragment

1. **Frameset document structure.**
   - `html#8` создаёт `head`, закрывает его и вставляет `frameset` вместо implied `body`. Отдельный fragment flag подавляет последующий `span`, nested frameset и non-whitespace content; whitespace обрабатывается обычным text path.
   - Правило действует только для HTML fragment с явным `frameset`; `frameset#80` продолжает использовать прежний context end/frame behavior. Binary package/ABI и matched loading не изменены.

2. **Corpus evidence.**
   - Supported inventory — **81 comparison / 0 DOM differences**, включая `adoption01#18`. Pending только `html#79`: comment-node serialization и after-body placement. SVG exclusion сохранён.
   - MSVC baker подтвердил все 81 comparison и evidence `--check` — **0 changed**. Manifest — **1 184 cases / 2 266 mappings**, **116+181 projects**, **107 native tests**, **5/5 solutions**.

3. **Verification и adoption evidence isolation.**
   - Focused native gate — **2:25.963**: VS2013 **21.371 s**, VS2026 **25.288 s**, manifest/license **1:39.217**, whitespace **0.076 s**. Повторный полный VS2026 CTest — **1 283/1 283**, **40.87 s**.
   - Параллельный native/WSL runs выявили общий adoption work directory: разные `a`/`b` inputs и отсутствующий `case.athb`. `html50_adoption_evidence.py` теперь использует platform/PID subdirectory, как fragment evidence. Повторные parallel suites проходят без cross-writer races.
   - WSL Clang Debug — **1 282/1 282**, **27.41 s**; Clang ASan+UBSan — **1 282/1 282**, **35.06 s**. Compiler/sanitizer failures отсутствуют; `git diff --check` успешен.

## 2026-12-28 — Этап 4.11.4: empty HTML fragment

1. **Implied document structure и corpus correctness.**
   - `html#81` при fragment EOF без children вызывает существующие bounded `html5_ensure_head` и `html5_ensure_body`: output содержит пустые `head` и `body`, без runtime DOM construction и без изменения package/ABI.
   - Corpus reader для пустого `#data` больше не передаёт `#errors` как HTML text. Это устраняет ложный text node и фиксирует корректный upstream input, а не меняет expected tree.
   - Supported inventory — **80 comparisons / 0 differences**, включая `adoption01#18`. Pending `html#8` — frameset-root handling, `html#79` — comment-node serialization и after-body comment placement; SVG exclusion сохранён.
   - MSVC baker подтвердил все 80 comparisons и evidence `--check` — **0 changed**. Manifest — **1 184 cases / 2 266 mappings**, **116+181 projects**, **107 native tests**, **5/5 solutions**.

2. **Native verification.**
   - Focused gate — **2:38.324**: VS2013 **26.556 s**, VS2026 **28.010 s**, manifest/license **1:43.652**, whitespace **0.092 s**. Полный VS2026 CTest — **1 283/1 283**, **42.03 s**.
   - Compiler warnings/errors отсутствуют; `git diff --check` успешен, artifacts остаются только в `build/`.

3. **Clang verification.**
   - WSL Clang Debug — **1 282/1 282**, **27.61 s**; Clang ASan+UBSan — **1 282/1 282**, **33.99 s**. Общее время build/test runs — **1:25**. Compiler/sanitizer failures отсутствуют.

## 2026-12-28 — Этап 4.11.3: colgroup/table-body/row/cell fragment modes

1. **Synthetic table context и suppression по scope.**
   - Добавлены `colgroup`, `tbody`, `tr`, `td` contexts. `colgroup` получает synthetic table context для `col`, tbody/row — для foster insertion и implicit `tbody/tr`. `td` остаётся cell mode: обычный text и inline content не foster-ятся наружу.
   - Suppression выполняется только вне реального table в open stack: nested table сохраняет собственные `tbody/tr/td`. `tr` в row context и повторные cells в cell context подавляются только при отсутствии реальной table.
   - Active `a` закрывается перед новой row/cell structure. Это сохраняет WPT order `a`, затем `tr`, без удаления fostered node при context removal.

2. **Table-scoped close и nested cells.**
   - `html5_close_table_scoped` закрывает `td/th/tr/tbody/thead/tfoot` только выше текущего table context, не пересекая synthetic fragment context и не закрывая nested real table. Обычный parser использует прежний `html5_close_to` fallback.
   - Для structural tokens в cell mode отдельно ищется ближайший real table: `<table><td><td>` получает общий `tbody/tr` и две sibling cells. После `</table>` новая cell закрывает прежнюю и вставляется в fragment row.
   - Все operations используют существующие bounded open/active/foster arrays и iterative linear remapping. Binary format, public C99 ABI и matched loading не изменены.

3. **79-case differential и исправление labels.**
   - Добавлены colgroup `#36–37`, tbody `#38–47`, tr `#48–58`, td `#59–74`: **79 supported comparisons / 0 DOM differences**, включая `adoption01#18`. Pending: `html#8/#79` — comment-node serialization, `html#81` — empty document structure. SVG exclusion сохранён.
   - Предыдущий `001180` inventory ошибочно называл `colgroup#34–35`; фактически `#20–35` — caption, `#36–37` — colgroup. Документация и TASKS исправлены: 4.11.2 относится только к 16 caption cases, colgroup относится к 4.11.3. Счётчики 40/42 и 79/3 соответствуют фактическому corpus.
   - MSVC baker повторно прошёл все 79 comparisons, physical preorder/subtree checks и три negative options. Evidence `--check` — **0 changed**. Manifest — **1 184 cases / 2 266 mappings**, **116+181 projects**, **107 native tests**, **5/5 solutions**. Полный fragment PASS не объявляется.

4. **Compiler verification и evidence isolation.**
   - Focused native gate — **2:51.118**: VS2013 **28.269 s**, VS2026 **30.298 s**, manifest/license **1:52.453**, whitespace **0.082 s**. Полный VS2026 CTest — **1 283/1 283**, **46.69 s**.
   - Первый параллельный native/WSL run выявил общий `build/html50-fragment-evidence/case.athb` collision, а не parser regression. Work directory теперь включает platform и PID, поэтому independent native/WSL evidence writers не перезаписывают packages друг друга.
   - Повторные Clang Debug — **1 282/1 282**, **26.80 s**, и Clang ASan+UBSan — **1 282/1 282**, **35.19 s**. `git diff --check` успешен, artifacts не публикуются.

## 2026-12-28 — Этап 4.11.2: caption fragment insertion mode

1. **Bounded caption/colgroup rules.**
   - Offline `--html5-fragment` принимает `caption` и `colgroup`. Caption использует lookup девяти table-structure tags (`caption/col/colgroup/tbody/tfoot/thead/td/th/tr`) только для fragment suppression; nested `table` и inline `span` обрабатываются существующим tree builder.
   - Colgroup игнорирует `a` перед `col`, а context end tag проходит существующий suppression path. Обычный HTML5 parsing и binary package/ABI не изменены.
   - Negative unsupported-context check перенесён с поддерживаемого теперь `caption` на `noscript`, который остаётся вне registered fragment contexts.

2. **001180 differential.**
   - Cases `#20–35` caption добавлены к corpus: **40 supported comparisons / 0 DOM differences**, **42 pending**, **1 excluded**. `adoption01#18` сохранён. Colgroup `#36–37` реализован и проверен отдельно в 4.11.3.
   - MSVC baker подтвердил все 40 comparisons, physical preorder/subtree invariants и три negative options. Evidence `--check` — **0 changed**. Manifest — **1 184 cases / 2 266 mappings**, **116+181 projects**, **107 native tests**, **5/5 solutions**.
   - Root/case docs, README и `AGENTS.md` обновлены на восемь contexts: `html/body/div/table/select/frameset/caption/colgroup`. Полный fragment PASS не объявляется.

3. **Native verification.**
   - Focused gate — **2:50.453**: VS2013 **29.447 s**, VS2026 **30.330 s**, manifest/license **1:50.557**, whitespace **0.100 s**. Полный VS2026 CTest — **1 283/1 283**, **45.41 s**.
   - Compiler warnings/errors отсутствуют; `git diff --check` успешен, build artifacts остаются только в `build/`.

4. **Clang verification.**
   - WSL Clang Debug — **1 282/1 282**, **28.68 s**; Clang ASan+UBSan — **1 282/1 282**, **36.19 s**. Общее время build/test runs — **1:29**. Compiler/sanitizer failures отсутствуют.

## 2026-12-27 — Этап 4.11.1: select/frameset fragment insertion modes

1. **Context behavior без изменения package/ABI.**
   - Offline `--html5-fragment` принимает дополнительно `select` и `frameset` наряду с `html/body/div/table`. Registration использует прежний bounded context buffer и `UNSUPPORTED_FEATURE` для остальных names.
   - `tests_innerHTML_1#75` использует существующий context-end suppression, `#76` игнорирует `input` только в `select`, `#77` сохраняет `keygen` и `option`, `#78` получает текст `<option>` внутри `textarea`. `frameset#80` создаёт `frame` после ignored context end tag.
   - Правила действуют только для fragment context и не меняют обычный HTML5 tree builder. Binary header, sections, feature bitmap и matched two-read loading не изменены.

2. **001180 corpus и evidence.**
   - `INNER_SUPPORTED` дополнен cases `#75–78/#80`: теперь **24 supported comparisons / 0 DOM differences**, включая `adoption01#18`. Остальные **58** caption/colgroup/row/cell/raw-text/comment cases явно `IMPLEMENTING`; SVG exclusion и отсутствие comment-node serialization сохранены.
   - Фактический MSVC baker повторно выполнил весь supported corpus: **24/24 exact**, physical preorder/subtree validation успешны, три negative option checks проходят. `--check` воспроизводит JSON/manifest с **0 changed files**.
   - README/root docs/`AGENTS.md` обновлены на contexts `html/body/div/table/select/frameset`; old historical records не переписаны. Manifest остаётся **1 184 cases / 2 266 mappings**, **116 projects VS2013/2017**, **181 modern**, **107 native tests**, **5/5 solutions**.

3. **Фактическая verification.**
   - Focused native gate — **3:15.172**: VS2013 **1:02.288**, VS2026 **29.575 s**, manifest/license **1:43.222**, whitespace **0.071 s**. Полный VS2026 CTest — **1 283/1 283**, **56.57 s**.
   - WSL Clang Debug — **1 282/1 282**, **45.23 s**; Clang ASan+UBSan — **1 282/1 282**, **35.54 s**. Compiler/sanitizer errors отсутствуют. `git diff --check` успешен, build artifacts не публикуются.

## 2026-12-27 — Этап 4.10: bounded live DOM mutations

1. **Feature 48 и caller-owned arena.**
   - Добавлены default-on `ATHENA_DOM_MUTATIONS_ENABLED`, feature **48** и независимые runtime switches для session, events и growth. Feature не добавляется в serialized bitmap: старые packages, section IDs/strides, header и двухпроходная загрузка не изменены.
   - `athena_dom_session_config_create/layout/open/release` используют exact aligned caller layout с checked 32-bit extents и 16-bit node/string/slot limits. Нулевые capacities наследуют source counts; тест задаёт 32 исходных nodes + 16 reserve slots, 16 dirty ranges и 32 form scratch records.
   - Видимые preorder nodes хранятся в одном массиве с detached subtrees после visible range. Generation slots отделены от transient indices. String IDs стабильны: исходная sorted lookup сохранена, дополнительные строки ищутся полным byte comparison без unbounded cache.
   - Mutable semantic image использует host-only lookup перед string bytes; он содержит arena pointers и никогда не сериализуется. `athena_dom_find_id`, form owner resolution и новые ID attributes работают с live nodes, включая input вне form subtree через `form=`. Baked `id_lookup` view обнуляется, чтобы caller не прочитал устаревшие node indices после мутаций.

2. **Structural mutations и generation-safe handles.**
   - Реализованы create element/text, insert-before, attribute/text edits, detach/reattach и destroy. Table helpers создают implicit `tbody`, строки и ячейки по `HTMLTableElement` behavior. Detach сохраняет handle/subtree, destroy инвалидирует поколение; повторное использование slot выдаёт новое поколение.
   - Rotation выполняется без temporary subtree buffer: linear reversal, in-place cycle-leader inversion permutation `new→old` в `old→new`, remapping links и обратное распространение `subtree_end`. Empty-node attribute sentinels сдвигаются вместе со вставкой, исключая перекрёстные ranges.
   - Dirty ranges coalesced и bounded. Structural edits консервативно инвалидируют visible document, чтобы прежние ranges не указывали на перемещённые nodes. Consume с insufficient capacity сохраняет очередь.
   - Тест проверяет `parent < child`, `first_child == index + 1`, `next_sibling == subtree_end`, reorder двух строк/ячеек, два одновременных live ID lookups и detached external form owner.

3. **Forms, constraints и synchronous events.**
   - `athena_dom_set_value`, checked/selected setters используют существующие HTML5 form algorithms и mutable lookup. Radio/select groups обновляются согласованно; reset восстанавливает defaults и сохраняет custom validity. `form=` dynamic owner добавляет поле в data set, destroy удаляет его.
   - `ATHENA_DOM_MUTATION_USER_EDIT` отделяет реальный ввод от programmatic assignments для `tooShort`/`tooLong`; UTF-16 units вычисляются из UTF-8. `setCustomValidity` выставляет 16-bit custom error, form validation возвращает generation-safe invalid handles с size query/capacity behavior.
   - `athena_dom_form_encode` переиспользует snapshot/submission pipeline, включая exact textarea CRLF. C99 callbacks синхронны и принадлежат caller thread; это mutation notifications, а не JavaScript bubbling. Reentrant mutation возвращает `BUSY`.

4. **Fixed capacity и bounded reserve.**
   - Fixed arena без allocator возвращает `OUT_OF_MEMORY`. `ATHENA_REALLOCATION_ENABLED=0` сохраняет compiled DOM, но reserve возвращает `NOT_COMPILED`. `ATHENA_DOM_MUTATIONS_ENABLED=0` физически убирает session implementation; minimal/disabled compile guards отдельно проверены.
   - Reserve требует matched allocate/deallocate callbacks, runtime reallocation и явный `max_memory_bytes`. Новый arena полностью строится до публикации, failure сохраняет прежний state. Handles, detached nodes, strings, form state и dirty ranges сохраняются; borrowed views должны быть получены заново.
   - Основной тест использует fixed 65 536-byte buffer и 131 072-byte growth budget; failed second allocation оставляет session рабочей. Отдельный fixed consumer проверяет compile-off reserve.

5. **001184 и фактический Brave differential.**
   - Package — **4 096 bytes**, 32 initial nodes, profile 10/CSS3, два sequential reads. Добавлены English docs/case README, C99 main, compile-disabled, no-reallocation, C++20 repeated/reordered/CRLF bake и воспроизводимый JSON/manifest.
   - **Brave Browser 159.1.101.68**, 640×480 DPR 1: **11 CDP/network records**. `Input.insertText` подтверждает user `tooShort`/`tooLong`; programmatic length changes игнорируются, custom error переживает reset, real GET содержит exact CRLF, table detach сохраняет JS reference, reattach восстанавливает порядок.
   - Все пять focused tests проходят, включая Python evidence (`0 changed`) и deterministic bake. Focused Clang ASan+UBSan также прошёл все пять tests. Динамический CSS/layout, JavaScript execution и полный DOM conformance не объявляются.
   - Manifest — **1 184 cases / 2 266 mappings**, committed solutions — **116 projects VS2013/2017**, **181 modern**, **107 VS2013 tests**, **5/5 solutions**. `AGENTS.md` — **32 400 bytes**, ниже 32 KiB. Source/license/solution/evidence guards успешны.

6. **Фактическая native verification.**
   - Полный VS2026 Debug CTest на итоговом коде — **1 283/1 283**, **51.05 s**. Все прежние immutable package/render/parser regressions и 1 094 registry invocations проходят.
   - Финальный focused gate — **6:26.120**: VS2013 **2:57.784**, VS2026 **1:51.801**, manifest/license **1:36.419**, whitespace **0.100 s**. VS2013 Win32/x64 × Debug/Release и VS2026 configurations успешны, включая no-reallocation и compile-disabled consumers.
   - VS2013 C4127 от macros устранён typed `span/take` helpers с проверкой overflow, без warning suppressions. Minimal/disabled configurations получили отдельные compile guards для live-only helpers.
   - Non-HTML5 images получают `PROFILE_MISMATCH`; zero-length initialization копии не вызывается с null source. Reentrant reserve и повторная form validation из invalid callback возвращают `BUSY`, исключая recursive dispatch. `git diff --check` успешен, artifacts остаются только в `build/`.

7. **Финальная Clang verification.**
   - Полный WSL Clang Debug на итоговом дереве — **1 282/1 282 tests**, **23.94 s**. Полный Clang ASan+UBSan с leak detection и `halt_on_error` — **1 282/1 282 tests**, **30.46 s**. Общее время build/test runs — **6:05**.
   - Reentrant value/reserve/invalid-validation checks выполняются и под sanitizer. Compiler errors, ASan, UBSan и leak reports отсутствуют.

## 2026-12-27 — HTML 5.3 hosted acceptance

- Commit `e5176839e9279cff91e0f04d9a81e5612542c697` проверен run [`52151576569`](https://github.com/wh1t3lord/athena/actions/runs/52151576569): **11/11 jobs success**, включая manifests, MSVC/GCC/Clang/AppleClang Debug/Release и GCC/Clang ASan+UBSan.
- AppleClang Debug в этом run также успешен; прежняя отмена job `161235034078` была связана только с недоступностью hosted runner и не воспроизвелась. Новых compiler/test failures в HTML5.3 delta нет.

## 2026-12-27 — Этап 4.9: HTML 5.3 delta behavior

1. **Feature/profile и совместимость binary packages.**
   - Добавлены default-on `ATHENA_HTML53_ENABLED`, optional feature **47**, profile **10** и независимый runtime switch. Для profile 10 требуются base 42 и deltas 45/46/47; compile-disabled возвращает `NOT_COMPILED`, runtime disable — `UNSUPPORTED_FEATURE`.
   - Manifest directive `html53-delta` включает feature 47 только для HTML5.3 packages. Автоматическое добавление нового bit в прежние packages отклонено: regression bake подтвердил byte-identical `shared_strings`, `source_to_pixel`, `zoom`, `semantic`, `stream`, `layout` и `paint` goldens.
   - Public C99 structs, section IDs/strides и binary header не изменены. `html5.3` использует прежний общий HTML5 parser для сохранения совместимости существующих packages; полный профиль не объявляется.

2. **Removed form controls и bounded international email.**
   - `object` и `applet` исключены из form data в HTML5.3. Фактический Chromium сохраняет `object.form`, поэтому проверяется именно отсутствие submission fields, а не null owner.
   - Non-ASCII local part отклоняется с `typeMismatch`, Unicode domain принимается и преобразуется через RFC 3492 punycode: `User@пример.рф` → `User@xn--e1afmkfd.xn--p1ai`. Multiple-email tokens обрабатываются последовательно.
   - IDNA использует stack buffers: максимум 64 codepoints на label и 256 output bytes, UTF-8 validation, 63-byte label limit. Heap, внешняя IDNA dependency и unbounded cache отсутствуют. Disabled compile path физически исключает код delta; отдельные warnings для disabled-only variables устранены.

3. **001183 и реальный Brave differential.**
   - Добавлены C99 main, compile-disabled, C++20 deterministic/reordered/CRLF bake, English docs, expected headers, golden package, browser JSON и DOM summary. Evidence generator возвращает **0 changed files**.
   - **Brave Browser 159.1.101.68**, 640×480 DPR 1: canonical DOM **0 differences**, **11 exact value/validity/GET comparisons**, **9 invalid controls**, exact UTF-8 GET без object/applet fields.
   - `tools/html53_delta_evidence.py --check`, три executable tests, Python corpus и обе coverage mappings проходят. Manifest содержит **1 183 cases / 2 264 mappings**, committed solutions — **111 projects VS2013/2017**, **175 modern**, **104 VS2013 tests**, **5/5 solutions**.

4. **Фактическая локальная верификация.**
   - Полный VS2026 Debug CTest — **1 278/1 278**. Повторный focused gate на итоговом коде — **8:44.011**: VS2013 **3:36.826**, VS2026 **2:17.445**, manifest/license **2:49.588**, whitespace **0.136 s**.
   - VS2013 Win32/x64 × Debug/Release и VS2026 все конфигурации прошли. Source, license, solution, expected-header LF и whitespace guards успешны; `AGENTS.md` — **32 536 bytes**, ниже 32 KiB. Build artifacts остаются только в `build/`.
   - Первый Clang ASan+UBSan run выявил `stack-use-after-scope` в `athena_detail_html50_email_value`: temporary IDNA buffer покидал scope до percent-encoding. Исправление записывает punycode напрямую в caller output внутри lifetime buffer, без дополнительной памяти. Targeted ASan test `athena_html53_delta_smoke` после исправления прошёл **1/1**. Полные WSL Clang Debug и ASan+UBSan на итоговом коде — **1 277/1 277 tests** каждый; test time **32.83 s** и **34.48 s**, последовательные build/test runs — **8:53**.

## 2026-12-27 — Hosted HTML 5.2 infrastructure result

- Run [`52142672312`](https://github.com/wh1t3lord/athena/actions/runs/52142672312) для полного SHA `265caad634de20a5c1d1dad22302031f7b133bf9` завершён: **10/11 jobs success**, включая MSVC/GCC/Clang Debug/Release, manifests, GCC/Clang ASan+UBSan и AppleClang Release.
- AppleClang Debug job `161235034078` не был acquired hosted runner и отменён до checkout. Public annotation: **The job was not acquired by Runner of type hosted even after multiple attempts**, плюс предупреждение о macOS arm64 capacity. Compiler/test output отсутствует; это infrastructure cancellation, а не regression кода. Следующий полный SHA проверяется по установленному cadence и перед release.

## 2026-12-27 — Этап 4.8: HTML 5.2 delta behavior

1. **Feature/profile и removed behavior.**
   - Добавлены default-on `ATHENA_HTML52_ENABLED`, optional feature **46** и profile **9**. Base 42 и temporal 45 обязательны; compile/runtime switches независимы. Baker записывает bits 42/45/46, public C99/binary layouts не изменены.
   - `dialog` без `open` получает `display:none`, open dialog — block. `keygen` исключён из associated-control iteration и form encoding вместо `UNSUPPORTED_FEATURE`. Menu/menuitem и metadata attributes сохраняют DOM без claims о plugin/script/CSP execution.
   - `capture_brave.py --dialogs` записывает `open`, computed display и `getBoundingClientRect`; form capture корректно обрабатывает removed controls без `validity` object.

2. **001182 и фактический Brave differential.**
   - Fixture содержит open/closed dialogs, `keygen`, `menu`/`menuitem`, nonce/module/`inputmode`/`allowpaymentrequest` metadata и один visible form control.
   - **Brave Browser 159.1.101.68**, 640×480 DPR 1: canonical DOM **0 differences**, open dialog имеет nonzero rect, closed — `display:none` и zero rect, `keygen` не имеет form owner, GET содержит ровно `visible=present`.
   - Athena layout содержит `Open dialog` и `After dialog`, но не `Hidden dialog`; text uniqueness проверяется маской, поскольку builder повторяет runs по frame boundaries.
   - Исправлен общий CSS parser defect: unitless `margin: 0` теперь принимается как valid zero. C99 main, compile-disabled и deterministic/reordered/CRLF C++20 bake проходят.

3. **Offline solutions и полная верификация.**
   - Обновлены committed solutions: **108 projects VS2013/2017**, **171 modern**, **102 VS2013 tests**, **5/5 solutions**. Manifest — **1 182 cases / 2 262 mappings**, source/license guards успешны.
   - Полный VS2026 Debug CTest — **1 274/1 274**. Focused gate — **6:51.598**: VS2013 **3:11.770**, VS2026 **1:55.833**, manifest/license **103.861 s**, whitespace **0.117 s**.
   - Добавлены English docs/case README, two coverage mappings и manifest guards. `AGENTS.md` остаётся ниже 32 KB; `git diff --check` проходит, artifacts не публикуются.

## 2026-12-27 — Hosted package initialization и expected-header LF follow-up

- Run `52137005996` показал два новых failure класса после предыдущих fixes: `html50_controls_disabled_smoke.c:14:38` (`package` const pointer без инициализации) у Clang/AppleClang, а у MSVC — `expected-body.h` и `expected-validity.h` mismatch из-за CRLF conversion.
- Все 11 disabled consumers с `athena_package_t` получили zero initialization: parser, forms, constraints, pattern, activated, snapshots, controls, media, XHTML, HTML5.1 и HTML5.2. `semantic` был инициализирован ранее во всех аналогичных cases.
- `.gitattributes` получил `/tests/cases/**/expected-*.h text eol=lf`; `tools/check_manifests.py` теперь отклоняет удаление этого rule. `AGENTS.md` обновлён соответствующим образом.
- Полный focused gate с HTML5.2 targets прошёл до этих non-behavior fixes; итоговые Clang Debug и ASan+UBSan — **1 273/1 273 tests** каждый за **6 m 48 s**. Debug test time **26.03 s**, ASan test time **41.43 s**.
- Clean `git archive --worktree-attributes bbbe48f` подтвердил **0 changed** для HTML5.1 expected headers. Текущий manifest — **1 182 cases / 2 262 mappings / 108+171 projects / 102 native tests**; `git diff --check` успешен.

## 2026-12-27 — Этап 4.7: HTML 5.1 temporal inputs

1. **Feature/profile и binary compatibility.**
   - Добавлены default-on `ATHENA_HTML51_ENABLED`, optional feature **45** и HTML profile **8**. Базовый feature 42 остаётся обязательным; compile/runtime switches независимы. `ATHENA_HTML51_ENABLED=0` возвращает `NOT_COMPILED`, runtime disable — `UNSUPPORTED_FEATURE`.
   - Baker использует общий HTML5 tree builder для 5.1 и записывает optional bits 42/45. Public C99 structs, binary header/sections и HTML5.0 behavior не изменены; прежние goldens сохраняются.
   - Legacy `datetime` остаётся text fallback; HTML5.0 fallback для month/week/local не изменён. Form APIs принимают HTML5.1 через общий profile/status lookup.

2. **Sanitization и scalar constraints.**
   - Month/week/local grammar и normalization используют bounded stack storage: month `year*12+month-1`, week `year*52+week-1`, local — date milliseconds + time milliseconds. Поддержаны 52/53-week years, zero-year rejection, space→T и shortest local time.
   - Единый temporal algorithm покрывает min/max underflow/overflow, default steps (month/week 1, local 60 seconds), valid-min base, positive/fractional/`any` steps и invalid boundary fallbacks. Years >9 digits и excessive fractions возвращают `UNSUPPORTED_FEATURE`; heap allocations отсутствуют.
   - Добавлена отдельная `athena_implementation_html51_disabled_cpp11` и C99 disabled consumer, подтверждающая физическое отключение delta.

3. **001181 и реальный Brave differential.**
   - `tools/html51_temporal_evidence.py` — единый behavior manifest для **38 fields**, генерирующий HTML, C expected tables, request body и machine-readable evidence. Проверены значения, типы, все standard validity flags и `athena_html50_form_validate`: **12 invalid controls**.
   - Реальный **Brave Browser 159.1.101.68 / Chromium 159**, 640×480 DPR 1: **38/38 exact values and validity records**, **38/38 GET fields**, canonical DOM **0 differences**, неожиданных deltas нет. Browser pixel parity не заявляется.
   - Добавлены English docs/case README, C99 main, compile-disabled, deterministic/reordered/CRLF C++20 bake и Python evidence tests. Coverage увеличен до **2 260 mappings**, manifest — **1 181 cases**.

4. **Offline solutions и полная верификация.**
   - Обновлён явный `Generate-NativeSolution.ps1`: **105 projects VS2013/2017**, **167 modern**, **100 VS2013 tests**, **5/5 solutions**. Исправлен запуск генератора через `cmd.exe //c` из Git Bash; committed solutions содержат только relative paths.
   - Полный VS2026 Debug CTest — **1 270/1 270**. Focused VS2013/VS2026 gate — **6:46.251**: VS2013 **3:10.284**, VS2026 **1:52.080**, manifest/license **103.495 s**, whitespace **0.374 s**.
   - Manifest/source/license guards успешны. `AGENTS.md` остаётся ниже 32 KB; `git diff --check` проходит, build artifacts остаются только в `build/`.
   - WSL Clang Debug и ASan+UBSan — **1 269/1 269 tests** каждый, включая все HTML5.1 targets; последовательное время двух build/test runs — **6 m 55 s**. Debug test time **24.34 s**, ASan test time **32.16 s**.

## 2026-12-27 — Hosted Clang disabled-consumer follow-up

- Runs `52126778974` и `52130341193` подтвердили успешные MSVC Debug/Release, GCC Debug/Release, GCC ASan и manifests, включая прежний Windows LF fix. Clang Debug/Release/ASan и AppleClang падали только на `html50_constraints_disabled_smoke.c:17:43`: `semantic` передавался const pointer без инициализации. AppleClang Debug/Release в разных runs отменялись infrastructure scheduler.
- `semantic = {0}` добавлен во все шесть аналогичных disabled consumers: constraints, pattern, activated, snapshots, media и HTML5.1 temporal. Это устраняет последовательные одинаковые hosted failures без изменения behavior.
- VS2026 и WSL Clang Debug/ASan подтвердили все затронутые targets в полном CTest; VS2013 focused gate также прошёл после добавления новых tests. `AGENTS.md` — **32 691 bytes**, ниже 32 KB.
- HTML5.0 values docs сохраняют fallback, но теперь ссылаются на реализованный `001181_html51_temporal`; ключ evidence обновлён на `html51_temporal_states_implemented_in_001181`.

## 2026-12-27 — Этап 4.6.3.3: HTML 5.0 fragment parsing

1. **Pinned fragment corpus и supported slice.**
   - Добавлен `001180_html50_fragments` с неизменным WPT `tests_innerHTML_1.dat`, BSD-3-Clause license и revision `4ad746aa56904f76f7ae069c404c66de1e30564d`. `adoption01#18` используется из существующего corpus без дублирования upstream file.
   - Поддержаны **19 comparisons / 0 DOM differences**: `tests_innerHTML_1#1–7/#9–19` для `html/body/div/table` и adoption `div` fragment. Остальные **63** insertion-mode cases явно перечислены как `IMPLEMENTING`; SVG/foreign content — один explicit exclusion.
   - `tools/html50_fragment_evidence.py` независимо читает `#document-fragment` и expected tree, вызывает фактический baker, сравнивает все document children и проверяет physical preorder, parent ranges, sibling links и subtree ends.

2. **Offline fragment CLI и context behavior.**
   - Добавлен `athena_bake --html5-fragment html|body|div|table` совместно с обычным manifest и `--semantic`. Unsupported context возвращает `UNSUPPORTED_FEATURE`, другой HTML profile — `PROFILE_MISMATCH`, disabled HTML5 — `NOT_COMPILED`.
   - Три executable negative checks покрывают unsupported context, profile mismatch и duplicate option. Public C99 API и binary format не изменены; matched binary loading не выполняет parser.
   - Body/div fragments игнорируют соответствующие `html/head/body/frameset` tokens, context end tags не выталкивают synthetic context, table fragment использует существующие foster/adoption/open/active stacks.

3. **Linear context removal и evidence loader.**
   - Synthetic context создаётся на bounded open stack и удаляется только после EOF. Его дети занимают позицию context среди root/foster siblings; запись стирается из linear vector, все затронутые node/attribute indices remap-ятся итеративно, subtree ranges пересчитываются.
   - Package сохраняет document root и все fragment children без context wrapper, pointer tree или runtime DOM construction.
   - `tools/html50_dom.py::load_package` получил optional `fragment=True` только для evidence: старый single-element full-document path не изменён, fragment path возвращает `type=9` и все document children.
   - Добавлены English docs/case README, CTest `athena_html50_fragment_corpus`, две coverage mappings и manifest guards. `TASKS.md` завершает 4.6.3.3 и supported extended corpus; оставшиеся insertion modes относятся к 4.11.

4. **Фактическая верификация.**
   - Evidence повторно даёт **19 supported / 0 differences / 63 pending / 1 excluded / 0 changed**. Прежние HTML5 package и RGBA goldens побайтово сохранены.
   - Полный VS2026 Debug CTest — **1 266/1 266**. Focused gate — **2:40.077**: VS2013 **26.646 s**, VS2026 **29.196 s**, manifest/license **104.139 s**, whitespace **0.079 s**.
   - WSL Clang Debug и ASan+UBSan — **1 265/1 265 tests** каждый, без compiler/sanitizer errors; общее время двух runs **78.215 s**.
   - Manifest — **1 180 cases / 2 258 mappings**, **98 VS2013 tests**, **5/5 solutions**. `AGENTS.md` — **32 453 bytes**, ниже 32 KB; `git diff --check` успешен, build artifacts не публикуются.

## 2026-12-27 — Hosted compiler и Windows evidence fixes

1. **Clang/AppleClang uninitialized-const-pointer.**
   - Public annotations run `52118728867` точно показали `html50_forms_disabled_smoke.c:16:36`: `semantic` передавался как const pointer без инициализации при `-Werror` на Clang Debug/Release/ASan и AppleClang.
   - `athena_semantic_image_t semantic = {0}` устраняет warning без изменения disabled behavior/API. VS2026 и WSL Clang target `athena_html50_forms_disabled_smoke` собираются и проходят runtime test.

2. **Windows FNV-1a mismatch для WPT inputs.**
   - Чистый `git archive 14e5332` локально воспроизвёл `adoption-v1.json` mismatch. Unified diff показал только hashes: `adoption01.dat` — `0x5F6B64D5`→`0x13825ADB`, `adoption02.dat` — `0x4A2FED17`→`0xABFEF469`, `wpt-LICENSE.md` — `0x9CF2D7DC`→`0x3F530A0D`.
   - Working-tree inputs сохраняют исходные hashes; archive с CRLF conversion меняет их. `.dat` и `.md` отсутствовали в `.gitattributes`, хотя JSON/manifest rules уже присутствовали.
   - Добавлены `/tests/cases/**/input/*.dat text eol=lf` и `/tests/cases/**/input/*.md text eol=lf`, аналогичные обязательные rules добавлены в `tools/check_manifests.py` и `AGENTS.md`.
   - Повторный `git archive --worktree-attributes 14e5332`: basic adoption `--check` — **0 changed**, полный manifest validator — success. Текущий extended evidence — **20/0/0/2, 0 changed**; текущий manifest — **1 179 cases / 2 256 mappings / 5 solutions**.
   - AppleClang Debug в hosted run был отменён infrastructure scheduler; остальные failures имеют фактические compiler/evidence причины выше и не смешиваются с cancellation.

3. **Focused verification перед публикацией.**
   - Focused VS2013/VS2026 gate — **2:24.026**: VS2013 **22.167 s**, VS2026 **25.956 s**, manifest/license **95.828 s**, whitespace **0.060 s**. Applications и все **1 179 cases / 2 256 mappings** успешны.
   - Изменённый C99 disabled-forms target прошёл VS2026 и WSL Clang build/runtime tests; extended adoption сохраняет **20 comparisons / 0 differences / 0 changed**. `git diff --check` проходит, artifacts не добавляются.

## 2026-12-27 — Этап 4.6.3.2.2: advanced adoption, foster и nobr

1. **Extended WPT corpus и executable acceptance.**
   - Case `001179_html50_adoption` расширен с 13 до **20 supported comparisons / 0 DOM differences / 0 pending / 2 excluded**. Поддержаны deep special-block nesting, foster/table cells, repeated paragraphs, address/style и `nobr`/marquee recovery.
   - `tools/html50_adoption_evidence.py` теперь дополнительно проверяет physical preorder, parent ranges, first/previous/next sibling links и вычисленные subtree ends для каждого supported package. Два исключения остаются явными: SVG/foreign content (`adoption01#13`) и document fragment (`adoption01#18`, этап 4.6.3.3).
   - Golden profile обновлён до `HTML_5_0_ADOPTION_EXTENDED`; public C99 ABI и binary package format не изменены. Полный adoption/browser conformance не заявляется.

2. **Adoption outer loop, scopes и formatting recovery.**
   - Реализованы outer loop максимум 8 итераций, scope barriers, scoped `p` closing, no-active fallback для generic end tag и корректная позиция нового formatting clone **сразу после** furthest block в open stack.
   - Common ancestor insertion использует append/appropriate foster location, а не previous=formatting node внутри перемещаемого поддерева. Format node перечитывается после remapping; no-op physical move меняет parent links без вращения records.
   - Добавлены Noah's Ark clause для трёх одинаковых entries, duplicate `a` recovery, `nobr` scope/adoption и reconstruction только missing suffix active list. Это исправило repeated paragraphs и address/style clone placement.

3. **Единый foster/adoption path и markers.**
   - Отдельный foster stack удалён. Fostered elements/text используют общие open/active stacks; вставка remap-ит все node references, attribute owners, open/last entries и active formatting.
   - Physical insertion position отделена от logical next sibling. Для последнего потомка append boundary итеративно ищется у ближайшего предка; last-child cursor обновляется при каждой вставке. Все записи массива участвуют в shift remapping, включая более ранние sibling references.
   - Active formatting markers для cells/marquee ограничивают lookup/reconstruction и сохраняются при table closing там, где это требуется. `colgroup` больше не выталкивается перед `col`; регрессия основного HTML5 document исправлена без обновления golden.
   - Финальный `html5_reindex_subtrees` восстанавливает subtree ranges после всех close operations. Temporary trace/debug output удалён.

4. **Проверенный результат.**
   - `tools/html50_adoption_evidence.py --bake ... --check` повторно даёт **20 comparisons, 0 differences, 0 pending, 2 excluded, 0 changed**. Старые `001169_html50_parser` package и RGBA goldens побайтово сохранены.
   - Полный VS2026 Debug CTest — **1 265/1 265**, включая applications, прежние HTML5 profiles и expanded preorder checks. Найденная в первом прогоне регрессия `colgroup/col` исправлена и перепроверена отдельным `athena_html50_bake_smoke`.
   - English docs/README/case registry обновлены; `TASKS.md` отмечает 4.6.3.2 и 4.6.3.2.2 завершёнными. Следующий parser stage — 4.6.3.3 fragment parsing и extended tree cases.

5. **Focused compiler gate и sanitizers.**
   - Focused VS2013/VS2026 gate — **2:27.566**: VS2013 **21.851 s**, VS2026 **26.035 s**, manifest/license **99.582 s**, whitespace **0.079 s**. Manifest — **1 179 cases**, **2 256 mappings**, **98 VS2013 tests**, **5/5 solutions**; registry/source/license guards успешны.
   - WSL Clang Debug и Clang ASan+UBSan — **1 264/1 264 tests** каждый, без compiler/sanitizer errors; последовательное время двух build/test runs — **74.770 s**.
   - `AGENTS.md` — **32 340 bytes**, ниже рекомендованного предела 32 KB. `git diff --check` проходит; build/log artifacts остаются только в `build/` и не публикуются.

## 2026-12-27 — Диагностика hosted build failures

- Для hosted run `52108003099` успешны MSVC/GCC/manifests, но Clang Debug/Release/ASan и AppleClang Debug завершились с `exit code 2`; AppleClang Release был отменён. Public logs API требует admin rights, а annotations содержат только код выхода.
- Чистый `git archive b905d7d` с теми же Clang/Unix Makefiles configure/build/test командами локально прошёл за 2 m 55 s, поэтому причина не приписывается версии компилятора без фактического вывода.
- Оба workflow build step теперь сохраняют объединённый stdout/stderr через `tee`, возвращают исходный `PIPESTATUS[0]` и при failure публикуют последние 16 000 символов в public workflow annotation. Test/sanitizer behavior и package format не изменены.
- `tools/check_manifests.py`: **1 179 cases / 2 256 mappings / 5 solutions**, включая **13 supported / 0 adoption differences**. `git diff --check` и фактическая Debug сборка `athena_bake` с новым shell pipeline успешны; hosted failure разбирается по новому run.
- Run `52117966510` показал, что annotation API ограничивает `message` **4096 символами**: сохранённые 16 000 символов обрезались до начального build progress без фактической ошибки. Вывод заменён на последние 20 строк, содержащих error/fatal/failed/killed/mismatch/assert/exception, с лимитом 3000 символов и fallback на короткий tail.
- Public job steps также точно локализовали новые MSVC failures в `Validate manifests`, до configure/build. Manifest step получил отдельный log/annotation. Build/CTest annotators теперь запускаются только при failure соответствующего шага и не выводят ложный `LastTest.log`/`build-output.log` для ранее пропущенных шагов.

## 2026-12-27 — Этап 4.6.3.2.1: HTML 5.0 basic adoption agency

1. **Pinned WPT corpus и независимый expected-tree reader.**
   - Добавлен case `001179_html50_adoption` с неизменными `adoption01.dat`/`adoption02.dat`, WPT revision `4ad746aa56904f76f7ae069c404c66de1e30564d` и BSD-3-Clause license. `tools/html50_adoption_evidence.py` читает expected trees независимо от Athena, вызывает фактический baker и сравнивает linear preorder DOM.
   - Initial empty `#data` chunk удалён перед inventory, поэтому IDs соответствуют upstream: supported — `adoption01#1–4/#7–10/#12/#15/#16` и `adoption02#1/#4`; SVG — `#13`, fragment — `#18`. Неверные allowlist entries для `address/style` и `nobr` исправлены до финального runner.
   - Public C99 ABI и binary package format не изменены. Новый CTest `athena_html50_adoption_corpus` не требует network/browser.

2. **Active formatting и exact-node closing.**
   - Удалена ошибочная дедупликация formatting start tags: nested `b/a` сохраняются в active list, как требует adoption agency. Block start больше не закрывает все active formatting до вызова adoption.
   - End tags закрывают current exact node при отсутствии entry, используют last matching active entry вместо `html5_close_to(name)`, а no-furthest branch закрывает и сам formatting element. Это исправило nested formatting, `u/i/code` и subsequent text after clone.

3. **Linear subtree move и preorder remapping.**
   - `html5_move_subtree` перемещает contiguous records и remap-ит node indices, attribute owners, open entries и active formatting. Parent возвращается с новым index; `html5_open_insert` сохраняет существующего last child вместо сброса на `ATHENA_INVALID_ID16`.
   - Subtree size вычисляется итеративным спуском к последнему потомку: open-node `subtree_end` не используется как источник истины, поскольку он устаревает при `push_child`. Append boundary вычисляется из parent next sibling или текущего `nodes_.size()`.
   - Insert-after больше не создаёт self-link при destination внутри moved subtree. `furthestBlock` перечитывается из remapped `open[furthest_level]`, поэтому clone вставляется в исходный block, а не в последний active clone.

4. **Adoption agency algorithm и найденные дефекты.**
   - Реализованы last matching active entry, first special furthest block, common ancestor, bookmark, inner cloning, удаление non-active entries и active entries после третьей итерации, newElement перед furthestBlock в open stack и перемещение детей furthestBlock в новый formatting clone.
   - Последовательно исправлены off-by-one furthest/common indices, self-link при insert-after, stale `last` при уже существующих детях, потеря sibling chain и неверное слияние последующего текста. Простой `<a><p></a></p>` и `<a>1<p>2</a>3</p>` теперь совпадают с WPT, включая `23` в правильном месте.
   - Попытка смешать foster stack с общим open/active stack выявила невалидные связи и была откатена до прежнего foster path. Foster/adoption integration оставлена отдельной advanced задачей, а не опубликована как рабочая.

5. **Подтверждённый supported slice и явные границы.**
   - **13 supported comparisons / 0 differences**: direct furthest/no-furthest, nested formatting clone chains, bookmark, inner-loop removal после третьей итерации и subsequent text placement. `tools/html50_adoption_evidence.py --bake ... --check` повторно даёт **0 changed**.
   - Полный 22-input corpus остаётся `IMPLEMENTING`: 7 pending — nested/deep blocks, foster/table cells, repeated paragraph, address/style и nobr/marquee; 2 excluded — SVG namespaces и document-fragment parsing. Они перечислены в golden/README и не засчитываются как PASS.
   - Старые `001169_html50_parser` package и RGBA goldens побайтово совпадают. Добавлены English `docs/html-5.0-adoption.md`, case README и две coverage mappings. `AGENTS.md` остаётся ниже 32 KB.

6. **Focused VS2013/VS2026 verification.**
   - Полный CTest — **1 265/1 265**. Focused gate завершён за **2:25.979**: VS2013 — **22.863 s**, VS2026 — **26.414 s**, manifest/license — **96.600 s**, whitespace — **0.086 s**.
   - Manifest — **1 179 cases**, **2 256 mappings**, **102 projects VS2013/2017**, **163 modern projects**, **98 VS2013 tests**, **5/5 solutions**. Registry — **1 094 cases / 4 380 files / zero changed**; golden/license/source guards успешны.
   - Clang Debug и ASan+UBSan прошли **1 264/1 264 tests** каждый без compiler/sanitizer errors; общее время двух конфигураций — **1 m 14 s**.

## 2026-12-27 — Этап 4.6.3.1: HTML 5.0 upstream tokenizer differential

1. **Pinned upstream corpus и offline token dump.**
   - Добавлен case `001178_html50_tokenizer` с неизменными upstream `test1.test`/`test2.test`, MIT license и revision `c5495c539ca8a79c3c5107f5f14010bcff9a35d5`. `tools/html50_tokenizer_evidence.py` запускает фактический `athena_bake`, сравнивает полные JSON token arrays и воспроизводит machine-readable evidence без network/browser dependency.
   - `athena_bake --html5-tokenize` вызывает тот же `html5_next`, что и document baker; тестового второго parser нет. `--initial-state` поддерживает Data/RAWTEXT/RCDATA/PLAINTEXT/Script, `--last-start-tag` — appropriate raw-text end tag. `--stdin` принимает до 65 536 UTF-8 bytes и устраняет Windows ANSI conversion в `argv`.
   - Public C99 ABI, package format и runtime loader не изменены. Test dump создаёт только streamed JSON, не package и не DOM.

2. **Comments, DOCTYPE и token boundaries.**
   - Comment tokens теперь содержат фактический data, включая bogus comments и unmatched EOF `--`; processing instructions имеют name/data. Comment/DOCTYPE/PI/ignored tokens по-прежнему пропускаются tree builder без изменения прежнего DOM.
   - DOCTYPE dump получает lowercase name, public/system identifiers и correctness: EOF, missing names, quoted IDs, abrupt `>` и PUBLIC/SYSTEM forms обрабатываются из bounded source views.
   - Start/end tag validation использует ASCII-alpha boundaries; tag/attribute name states сохраняют разрешённые `<`, quotes и duplicates по upstream. End-tag attributes игнорируются, character tokens coalesce-ятся до entity decoding и JSON output.

3. **HTML5 character references.**
   - Добавлен HTML5-only longest-match path с отдельным attribute mode: named/numeric references, optional semicolons, legacy aliases, decimal/hex digits, overflow, surrogates и U+FFFD replacement. Legacy HTML/XHTML decoders не изменены.
   - Attribute mode не раскрывает missing-semicolon reference перед ASCII alphanumeric или `=`; text mode использует longest legacy match. Добавлен `apos`, необходимый для прежнего HTML5 title; после его восстановления `001169_html50_parser` package и RGBA goldens снова побайтово совпадают.

4. **Дефекты, найденные differential runner.**
   - Первая сборка выявила enum ternary warnings MSVC, отсутствие range-append в Athena vector и private helper integration; все исправлены без изменения public ABI.
   - Git Bash преобразовывал direct `</h>` в Windows path; runner использует subprocess без shell и `MSYS_NO_PATHCONV=1`. Windows `argv` также терял UTF-8 non-ASCII reference, поэтому production input переведён на stdin.
   - Raw initial state с `raw_name=null` возвращал zero-length text при EOF и не достигал EOF token; добавлен `cursor < size`. Это устранило 12 per-case timeouts. Runner получил 10-second timeout и точные labels, зависший diagnostic process был остановлен до исправления.
   - `PUBLIC`/`SYSTEM` lookup переведён на lowercase literals при case folding. Nested-comment EOF теперь отбрасывает unmatched trailing `--`; literal NUL остаётся одним explicit unsupported input, numeric NUL корректно становится U+FFFD.

5. **Фактический результат и интеграция.**
   - **114 comparisons: 75 test1 + 39 test2, 0 differences**, один explicit literal-NUL case не засчитывается как PASS. Parse-error codes/locations, full named-entity inventory, tree construction и fragment parsing не объявляются завершёнными.
   - `tools/html50_tokenizer_evidence.py --bake ... --check` дважды воспроизводит **0 changed**. Новый CTest `athena_html50_tokenizer_corpus` проходит; прежний `athena_html50_bake_smoke` также проходит после `apos` fix.
   - Manifest — **1 178 cases**, **2 254 mappings**, **102 projects VS2013/2017**, **163 modern projects**, **98 VS2013 tests**, **5/5 solutions**. Registry — **1 094 cases / 4 380 files / zero changed**; source/license/golden guards успешны. `AGENTS.md` — **32 575 bytes** и остаётся ниже 32 KB.
   - Добавлены English `docs/html-5.0-tokenizer.md`, case README и две coverage mappings.

6. **Focused VS2013/VS2026 verification.**
   - Полный CTest — **1 264/1 264**. Финальный focused gate после compile-switch fix завершён за **2:24.930**: VS2013 — **24.090 s**, VS2026 — **26.446 s**, manifest/license — **94.303 s**, whitespace — **0.076 s**.
   - VS2013 выполнил 98 tests в каждой из четырёх Debug/Release × Win32/x64 configurations; VS2026 выполнил все core/tool/application tests. Committed project counts не изменились, потому что corpus использует один Python/CTest runner без дополнительного C++ target.
   - Manifest/evidence/source guards и `git diff --check` успешны. Clang Debug и ASan+UBSan прошли **1 263/1 263 tests** каждый.
   - `run_html5_tokenize` возвращает `NOT_COMPILED` при `ATHENA_HTML50_ENABLED=0`; принудительный `#define ...=1` в baker заменён на default-on `#ifndef`. Отдельный Clang build с `=0` успешно собран и реальный CLI вызов вернул `feature was not compiled`.
   - Независимый `git archive` snapshot предыдущего `b905d7d` успешно собран через точный hosted `Clang + Unix Makefiles + parallel 2` сценарий за **2 m 55 s**. Прежняя hosted Clang failure на этом SHA локально не воспроизводится; актуальный hosted run проверяется после публикации нового SHA.

## 2026-12-27 — Этап 4.6.2.4: HTML 5.0 media/resource behavior

1. **Append-only media feature 44.**
   - Добавлены `ATHENA_MEDIA_ENABLED` и `ATHENA_FEATURE_HTML_5_0_MEDIA` с independent compile/runtime switches. Manifest `html5-media` доступен только для HTML profile 7 и устанавливает optional feature bit без изменения существующего binary header, section layouts и прежних package identities.
   - Добавлены C99 `athena_media_open/read/cancel/play` и 16-byte versioned `athena_media_session_t`: 16-bit node/resource indices, 8-bit kind/state/flags и 32-bit position. Runtime disable возвращает `UNSUPPORTED_FEATURE`, physical removal — `NOT_COMPILED`, ordinary HTML5 package — `PROFILE_MISMATCH`.
   - Disabled implementation и consumer используют согласованный `ATHENA_MEDIA_ENABLED=0` во всех CMake/offline variants. Playback явно остаётся `UNSUPPORTED_FEATURE` до отдельного dav1d/decoder этапа.

2. **Source selection и найденный sentinel defect.**
   - Direct `SOURCE` children обходятся в document order; bounded MIME comparison игнорирует ASCII case и parameters после `;`. Empty/unsupported/missing candidates пропускаются, direct element `src` используется только при отсутствии SOURCE children.
   - Resource lookup использует binary search по logical path всего source manifest; ошибочный kind-boundary search удалён, поскольку manifest сортируется по path, а не kind. Resource kind и record identity проверяются после match.
   - Диагностирован дефект первого варианта: zero-initialized `resource_index=0` ошибочно считался выбранным ресурсом. Теперь open инициализирует `ATHENA_INVALID_ID16`; direct video и empty candidates не alias-ят external audio resource zero. Добавлены regression checks для invalid nodes, null session и empty candidate list.

3. **Embedded, sidecar и external-runtime I/O.**
   - Embedded `movie.av1` читается direct view/`memcpy`; external-baked `fallback.av1` — через absolute offset 16 в versioned `ATHR` sidecar; external-runtime `audio.av1` — через logical path и declared `size=8`, content ID zero разрешён.
   - Bounded reads ограничиваются оставшимся declared range, выставляют `ENDED`, после ENDED возвращают zero bytes, cancellation сбрасывает position. Short callback read возвращает `IO_ERROR` и сохраняет position/state. Отдельный smoke загружает package ровно двумя sequential reads, включая disabled consumer.
   - Dependency graph проверен на outgoing source resource `site.css`: relation `USES|PREFETCH` равен 3. Test I/O различает sidecar offsets и runtime file offsets; ранняя ошибка теста, читавшего baked offset как исходный `.av1`, устранена.

4. **Brave media и canonical DOM evidence.**
   - `tools/capture_brave.py --media` записывает actual `currentSrc`, `networkState`, `readyState`, `error.code`, child sources и canonical DOM через DevTools Protocol.
   - **Brave Browser 159.1.101.68**, Chromium 159, 640×480, DPR 1: четыре доступных selected URLs совпадают (`movie`, `fallback`, direct `movie`, `audio`), canonical DOM — **1 document / 0 differences**, unexpected differences — **0**.
   - Первый fixture использовал `video/av1`, который Chromium отклонил как MIME; supported candidate заменён на `video/mp4`, unknown `application/x-athena-unsupported` проверяет fallback. `.av1` files являются metadata fixtures, не decodable streams; decode/playback parity не заявляется.
   - Для missing-only element Chromium сохраняет `missing.av1` с `networkState=3/readyState=0`, Athena возвращает `UNSUPPORTED_FEATURE`: это **1 documented error-handling delta**, а не скрытое расхождение.

5. **Binary determinism и repository integration.**
   - Case `001177_html50_media`: package **3 456 bytes / `0xA7E58B95`**, 25 sections, one document, five sources, two sequential reads; sidecar — 27 bytes с 16-byte header и 11-byte payload. C99/C++11/C++20/disabled/deterministic-bake targets успешны.
   - Repeated/reordered/CRLF packages и resource sidecars побайтово совпадают. Bake test использует `std::filesystem::path::operator+=` вместо запрещённого owning/converting `path.string()`; manifest string-policy guard повторно пройден.
   - Первый VS2013 focused build выявил отсутствие `snprintf` и C89 declaration-order errors в smoke. Пути формируются через bounded `memcpy`, declarations перенесены в начало blocks; C99/C++11 consumers затем собраны и выполнены реальным v120. Полный CTest после исправления повторно завершён **1 263/1 263**.
   - `tools/html50_media_evidence.py --smoke/--check` воспроизводит JSON/manifest с **0 changed**. Полный CTest — **1 263/1 263**; manifest — **1 177 cases**, **2 252 mappings**, **102 projects VS2013/2017**, **163 modern projects**, **98 VS2013 tests**, **5/5 solutions**. Registry — **1 094 cases / 4 380 files / zero changed**; golden/license/source guards успешны.
   - Добавлены English `docs/html-5.0-media.md`, case README и две coverage mappings. Русские AGENTS/TASKS/HISTORY обновлены; `AGENTS.md` — **32 209 bytes** и остаётся ниже 32 KB.

6. **Focused VS2013/VS2026 verification.**
   - Финальный focused gate после minimal declaration fix завершён за **5:50.549**: VS2013 — **152.463 s**, VS2026 — **99.721 s**, manifest/license — **98.246 s**, whitespace — **0.106 s**.
   - VS2013 выполнил 98 tests в каждой из четырёх Debug/Release × Win32/x64 configurations; VS2026 выполнил все core/tool/application tests, включая C++20 и deterministic media bake. Committed project files побайтово совпадают с regenerated solutions.
   - Полный CTest после v120 compatibility fix — **1 263/1 263**, evidence/registry/manifest/license/source guards и `git diff --check` успешны.
   - Targeted Clang Debug воспроизвёл `-Wunused-function` в minimal profile: forward declaration `athena_detail_semantic_valid` оставалась при `ATHENA_SEMANTIC_ENABLED=0`. Declaration перенесена под `ATHENA_MEDIA_ENABLED && ATHENA_SEMANTIC_ENABLED && ATHENA_PACKAGE_LOADER_ENABLED`; повторный Clang Debug прошёл **1 262/1 262 tests**. Clang ASan+UBSan с hosted `detect_leaks=1` и `halt_on_error=1` также прошёл **1 262/1 262 tests** без sanitizer errors; общее время конфигурации, сборки и tests — **4 m 19 s**.

## 2026-12-27 — Этап 4.6.2.3.3: HTML 5.0 control layout and paint

1. **Append-only control feature 43.**
   - Добавлены `ATHENA_HTML50_CONTROLS_ENABLED` и `ATHENA_FEATURE_HTML_5_0_CONTROLS` с independent compile/runtime switches. Manifest `html5-controls` включает optional bit только в новом visual profile; семь прежних HTML5 deterministic bake tests подтвердили отсутствие изменений старых packages.
   - `athena_html50_controls_open` проверяет config и optional feature до layout open: runtime disable — `UNSUPPORTED_FEATURE`, physical removal — `NOT_COMPILED`, ordinary package — `PROFILE_MISMATCH`. Disabled implementation и consumer macro sets согласованы во всех CMake/offline variants.
   - Control text validation принимает HTML5 только при feature 43; package structure и прежние ABIs не изменены.

2. **Bounded control layout и text runs.**
   - Text-like INPUT, password bullets, checked/unchecked grayscale choices, last-selected option, multiline TEXTAREA, submit/reset/button labels и embedded BMP image реализованы через существующие linear boxes/text/glyph records. Hidden не создаёт box.
   - Добавлены bounded `position:absolute`, `left/top` declarations и flow exclusion строго при feature 43. Полный CTest выявил изменение activated golden при первом unguarded варианте; offsets ограничены control profile, все прежние HTML5 bake tests повторно прошли. Text branches наследуют `preserve_space`, поэтому textarea lines получают независимые Y coordinates. `html20_input_checked`/`html20_selected_text` стали per-builder methods без изменения legacy behavior.
   - Control runs используют `ATHENA_LAYOUT_TEXT_CONTROL` с исходным INPUT/SELECT node index; option/button/textarea ordinary text сохраняет обычные flags.

3. **Brave DOMRect/state и canonical DOM.**
   - `tools/capture_brave.py --controls` сохраняет actual `getBoundingClientRect`, display, value, checked и selected state для input/select/textarea/button.
   - **Brave Browser 159.1.101.68**, Chromium 159, 640×480, DPR 1: **11 actual control records**, **0 geometry/state differences**, canonical DOM **1 document / 0 differences**. Hidden имеет `display:none`; single select показывает последний selected `B`.
   - `tools/html50_controls_evidence.py --smoke` пересобирает RGBA и сравнивает каждый byte с committed golden; `--check` воспроизводит JSON/manifest с **0 changed**.

4. **Reference/D3D11 parity и batching.**
   - Fixture содержит 10 visible control boxes: `Hello`, six password `*`, selected `B`, textarea lines Y=50/66, `Go`, `Press` и embedded image. Paint — **19 commands**, **13 batches/draw calls**.
   - RGBA golden — **1 228 800 bytes / `0xED077C05`**. Reference и D3D11 outputs побайтово совпадают; D3D11 runtime включает independent BMP и WARP flags.
   - Package — **7 360 bytes / `0x6605AB34`**, 25 sections, one document, three sources, two sequential reads. C99/C++11/C++20/disabled/D3D11/deterministic-bake consumers проверены. Полный VS2022 CMake Debug CTest — **1 258/1 258**.

5. **Repository integration и десятый cadence пункт.**
   - Manifest — **1 176 cases**, **2 250 mappings**, **99 projects VS2013/2017**, **158 modern projects**, **95 VS2013 tests**, **5/5 solutions**. Registry generator — **1 094 cases / 4 380 files / zero changed**; golden/license/source guards успешны.
   - `AGENTS.md` — **31 972 bytes**. Этап — десятый пункт текущей cadence group: после focused gate требуется полная VS2013–VS2026, WSL GCC/Clang Debug/Release, sanitizers и hosted CI проверка.

6. **Focused verification.**
   - Focused gate завершён за **10:30.144**: VS2013 — **402.907 s**, VS2026 — **117.908 s**, manifest/license — **109.158 s**, whitespace — **0.141 s**. VS2013 выполнил 95 tests в каждой из четырёх Debug/Release × Win32/x64 configurations.
   - Полный VS2022 CMake Debug CTest — **1 258/1 258**. Полная matrix и hosted CI выполняются на следующем стабильном snapshot.

7. **WSL GCC/Clang и sanitizer matrix.**
   - GCC/Clang Debug/Release и GCC/Clang ASan завершили **1 257/1 257 tests** в каждой из шести конфигураций; platform-specific GUI count отличается от Windows на один test. Manifest/license/source guards успешны, общее время — **896 s**.
   - Перед повторным успешным запуском исправлены GCC `dangling-else` в controls smoke и enum/non-enum conditional в существующем HTML5 attribute parser. Поведение не изменилось.

8. **Полная compiler matrix.**
   - Стандартный `tools/Verify-LocalMatrix.ps1 -Full` завершён за **11:43.450**: Visual Studio native matrix — **244.359 s**, WSL matrix — **302.084 s**, VS2022 Debug — **68.878 s**, VS2022 Release — **79.706 s**, whitespace — **0.151 s**.
   - Все VS2013–VS2026 generators/tests, шесть WSL GCC/Clang Debug/Release/ASan configurations и VS2022 Debug/Release прошли. Committed project files всех пяти versions побайтово совпадают с regenerated solutions. Полный CTest — **1 258/1 258**, manifest/evidence/source guards успешны.

## 2026-12-27 — Этап 4.6.2.3.2: HTML 5.0 caller-owned form snapshots

1. **Versioned snapshot API и binary lookup.**
   - Добавлены `athena_html50_control_snapshot_t` и `athena_html50_form_snapshot_t` с version/size/reserved validation и bit flags `VALUE`, `CHECKEDNESS`, `SELECTEDNESS`. `athena_html50_form_encode_snapshot` принимает activated descriptor и caller snapshot; прежние encode/activated функции остаются обёртками с null snapshot.
   - Records обязаны идти строго по unique `node_index`; binary lookup выполняется без allocations и auxiliary cache. Value pointers, semantic image и output принадлежат caller и не сохраняются после вызова.
   - Все records валидируются до записи output: versions, flags, state 0/1, ownership, node types, reserved fields и value pointers. Unsorted/duplicate/wrong-owner/malformed records возвращают `INVALID_ARGUMENT`.

2. **Value, checkedness и selectedness.**
   - VALUE поддерживает INPUT/TEXTAREA/BUTTON/OPTION через прежний sanitizer и encoding. CHECKEDNESS работает для checkbox/radio; последний checked radio в tree order побеждает в form/name group. SELECTEDNESS работает для options, включая combined VALUE overrides.
   - Multiple select выдаёт все selected enabled options. Single select использует последний selected и fallback к первому enabled option. Textarea override заменяет initial child text и сохраняет CRLF normalization; activated submitter value также переопределяется.
   - File-value override возвращает `UNSUPPORTED_FEATURE`, поскольку file upload не синтезируется. Named keygen/object controls теперь явно возвращают `UNSUPPORTED_FEATURE` вместо silently omitted behavior.

3. **Brave differential и найденный select edge.**
   - `tools/capture_brave.py --snapshot-forms` восстанавливает исходные DOM properties перед каждым независимым сценарием, применяет те же overrides и записывает real GET через `Network.requestWillBeSent`; changed использует `requestSubmit`.
   - **Brave Browser 159.1.101.68**, Chromium 159, 640×480, DPR 1: **3 submissions**, **4 C99 request records**, **0 unexpected differences**, canonical DOM **1 document / 0 differences**.
   - Browser выявил all-off edge: single `SELECT` выбирает первый enabled option даже после `selected=false` для всех options. Implementation исправлен на first-enabled fallback; итоговый query — `text=&single=a&area=`.
   - Повторный initial после changed/all-off побайтово совпадает с исходным, доказывая отсутствие retained state. `tools/html50_snapshot_evidence.py --check` воспроизводит все committed files с **0 changed**.

4. **Binary и repository integration.**
   - Package `001175_html50_form_snapshots` — **6 272 bytes / `0xBCF341D7`**, 23 sections, one document, two sources, two sequential reads. C99/C++11/C++20/disabled consumers и repeated/reordered/CRLF deterministic builds проверены. Полный VS2022 CMake Debug CTest — **1 252/1 252**.
   - Manifest — **1 175 cases**, **2 248 mappings**, **95 projects VS2013/2017**, **152 modern projects**, **91 VS2013 tests**, **5/5 solutions**. Registry generator — **1 094 cases / 4 380 files / zero changed**; golden/license/source guards успешны.
   - `AGENTS.md` — **31 986 bytes**. Этап — девятый пункт текущей cadence group. Следующий 4.6.2.3.3 (actual control layout/paint) станет десятым и потребует полную compiler/hosted matrix.

5. **Финальная проверка snapshots.**
   - Focused gate завершён за **8:44.704**: VS2013 — **325.208 s**, VS2026 — **105.193 s**, manifest/license — **94.140 s**, whitespace — **0.131 s**. VS2013 выполнил 91 test в каждой из четырёх Debug/Release × Win32/x64 configurations.
   - Committed VS2013/VS2026 project files побайтово совпадают с regenerated solutions. Полный CTest **1 252/1 252**, registry/evidence/manifest guards и `git diff --check` успешны.

## 2026-12-27 — Этап 4.6.2.3.1: HTML 5.0 activated forms and encodings

1. **Append-only activated C99 API.**
   - Добавлены 12-byte `athena_html50_form_submission_t` с `struct_size`, version 1, `submitter_node`, `uint16_t image_x/image_y` и reserved flags. `athena_html50_form_encode_submission` принимает descriptor; прежний `athena_html50_form_encode` сохранён как no-submitter wrapper без ABI/output changes.
   - Submitter проверяется по element type, form owner, disabled/datalist state и document. Wrong-owner, disabled, non-submit, missing, malformed descriptor и non-image coordinates возвращают `INVALID_ARGUMENT`; physical feature removal — `NOT_COMPILED`.
   - `formaction` и `formmethod=get/post` применяются без DOM mutation. `application/x-www-form-urlencoded` остаётся supported content type; `multipart/form-data`, `text/plain` и соответствующий `formenctype` получают явный `UNSUPPORTED_FEATURE`.

2. **Submit/button/image data set.**
   - Selected INPUT submit и submit-type BUTTON включаются со своим name/value в tree-order position; остальные submit/reset/button controls пропускаются. External `form=` submitter использует тот же binary owner lookup.
   - Named image создаёт `name.x/name.y`, nameless — `x/y`; decimal coordinates формируются из bounded stack digits без temporary strings. Value у image не добавляется.
   - C99 consumer выводит десять machine-readable request records и проверяет no-submitter output, шесть activated submissions, activated Windows-1252 request и два encoding-only requests.

3. **Windows-1252 и numeric references.**
   - `accept-charset` обрабатывается как ordered label list. UTF-8 aliases сохраняют прежний byte-wise output; `windows-1252` и `iso-8859-1` выбирают canonical Windows-1252. Hidden `_charset_` получает canonical selected name.
   - Добавлены 32-entry lookup для `0x80–0x9F`, direct Latin-1 mappings и numeric character references для unrepresentable codepoints. `€` сериализуется как `%80`, U+1F600 — `%26%23128512%3B`.
   - Исправлена разрезка UTF-8 в старом byte-at-a-time sanitizer: text/options теперь обрабатываются bounded runs без временных строк. Прежний 20-field UTF-8 golden остаётся byte-identical, а `001170` `non_utf8` regression стал positive `ascii=ascii` check.

4. **Реальный Brave GET/POST и mouse coordinates.**
   - `tools/capture_brave.py --activated-forms` вызывает `requestSubmit`, отправляет настоящие `Input.dispatchMouseEvent` для image и сохраняет `Network.requestWillBeSent` URLs/method/postData. Form/submitter attributes восстанавливаются перед canonical DOM capture.
   - **Brave Browser 159.1.101.68**, Chromium 159, 640×480, DPR 1: **9 real submissions**, **10 Athena request records**, **0 unexpected differences**, canonical DOM **1 document / 0 differences**. Image clicks дают точные `image.x=7&image.y=9` и `x=2&y=3`.
   - `tools/html50_activated_evidence.py --smoke` сравнивает фактические C99 methods/targets/bodies/field counts с Network evidence; `--check` воспроизводит request summary, JSON и manifest с **0 changed**.

5. **Binary и repository integration.**
   - Package `001174_html50_activated_forms` — **8 064 bytes / `0xB94A7F5C`**, 25 sections, one document, three sources, two sequential reads. C99/C++11/C++20/disabled consumers и repeated/reordered/CRLF deterministic builds проверены. Полный VS2022 CMake Debug CTest — **1 247/1 247**.
   - Manifest — **1 174 cases**, **2 246 mappings**, **92 projects VS2013/2017**, **147 modern projects**, **88 VS2013 tests**, **5/5 solutions**. Registry generator — **1 094 cases / 4 380 files / zero changed**; golden/license/source guards успешны.
   - `AGENTS.md` остаётся ниже 32 KB: **31 924 bytes**. Этап — восьмой пункт текущей cadence group; mutable snapshots/keygen/plugin statuses и control rendering выделены в 4.6.2.3.2/4.6.2.3.3.

6. **Финальная проверка activated forms.**
   - Focused gate завершён за **5:57.279**: VS2013 — **143.097 s**, VS2026 — **117.496 s**, manifest/license — **96.565 s**, whitespace — **0.107 s**. VS2013 выполнил 88 tests в каждой из четырёх Debug/Release × Win32/x64 configurations.
   - Committed VS2013/VS2026 project files побайтово совпадают с regenerated solutions. Полный CTest **1 247/1 247**, registry/evidence/manifest guards и `git diff --check` успешны; полная matrix/hosted CI выполняются после десятого пункта и перед release.

## 2026-12-27 — Этап 4.6.2.2.2.2: HTML 5.0 bounded pattern validation

1. **Bounded Thompson NFA и исправление fragment exits.**
   - Pattern компилируется итеративно через shunting-yard/postfix terms и explicit fragment stacks. Evaluation использует 64-bit active-state set и split-only closure без recursive backtracking, heap allocations или mutable globals.
   - Жёсткие bounds: 64 states, 64 codepoint ranges, 64 postfix terms и 64 fragments; numeric repetition ограничен восемью copies. UTF-8 decode, ranges и scratch storage остаются bounded.
   - Исправлена запись loop-выхода `split`: для `*`, `+`, `?` и unbounded repeat внешний выход переносится в `alt`, поэтому финальный match больше не перезаписывает цикл и `?` не создаёт ложный loop. Добавлены прямые nonempty pass/fail regressions для всех трёх quantifier forms.

2. **Executable grammar и явные ограничения.**
   - Поддержаны literals, dot, classes/ranges/negation, groups, alternation, `* + ? {m,n}`, empty-value bypass, multiple email tokens, escape classes, hex/Unicode/braced Unicode escapes, Unicode ranges, leading/trailing anchors и escaped syntax/control literals.
   - Malformed pattern игнорируется для constraint validation. Backreferences, lookaround, internal anchors, lazy quantifiers и остальные конструкции вне bounded grammar возвращают `UNSUPPORTED_FEATURE`, а не частичный validity result.
   - Исправлен escaped literal parser: используется сам escaped byte вместо следующего pattern byte. Отдельные `escaped_dot`/`escaped_dot_bad`, `anchor_middle` и `lazy_quantifier` controls закрепляют поведение.

3. **Brave differential и DOM evidence.**
   - **Brave Browser 159.1.101.68**, Chromium 159, 640×480, DPR 1: **39 supported states**, **15 invalid IDs**, **4 explicit unsupported constructs**, **0 unexpected differences**, canonical DOM **1 document / 0 differences**.
   - Browser capture содержит 43 controls; четыре unsupported Athena outcomes сохранены отдельно от 39 supported state comparisons. `tools/html50_pattern_evidence.py --smoke` выполняет реальный C99 dump, а `--check` воспроизводит state summary, JSON evidence и manifest с **0 changed**.
   - Basic constraints повторно проверены после общего parser refactor: **38 states / 16 invalid / 0 differences**. `tools/html50_constraints_evidence.py::parse_smoke` теперь принимает package path для повторного использования без изменения прежнего default.

4. **Binary, consumers и integration.**
   - Package `001173_html50_pattern` — **9 664 bytes / `0x33D0DBBF`**, 23 sections, one document, two sources, two sequential reads. C99/C++11/C++20/disabled consumers, size query, capacity four, runtime disable и physical `NOT_COMPILED` проверены.
   - Repeated/reordered/CRLF builds byte-identical. Полный VS2022 CMake Debug CTest — **1 242/1 242**, из них пять новых pattern targets проходят на итоговом source snapshot.
   - Manifest — **1 173 cases**, **2 244 mappings**, **89 projects VS2013/2017**, **142 modern projects**, **85 VS2013 tests**, **5/5 solutions**. Registry generator — **1 094 cases / 4 380 files / zero changed**. Все golden/license/source guards успешны.

5. **Сокращение инструкций и cadence.**
   - `AGENTS.md` уменьшен с **40 073 до 31 898 bytes** без удаления ABI, memory/binary, rendering, testing и dependency contracts. Повторы profile details заменены ссылками на public docs; добавлено актуальное bounded-pattern правило.
   - `TASKS.md` синхронизирован с accepted cadence: focused VS2013/VS2026 gate на каждый пункт, полная compiler/hosted matrix после десяти пунктов и перед release. Этот этап — седьмой пункт текущей cadence group.

6. **Финальная проверка pattern.**
   - Focused gate завершён за **6:43.903**: VS2013 — **170.664 s**, VS2026 — **122.229 s**, manifest/license — **110.842 s**, whitespace — **0.145 s**. VS2013 выполнил 85 tests в каждой из четырёх Debug/Release × Win32/x64 configurations.
   - Committed VS2013/VS2026 project files побайтово совпадают с regenerated solutions. Полный CTest **1 242/1 242**, registry/evidence/manifest guards и `git diff --check` успешны; полная matrix/hosted CI запланированы после десятого пункта и обязательны перед release.

## 2026-12-27 — Этап 4.6.2.2.2.1: HTML 5.0 basic constraint validation

1. **C99 control state и bounded form validation.**
   - Добавлены `athena_html50_form_validity_t` (8 bytes), 16-bit validity/control bit flags и compact control kinds для input/select/textarea/button/keygen/output/object/fieldset.
   - `athena_html50_form_control_state` вычисляет initial required/checked/multiple/readonly/disabled state и validity без allocation/DOM mutation. `athena_html50_form_validate` выдаёт invalid node IDs в tree order, поддерживает size query, caller capacity и `OUT_OF_MEMORY` с полным required count.
   - Form owner проверяется до вычисления состояния, поэтому pattern или unsupported control другой формы не влияет на текущую валидацию. Invalid events, focus changes, scripting и submission не выполняются.

2. **Required, barred и type/range/step behavior.**
   - Реализованы required text/checkbox/radio/select/textarea, radio-group requiredness и placeholder-label option. Required на одном члене radio group делает всю группу required; checked на любом члене её удовлетворяет.
   - Readonly/hidden/disabled/datalist/non-submit button states получают `BARRED`. Disabled `FIELDSET` учитывается по ancestor chain с first-`LEGEND` exception. `datalist` может сохранять `valueMissing` при `willValidate=false`, но не входит в invalid list.
   - Email ABNF проверяет local/domain labels и multiple comma-separated tokens; absolute URL проверяет scheme и запрещённые whitespace/control bytes. Number использует exact scaled-decimal min/max/step; date — bounded scalar days, time — milliseconds и step-base `min` или current value.
   - Range сначала clamped, поэтому не имеет underflow после sanitization. Initial `badInput`, custom error и dirty-length flags пусты. Pattern и datetime/month/week/datetime-local constraints возвращают `UNSUPPORTED_FEATURE` до dedicated grammar.

3. **Browser differential и исправленные края.**
   - **Brave Browser 159.1.101.68**, 640×480, DPR 1: **38 control states**, **16 invalid IDs**, **0 unexpected differences**, canonical DOM **1 document / 0 differences**.
   - `tools/capture_brave.py --forms` сохраняет `multiple`, validity, willValidate, type, required, readonly, checkedness и owner. `tools/html50_constraints_evidence.py --smoke` сравнивает фактический C99 dump с browser metadata; expected disabled state вычисляется по DOM fieldset ancestors, ID читается из attributes.
   - Исправлены pointer identity associated-kind, group-required для radio без собственного required, form-owner filtering, first-legend disabled model и datalist ValidityState. Pattern имеет отдельный executable `UNSUPPORTED_FEATURE` record.

4. **Binary, consumers и integration.**
   - Package — **11 200 bytes / `0xA208CAD4`**, 23 sections, two sources, two reads. C99/C++11/C++20 consumers проверяют exact states, 16-ID list, size query, capacity four, valid empty form и runtime disable. Disabled consumer проверяет physical `NOT_COMPILED`.
   - Repeated/reordered/CRLF builds byte-identical. `state-summary.json`, `constraints-v1.json` и manifest воспроизводятся без изменений. Полный VS2026 CMake Debug CTest — **1 237/1 237**.
   - Manifest — **1 172 cases**, **2 242 mappings**, **86 projects VS2013/2017**, **137 modern projects**, **82 VS2013 tests**, **5/5 solutions**. Registry generator — **1 094 cases / 4 380 files / zero changed**. Полный form-validation остаётся `IMPLEMENTING` до pattern и remaining temporal constraints. Этап — шестой пункт текущей cadence group.

5. **Follow-up: HTML 5.0/5.1 profile correction.**
   - Normative source audit подтвердил, что `datetime` не является HTML 5.0 input state, а `month/week/datetime-local` относятся к HTML 5.1. Все они используют HTML 5.0 unknown-type text fallback. `athena_detail_html50_type` возвращает `TEXT` для них в profile 7; существующие enum IDs сохранены для ABI и будущей profile 8 реализации.
   - Legacy `datetime` сохраняет offsets, invalid dates и source spelling вместо UTC conversion. Ещё пять значений (`month_invalid`, `week_invalid_53`, `week_zero`, `local_space`, `local_zero_seconds`) также сохраняют source spelling. Advanced evidence обновлено до **41 fields / 33 exact matches / 8 documented deltas**; binary package остаётся **9 856 / `0xE10D068E`**, меняется только expected form body/evidence. Предыдущие nine valid fields `001170` не изменились.
   - Extended grammar в 4.6.2.2.2.2 ограничена pattern; dirty value/checkedness, custom validity и mutable length constraints перенесены в 4.10; month/week/datetime-local sanitization/constraints перенесены в HTML 5.1 (4.7) с отдельными profile-specific cases.

6. **Финальная проверка basic constraints и profile corrections.**
   - Focused gate завершён за **5:46.515**: VS2013 — **145.159 s**, VS2026 — **101.501 s**, manifest/license — **99.528 s**, whitespace — **0.308 s**. Полный VS2026 CMake Debug CTest — **1 237/1 237**; manifests и все guards успешны.
   - Два предыдущих runs были остановлены для обязательных HTML5.0 profile corrections, затем полный CTest и focused gate повторены на итоговом дереве. Полная matrix/hosted CI выполняются после 10 пунктов и перед release.

## 2026-12-27 — Этап 4.6.2.2.1: HTML 5.0 advanced input sanitization

1. **Итеративные temporal/number grammar.**
   - Реализованы year/month/day parsing с произвольным числом year digits для validation, Gregorian leap rules, ISO 52/53-week lookup и bounded time components с 1–3 fractional digits.
   - `datetime-local` выводит `T`, shortest time, опускает zero seconds и trim fractional trailing zeros. Обычный `time` сохраняет корректное исходное написание fraction.
   - Legacy global `datetime` принимает `Z` или signed hour/minute offsets, переводит в UTC и обрабатывает day/month/year rollover, включая leap day. Переход до year 1 даёт empty value.
   - Number принимает W3C sign/digits/fraction/exponent grammar, включая `.5` и signed exponent, а invalid values заменяет empty string. Date/month/week/time invalid values также становятся empty.

2. **Exact scaled-decimal range и color.**
   - Range использует signed scaled decimal records, а не `strtod`, locale-dependent formatter или binary floating output. Реализованы default midpoint, reversed bounds, underflow/overflow clamp, `step=any`, minimum step base и nearest rounding с exact ties toward positive infinity.
   - Промежуточные расчёты ограничены 9 fractional digits и coefficient `2 147 483 647`; midpoint допускает дополнительный decimal digit. Excess возвращает `UNSUPPORTED_FEATURE`. Cross-year UTC conversion использует до 9 year digits и 64-byte normalization buffer; heap allocations отсутствуют.
   - Исправлены scale инициализация для positive exponent, сохранение literal min/max после clamp и midpoint scaling. `step=20,value=50` даёт **60**, `0.26` со step `0.1` даёт **0.3**, `step=any` сохраняет `0.26`.
   - Отдельный zero-exponent regression доказывает, что валидный `0e999` обрабатывается до промежуточного exponent limit и сохраняет исходную representation; excessive nonzero values по-прежнему отклоняются явно.
   - Color принимает только `#RRGGBB`, lowercase-нормализует значение и заменяет missing/invalid на `#000000`; named `red` по W3C simple-color grammar становится black.

3. **Brave evidence и version deltas.**
   - `001171_html50_input_values` содержит 41 controls и реальный GET через `Network.requestWillBeSent`. Pinned **Brave Browser 159.1.101.68**, 640×480, DPR 1: canonical DOM **1 document / 0 differences**.
   - **34 fields совпадают точно**, семь deltas задокументированы: четыре legacy `datetime` fields Chromium обрабатывает как text, range tie сохраняет `50` вместо W3C `60`, zero exponent нормализуется в `0` вместо сохранения `0e999`, named `red` превращается в `#ff0000` вместо W3C `#000000`. Любой eighth unexpected difference отклоняет evidence generator.
   - `001170_html50_forms` больше не ожидает unsupported для valid advanced states: все девять fields сравниваются с прежним Brave body успешно. `tools/html50_forms_evidence.py --check` обновлён с `advanced_field_count=9`.

4. **Consumers, binary и integration.**
   - Package — **9 856 bytes / `0xE10D068E`**, 23 sections, two sources, two reads. C99/C++11/C++20 consumers проверяют 41 sanitized fields и runtime disable; physical disabled остаётся в shared `001170` target.
   - Repeated/reordered/CRLF builds byte-identical. `tools/html50_values_evidence.py --check` воспроизводит JSON/manifest без изменений. `tools/check_manifests.py` проверяет package/body IDs, six-delta inventory, DOM, inputs и scope.
   - Полный VS2026 CMake Debug CTest — **1 232/1 232**. Manifest — **1 171 cases**, **2 240 mappings**, **83 projects VS2013/2017**, **132 modern projects**, **79 VS2013 tests**, **5/5 solutions**. Registry generator — **1 094 cases / 4 380 files / zero changed**.
   - Финальный focused gate завершён за **5:13.896**: VS2013 — **129.111 s**, VS2026 — **89.191 s**, manifest/license — **95.439 s**, whitespace — **0.140 s**. Предыдущий run был остановлен для zero-exponent regression, затем полный CTest и focused gate повторены на итоговом дереве.
   - Constraint validation остаётся `IMPLEMENTING`; unbounded decimal arithmetic, mutable forms и control-rendering parity не объявляются завершёнными. Этап — пятый пункт текущей cadence group.

## 2026-12-27 — Этап 4.6.2.1: HTML 5.0 initial form data set

1. **C99 API и bounded initial state.**
   - Добавлен `athena_html50_form_encode` с semantic image, explicit runtime config, form index, GET/POST method и caller-owned output. Публичный C ABI сохраняет C99/C++11/C++20 compatibility; aliases используют существующие request/method records без изменения их ABI.
   - Tree-order traversal учитывает `form=` owner через общий binary `id_lookup`, disabled controls и disabled `FIELDSET` с first-`LEGEND` exception. `athena_dom_find_id` использует тот же binary helper без изменения behavior; линейный поиск node index у внешних controls удалён.
   - Реализованы empty/missing name omission, unchecked checkbox/radio, default `on`, empty file entry, single/multiple `SELECT`, disabled options, последний selected option и first enabled fallback. Option text whitespace схлопывается при выводе без temporary string.
   - Text/search/tel/password stripping, URL/single-email surrounding trim, per-address multiple email normalization, `dirname`, hidden `_charset_` и UTF-8-only accept-charset имеют явные проверки. Advanced input states возвращают `UNSUPPORTED_FEATURE` до sanitization этапа; non-UTF-8 также отклоняется явно.

2. **Parser и exact URL encoding.**
   - HTML5 tree construction игнорирует начальный LF у `TEXTAREA`, `PRE` и `LISTING` до добавления первого text node. Canonical DOM формы совпадает с Brave.
   - Новый encoder использует W3C byte rules: alphanumeric и `* - . _` сохраняются, `~` становится `%7E`, space — `+`, escapes — uppercase `%HH`, textarea/newlines — CRLF. Empty file становится `file=`, hidden `_charset_` — `UTF-8`.
   - Общий обход пропускает non-element nodes вместо ошибочного `UNSUPPORTED_FORMAT`. CRLF обрабатывается целым text view, поэтому пара CR LF не дублируется. Output OOM, invalid arguments, runtime disable и physical `NOT_COMPILED` покрыты consumers.

3. **Brave oracle и pinned revision delta.**
   - `tools/capture_brave.py --forms` получает initial controls, validity/ownership flags и `FormData`. `--forms-submit` перехватывает реальные `Network.requestWillBeSent` GET URLs на local closed port; `HTMLFormElement.prototype.submit.call(form)` исключает shadowing от `name="submit"`.
   - После submit oracle восстанавливает original `action`, `method`, `novalidate`, поэтому последующий canonical DOM снова соответствует исходному HTML. JS exceptions превращаются в явный capture failure; pending network events не теряются между DevTools calls.
   - **Brave Browser 159.1.101.68**, 640×480, DPR 1: **1 DOM document, 0 differences**, **5 real GET submissions**. Core содержит **20 fields** по W3C HTML5; Chromium 159 дополнительно включает `datalist_child=no`. Удаление только этого documented revision delta делает остальные 20 полей побайтово совпадающими с Athena. Full browser pixel/control-rendering parity не заявляется.

4. **Numbered case и deterministic evidence.**
   - `001170_html50_forms` содержит English README, C99/C++11/C++20/disabled consumers, C++20 deterministic bake, input forms для core/empty/states/charset/non_utf8 и machine-readable `forms-v1.json`.
   - Package — **13 440 bytes / `0x54EDCF7C`**, 23 sections, two sources, two reads. Exact POST body FNV-1a — **`0xE8F65AC3`**. Пять form submissions включают дополнительные `_charset_` и non-UTF-8 fixtures; core comparison остаётся неизменным.
   - Repeated/reordered/CRLF builds byte-identical. `tools/html50_forms_evidence.py --check` воспроизводит JSON/manifest без изменений; registry generator — **1 094 cases / 4 380 files / zero changed**.
   - Полный VS2026 CMake Debug CTest после single-email regression — **1 228/1 228**. Manifest — **1 170 cases**, **2 238 mappings**, **81 projects VS2013/2017**, **128 modern projects**, **77 VS2013 tests**, **5/5 solutions**, все evidence/license/source guards успешны.
   - Focused VS2013 завершён за **118.228 s**, VS2026 — **88.641 s**, отдельная WSL manifest/license проверка — **96.724 s**; суммарно **5:03.593** по этапам. Фоновый gate достиг лимита **300 s** уже в manifest-фазе после успешных compilers; та же manifest-команда завершена foreground успешно. Это timeout runner, а не compiler/test failure.
   - Этап 4.6.2.1 — четвёртый пункт текущей cadence group; полная compiler matrix и hosted CI выполняются после 10 пунктов и перед release.
   - Этапы **4.6.2.2 advanced sanitization/constraint validation**, **4.6.2.3 activated forms/control rendering** и **4.6.2.4 media/resources** остаются следующими. Полный form-validation registry сохраняет `IMPLEMENTING`.

## 2026-12-27 — Этап 4.6.1: HTML 5.0 tokenizer/tree construction и Brave DOM parity

1. **Feature и потоковый tokenizer.**
   - Добавлены default-on `ATHENA_HTML50_ENABLED`, optional feature ID 42 и HTML profile 7. `athena_config_create()` включает compiled feature, disabled configuration не может его включить.
   - Tokenizer потребляет один token без token array: tag/attribute states, comments/DOCTYPE, RCDATA, RAWTEXT и PLAINTEXT. Duplicate attributes сохраняют первое значение, non-void self-closing не закрывает HTML element.
   - Named/numeric entities используют общий lookup; invalid scalar references получают U+FFFD. Malformed UTF-8 и embedded NUL отклоняются. PLAINTEXT сохраняет literal apparent end tag без entity decoding.

2. **Bounded tree construction и binary compatibility.**
   - Tree builder имеет 256 open-element records, 64 foster records и 32 active-formatting records. Реализованы implied `HTML/HEAD/BODY`, optional ends, direct `TBODY`, optional table groups и adjacent text merge.
   - Foster insertion перемещает preorder records и обновляет parent/sibling/subtree/attribute/open/foster indices. `CAPTION` имеет отдельный mode, поэтому его текст остаётся внутри caption.
   - Active formatting восстанавливается перед text/inline starts и не создаёт безусловный дополнительный node после end tag. Reconstruction копирует node value перед vector insertion, исключая dangling reference при reallocation.
   - Исправлены raw close по bounded byte view, ASCII case-insensitive uppercase raw end tags через stack canonical name, implied head-level, attribute ownership/first ranges, merge scratch и attribute ownership после foster insertion. Пакеты используют прежние 64-byte header/sections и two-read matched loading без runtime HTML parsing.

3. **Canonical Brave oracle.**
   - `tools/capture_brave.py --dom` получает canonical tree через `Runtime.evaluate`, не меняя прежний screenshot workflow. `tools/html50_dom.py` сравнивает browser tree с ATHB preorder и поддерживает repository-relative и absolute Windows paths через `rsplit(":", 1)`.
   - Pinned **Brave Browser 159.1.101.68 (Chromium 159)**, 640×480, DPR 1. Четыре canonical DOM documents имеют **0 differences**. Whitespace-only text и comment/DOCTYPE node kinds исключены; template children читаются из `template.content`.
   - Actual browser metadata сохранены в `golden/browser-*.json`. Проверка повторяется без browser/network; RGBA renderer output отделён и не выдаётся за browser pixel parity.

4. **Numbered case и executable evidence.**
   - `001169_html50_parser` содержит все 101 inventory elements, implied/recovery/tokens/index, English README, C99/C++11/C++20/disabled targets и deterministic bake test. Recovery принимается, malformed UTF-8 и NUL отклоняются.
   - Index: 25 856 bytes / `0x41D4BDFC`, RGBA `0x5F474A15`, PNG 3 861 / `0x8AAF054F`; 179 nodes, 104 boxes, 70 runs, 335 glyphs, 70 commands, one batch.
   - Implied: 2 048 / `0xDB6D3B41`, RGBA `0xE97FB9D5`, PNG 2 042 / `0x1D2F241D`; seven nodes, three boxes, seven runs, 11 glyphs, seven commands, one batch.
   - Recovery: 3 712 / `0xA0D9833D`, RGBA `0x4BF99BA5`, PNG 2 069 / `0x9902FAF0`; 25 nodes, 15 boxes, six runs, 11 glyphs, six commands, one batch.
   - Tokens: 3 136 / `0x1C9B378F`, RGBA `0x9071C7E5`, PNG 2 205 / `0xBC62890F`; 12 nodes, six boxes, 12 runs, 36 glyphs, 12 commands, one batch. `</TEXTAREA>` и `</SCRIPT>` проверяют ASCII case-insensitive raw-end recognition и повторный Brave capture.
   - Registry behaviors `000339–000341`, `000344`, `000348` получили `PASS` с shared evidence. Fragment parsing, forms/media, canvas и navigation остаются `IMPLEMENTING`; script execution сохраняет `N/A:scripting-stage-12.6`. Полный HTML5/html5lib и UA stylesheet не заявлены завершёнными.

5. **Integration и уже подтверждённая проверка.**
   - `tools/html50_evidence.py` проверяет profile/feature bit 42, binary/layout/paint counts, browser metadata/version, zero DOM differences и actual RGBA перед генерацией PNG/manifests/JSON. `tools/check_manifests.py` повторяет DOM parity и regenerates evidence без изменений.
   - Все committed solutions содержат новые targets: **78 projects VS2013/2017**, **123 projects VS2019/2022/2026**, **74 unique VS2013 tests per configuration**.
   - Полный VS2026 CMake Debug build и **1 223/1 223 CTest** успешны, включая applications и прежние HTML/XHTML profiles. Manifest: **1 169 cases**, **2 236 mappings**, generator/evidence — zero changed files.
   - Полный VS2026 CMake Debug CTest после uppercase raw-end regression — **1 223/1 223**, `0 tests failed`. `html50_evidence.py --check` подтверждает actual RGBA/PNG/manifest/JSON без изменений.
   - Финальный focused VS2013→VS2026→manifest gate завершён за **2:42.664**: VS2013 — **40.087 s**, VS2026 — **24.737 s**, manifest/license — **97.700 s**, whitespace — **0.125 s**. Manifest — **1 169 cases**, **2 236 mappings**, **5/5 solutions**, **74 VS2013 tests**, все guards успешны.
   - Этап **4.6.1** — третий пункт текущей cadence group; полная matrix/hosted CI выполняются после 10 пунктов и перед release. Этапы **4.6.2 forms/media/resources** и **4.6.3 extended corpus** остаются следующими задачами.

## 2026-12-27 — Этап 4.5: XHTML 1.0/1.1, реализация и evidence

1. **Feature contract и общий binary path.**
   - Добавлены default-on `ATHENA_XHTML_ENABLED`, optional feature ID 41, HTML profiles 5/6 и независимый runtime configuration bit. Physically disabled implementation возвращает `NOT_COMPILED` для XHTML-specific operations.
   - Добавлен C99 `athena_dom_language`: для XHTML `xml:lang` имеет приоритет над `lang`, остальные profiles используют `lang`, отсутствие значения возвращает empty borrowed view. `athena_html20_form_encode` принимает XHTML images без изменения request ABI.
   - XHTML использует существующие linear preorder DOM, layout/paint sections, 64-byte header и two-read matched loading. Package pointers и runtime DOM construction не требуются.

2. **Строгий iterative XML parser.**
   - `tools/athena_bake.cpp` получил bounded 256-entry stack и source-cursor parsing без рекурсии. Реализованы XML declaration/UTF-8 BOM, non-reserved PI, comments, CDATA, exact public/system DOCTYPE, required root namespace, lowercase element/attribute lookup и exact end-tag matching.
   - Quoted attributes, полные boolean values, required end tags, proper nesting и запрет HTML implied ends/unknown recovery обязательны. Поддержаны `<p />`, `<br></br>` и обычные empty-element forms.
   - XML character scanner отклоняет malformed UTF-8, NUL, form feed, surrogates и noncharacters. Entity pipeline поддерживает predefined XML entities, `&apos;`, lowercase decimal/hex references и полный HTML/XHTML named set через sorted lookup; Latin-1 tables переиспользуются.
   - Attribute whitespace нормализуется до interning; non-CDATA language/ID trimming/collapse и unique-ID validation исполняются до binary serialization.

3. **DTD profiles, Ruby и tables.**
   - XHTML 1.0 Strict содержит 77 элементов, Transitional добавляет 14, Frameset — `frame`, `frameset`, `noframes`. XHTML 1.1 содержит 83 элемента, включая `ruby/rbc/rtc/rb/rt/rp`, и отклоняет legacy/frames/target/applicable `name` behavior.
   - Проверяются deep `a`, `pre`, `button`, `label`, `form` exclusions, required attributes, simple/complex Ruby и positive `rbspan`.
   - Direct `TR` остаётся direct child без implied `TBODY`; смешивание direct rows и `TBODY`, пустые tables/rows отклоняются. Existing bounded table measurement и visual section order сохранены.

4. **Официальные источники и registry.**
   - `tools/spec_inventory.py` больше не подменяет XHTML DTD HTML 4.01 Strict. XHTML 1.0 извлекается из официального `xhtml1-strict.dtd`; XHTML 1.1 — из `xhtml11.dtd` и модулей struct/text/inline/block/forms/tables/Ruby.
   - Inventory сохраняет 950 HTML records и 144 unique elements, XHTML 1.0/1.1 — 77/83. `.url` sidecars остаются в `build/spec-sources`.
   - Registry behaviors `000423–000425`, `000427–000429`, `000430–000432`, `000434–000436` связаны с executable evidence; navigation `000426/000433` остаётся `IMPLEMENTING`. Общий coverage — 2 236 mappings.

5. **Numbered case и deterministic evidence.**
   - `001168_xhtml_profiles` содержит четыре input profiles, English README, C99/C++11/C++20/disabled consumers и C++20 bake test. Проверены repeated/reversed/CRLF determinism, explicit empty-end forms, optional-attributes positive case, 60 malformed documents и malformed UTF-8.
   - Strict: 25 600 bytes / `0x687490CA`, RGBA `0x0A404765`, PNG 5 128 / `0xB16F8F4B`; 205 nodes, 82 boxes, 71 runs, 306 glyphs, 87 commands, 29 batches.
   - Transitional: 7 808 / `0x69B76149`, RGBA `0x1B157F65`, PNG 3 046 / `0xC81B6D4B`; 53 nodes, 17 boxes, 24 runs, 117 glyphs, 25 commands, two batches.
   - Frameset: 2 368 / `0x4DEB6CF1`, RGBA `0x17C860E5`, PNG 2 044 / `0x3AD37954`; 17 nodes, five boxes, three runs, nine glyphs, three commands, one batch.
   - XHTML 1.1: 9 344 / `0x6CDB8243`, RGBA `0x31691CB5`, PNG 3 146 / `0xC861CE81`; 71 nodes, 33 boxes, 24 runs, 84 glyphs, 30 commands, 13 batches.
   - `tools/xhtml_evidence.py --check` воспроизводит все четыре packages/PNGs/manifests/JSON с zero changed files. Disabled target загружает optional-feature package двумя reads и подтверждает `NOT_COMPILED` для language/FORM operations.

6. **Интеграция и проверенные промежуточные результаты.**
   - Добавлены targets во все committed solutions и native runners. Итоговые counts: **1 168 cases**, **75 projects VS2013/2017**, **118 projects VS2019/2022/2026**, **71 unique VS2013 test per configuration**.
   - Полный VS2026 CMake Debug build и **1 218/1 218 CTest** успешны, включая applications, прежние HTML profiles, XHTML C99/C++11/C++20/disabled и 60 rejection inputs.
   - `tools/check_manifests.py`, `tools/generate_feature_registry.py --check`, `tools/xhtml_evidence.py --check` успешны.
   - DTD audit добавил optional `LINK/@href`, unnamed `SELECT`/`TEXTAREA`, optional `PARAM/@name`, `FIELDSET` без `LEGEND`, порядок direct-row sections, XML declaration position и Ruby text/stray-part restrictions. Число rejection inputs увеличено с 53 до **60**, positive optional-attributes package принят.
   - Первая VS2013 сборка выявила `C4127` от `while (0)` в test macro; macro переведён на `else ((void)0`, повторная four-configuration проверка успешна. Предыдущий focused run был остановлен до manifest-фазы для этих DTD fixes, а не из-за нового compiler failure.
   - Финальный focused gate завершён за **2:59.535**: VS2013 — **41.324 s**, VS2026 — **29.357 s**, manifest/license — **108.661 s**, whitespace — **0.178 s**. Все applications, committed solutions и guards успешны.
   - Полный VS2026 CMake build/CTest повторён после DTD fixes: **1 218/1 218**, `0 tests failed`. Этап 4.5 отмечен `[done]`; это второй пункт текущей cadence group, поэтому полная matrix и hosted CI выполняются после 10 пунктов и обязательно перед release.

## 2026-12-27 — Verification cadence update

- Обычный gate теперь состоит из **VS2013 и VS2026** с последующей manifest/license validation. Полная локальная compiler matrix и hosted CI обязательны после **10 завершённых пунктов `TASKS.md`** с момента предыдущей полной проверки и перед release независимо от counter.
- `tools/Verify-LocalMatrix.ps1` по умолчанию запускает focused gate; `-Full` добавляет все native/WSL configurations и VS2022 Debug/Release, `-HostedCI` запускает и ожидает hosted workflow по опубликованному SHA.
- Запущенный ранее full gate был остановлен по новому правилу до завершения всех compilers. Пункт **1.10.3** является первым в текущей cadence group; предыдущая полная проверка **20:05.308** сохранена в evidence.

## 2026-12-27 — Этап 1.10.3: External Boost header adapter (завершено)

1. **Conditional external API без default dependency.**
   - `athena::json::external::stream_parser` объявляется только при user-provided `boost/json/stream_parser.hpp` и `ATHENA_JSON_EXTERNAL_BOOST_ENABLED=1`. Default core без Boost headers не содержит adapter и не получает feature 40.
   - `boost/json/src.hpp` включается ровно один раз в implementation TU. Это устраняет multiple definitions и сохраняет единый C++11/C++20 integration path.
   - `boost::json::storage_ptr` и `boost::json::value` сохраняют Boost ownership/allocation behavior; native immutable values не подменяют external types. `source_revision()` и `source_url()` возвращают pinned Boost.JSON revision/repository.

2. **Runtime behavior и error mapping.**
   - Реализованы `reset`, chunked `write_some`, `write`, `finish`, `done`, `release`, scratch constructors, parse options conversion и `enable(false)`. Reset сохраняет runtime disabled state. Errors преобразуются в Athena `error_code`, включая `extra_data`, `incomplete`, `invalid_state` и `disabled`.
   - `release(error_code&)` вызывает `finish` при необходимости и не использует throwing Boost path для обычных grammar errors. Boost exception category преобразуется в `out_of_memory`.

3. **Numbered case и oracle coverage.**
   - `001167_boost_json_adapter` проверяет default C99 core без Boost, external parser с `monotonic_resource`/`storage_ptr`, chunk boundaries, `finish`/`release`, extra data, precise options и runtime disable/reset.
   - `boost_json_adapter_optout.cpp` доказывает physical opt-out при уже подключённых Boost headers. `boost_json_default_smoke.c` доказывает отсутствие обязательной Boost dependency в обычной матрице.
   - `tools/check_json_oracle.py` выполняет три executables: обычный differential **879 comparisons, 0 mismatches**, external smoke success и explicit opt-out success. Manifest: **1 167 cases**, **72 projects VS2013/2017**, **113 projects modern IDEs**, **68 VS2013 tests**, все golden/license/source guards PASS.
   - Focused VS2013 завершён за **90.772 s**, VS2026 — за **91.189 s**; все targets успешны. External smoke и explicit opt-out также успешны. Manifest/license validation завершена за **108.819 s**; весь focused gate — **4:50.901** против **20:05.308** полной матрицы. Полная матрица и hosted CI будут обязательны после 10 завершённых пунктов и перед release.

## 2026-12-27 — Build-system optimization

1. **Измеренный baseline и I/O bottleneck.**
   - Исходный GCC Debug clean-first: **71.25 s wall**, **101.78 s user**, **35.24 s sys**. `/mnt/d` использует 9p, поэтому повторное чтение/запись header и artifacts имеет заметную долю стоимости.
   - Параллельный запуск native, WSL, Release и manifest матриц увеличивал contention. Последовательный `tools/Verify-LocalMatrix.ps1` выполняет все те же configurations и tests без их одновременной конкуренции за диск.

2. **Unified default-on implementation.**
   - Удалены пять избыточных full implementation libraries: bake/realloc/offset/streaming/package теперь используют общий `athena_implementation_cpp11`. Minimal/disabled/from-memory-fixed и C++20 variants остаются отдельными из-за macro profiles.
   - Offline solutions содержат **71 project VS2013/2017** и **112 projects VS2019/2022/2026**. Все references обновлены, binary behavior и полный набор тестов сохранены.

3. **PCH отклонён по фактическим замерам.**
   - Unified без PCH на `-j4`: **75.52 s**. Shared PCH: **107.30 s**, при уменьшении user CPU увеличение I/O на 9p дало худший wall time. PCH файлы: **4.9 MB C99**, **16 MB C++11**, **26 MB C++20**. PCH implementation и helper files удалены.
   - Feature defaults получили числовые `1/0` expansions, сохраняющие default-on и master opt-out с одинаковыми macro definitions в consumers.

4. **Последовательный incremental runner.**
   - Unified clean-first на `-j8`: **57.67 s wall**, **109.98 s user**, **55.75 s sys**; после него полный GCC Debug CTest завершил **1 211/1 211** успешно.
   - Добавлены `tools/verify_wsl.sh` (шесть configurations, default `-j8`, sanitizers и manifest) и `tools/Verify-LocalMatrix.ps1` (native → WSL → VS2022 Debug/Release → whitespace). Native использует incremental `/m:4`; `ATHENA_NATIVE_REBUILD=1` включает explicit full rebuild.
   - Методика и raw timings записаны в `docs/build-performance.md`; правила последовательной матрицы закреплены в `AGENTS.md`.
   - Итоговый последовательный gate завершён за **20:05.308**: native **7:59.847**, WSL matrix **612 s**, VS2022 Debug **51.009 s**, Release **56.486 s**. VS2013–VS2026 успешны; все шесть WSL configurations — **1 211/1 211** каждая; VS2022 Debug/Release — **1 212/1 212** каждая. Manifest/license guards и `git diff --check` успешны.

## 2026-12-27 — Default-on feature policy и JSON DOM/serialization (core завершено)

### Реализовано

1. **Default-on/opt-out policy.**
   - Все 43 feature macros в section 02 теперь по умолчанию `ATHENA_FEATURES_DEFAULT=1`. Конкретный `ATHENA_..._ENABLED=0` физически отключает выбранную возможность во всех translation units. `ATHENA_FEATURES_DEFAULT=0` предоставляет явный minimal/embedded profile.
   - `athena_config_create()` включает все compiled features по умолчанию; `athena_config_set_feature(..., 0)` реализует runtime opt-out. Operation-specific file/streaming/backend flags по-прежнему выбирают действия независимо.
   - Добавлены `athena_implementation_minimal_cpp11` для master opt-out и `athena_implementation_disabled_cpp11` для targeted HTML/string/JSON/source-compiler opt-outs. Fixed tests явно задают disabled macros и проверяют bounded behavior без изменения обычного default.

2. **Bounded DOM/value и stream parser.**
   - Добавлены linear preorder nodes, shared key/text storage, caller-owned document lifetime, `value`/`array`/`object` read-only views и checked lookup. Duplicate keys получают last-key-wins semantics, superseded records пропускаются при iteration.
   - `stream_parser` поддерживает independent temporary/value resources, `reset`, `write_some`, `write`, `finish`, `done`, `release`, `reserve`, runtime enable/growth и fixed memory. Initial capacity — 32 nodes/256 chars, рост ограничен compile/runtime switches.
   - `001165_json_stream` проверяет embedded NUL, duplicate keys, traversal, ownership после reset, extra data, `finish`/`release`, fixed reservation и exhaustion.

3. **Streaming serialization.**
   - `serializer` использует bounded container frames и output buffers вплоть до одного байта. Strings имеют bounded escape handling, containers — caller scratch для большой глубины, whole-document temporary string не создаётся.
   - Double formatting использует exact binary rational, bounded decimal scaling и shortest 1–17-digit round-trip candidates. Подтверждены `0e+00`, `-0e+00`, `1e+00`, `5e-324`, min normal, max finite и другие boundary cases. `Infinity`/`NaN` управляются независимой option.
   - Исправлены decimal point placement, closing-quote completion, PowerShell conditional definitions, GCC type qualification и test fixtures. `001166_json_serialization` проходит C++11/C++20.

4. **Boost serialization differential и docs.**
   - `json_oracle.cpp` теперь дополнительно сравнивает Boost/Athena DOM serialization для каждого принятого vector с one-byte reads. Результат — **879 comparisons, 0 mismatches**, включая **4 duplicate-key serialization checks** и одну уже задокументированную upstream chunk anomaly.
   - Добавлены `docs/json.md`, JSON section в root README, default-on правила во все связанные profile guides и `AGENTS.md`. Три новых README приведены к обязательным ID/section requirements.
   - Offline solutions содержат **76 projects VS2013/2017** и **117 VS2019/2022/2026**, включая minimal/disabled implementations и все JSON targets. VS2013 runner содержит **67 unique tests**. Generated default projects сохраняют прежний preprocessor block.

5. **Apache-2.0 license и авторство.**
   - В начало `athena.h` добавлен license block с `Copyright (c) 2026 wh1t3lord`, Apache-2.0 terms, ссылкой на `LICENSE` и `SPDX-License-Identifier: Apache-2.0`; email отсутствует.
   - `tools/check_manifests.py` проверяет обязательный copyright, license/SPDX terms и отсутствие email в начальном header. Правило закреплено в `AGENTS.md`.

### Подтверждённая проверка

- Полный VS2022 Debug: **1 212/1 212 tests passed**, включая applications и default-on baseline.
- Boost differential: **879 comparisons, 0 mismatches** с exact serialization и pinned dependency revisions.
- Manifest validation: **1 166 cases**, **1 094 registry cases**, **2 205 baseline mappings**, **5/5 solutions**, **67 VS2013 tests** — PASS.
- Полный VS2022 Release: **1 212/1 212 tests passed**.
- Первая VS2013 native сборка выявила unsupported `static constexpr` в DOM handler limits. Limits и SAX test limits переведены на 32-bit enum constants; итоговая VS2013 Win32/x64 × Debug/Release проверка успешна, включая SAX, DOM, fixed и serialization tests. Первая WSL GCC Debug конфигурация завершила **1 211/1 211** tests.
- GCC Release дополнительно выявил `maybe-uninitialized` для digit/exponent arrays в scientific formatter. Массивы инициализируются нулями; targeted serialization tests успешно прошли на GCC и Clang Release перед повторной полной матрицей.

## 2026-12-26 — Этап 1.10: streaming JSON, SAX и Boost differential (в работе)

### Реализовано

1. **Single-header SAX core и feature switches.**
   - В section 17A добавлены `ATHENA_JSON_ENABLED`, `ATHENA_JSON_PRECISE_ENABLED`, `ATHENA_JSON_EXTERNAL_BOOST_ENABLED` и feature IDs 38–40. Реализованы `parse_options`, `number_precision`, `string_view`, `error_code` и `basic_parser<Handler>` с C++11 API.
   - `reset`, `write`, `write_some`, `done`, `last_error`, `fail` и `handler()` работают без исключений и STL-владения. Ошибки sticky; последующий input после готового документа останавливается на первом не-whitespace байте.
   - Default depth 32 использует inline frames. Большая глубина размещается в выровненном caller scratch или явном `memory_resource`; отсутствие бюджета возвращает `out_of_memory`, превышение `max_depth` — `too_deep`.

2. **Итеративная grammar и continuation state.**
   - Arrays/objects имеют compact phases с counts и trailing-comma policy. Литералы, строки, escapes, comments и numbers продолжаются на произвольной границе входа без рекурсии и whole-document temporary.
   - UTF-8 проверяется по диапазонам с continuation bytes; UTF-16 surrogate pairs поддерживают replacement policy. Исправлены literal offset, escape-after-surrogate transition и обработка `/` внутри активных string/comment states.
   - Comments допускаются только в whitespace positions, включая trailing comments после complete document. Незакрытый trailing comment возвращает `incomplete` при `finish`.
   - Длинные строки передаются SAX частями с cumulative decoded size. Кейс с 20 000 байтами строки не требует document-sized scratch.

3. **Числа и precise conversion.**
   - Signed/unsigned integer selection сохраняет полный uint64 range. Нулевой integer остаётся integer, overflow 21-й цифры переводит число в double без отброшенной integer-семантики.
   - Precise mode использует bounded 80-limb bigint, итеративное деление и round-to-nearest-even. Поддержаны 768 significant digits и sticky remainder без locale-dependent `strtod`.
   - Исправлен carry при сдвиге bigint через 64-bit boundary. Проверены `0.1`, minimum normal/subnormal, maximum finite double, signed zero, overflow и discarded-precision tie.

4. **Numbered tests и pinned Boost oracle.**
   - `001164_stream_json` проверяет whole input, каждый двухчастный split и побайтовую подачу через normalized semantic digest. Отдельные C99 disabled target и English README включены в CMake/manifest.
   - `tools/check_json_oracle.py` проверяет exact Git commits Boost.JSON и 15 transitive dependencies, записывает `build/json-oracle/revisions.txt` и собирает C++20 oracle только в `build/`.
   - После исправлений получено **879 comparisons, 0 mismatches**. Duplicate-key DOM semantics отложены для `stream_parser`; SAX emission не подменяется deduplication.
   - Зафиксирована одна upstream chunk anomaly: Boost `basic_parser_impl.hpp:1697` теряет replacement из local temporary при определённом split. Whole Boost и whole/byte Athena совпадают; one-byte Boost отличается и учитывается отдельным счётчиком с точным именем case и source evidence.

### Промежуточная проверка

- VS2022 C++11 SAX, C++20 SAX и disabled C99: **3/3 tests passed**. `git diff --check` успешен, artifacts остаются в `build/`.
- Следующий implementation пункт — bounded linear `value`, `stream_parser` (`write_some`, `write`, `finish`, `release`) и serialization с последующей полной compiler/sanitizer matrix.

## 2026-12-26 — Этап 1.9: VS2013-compatible PMR string

### Реализовано

1. **Single-header `athena::pmr::string` и feature 37.**
   - Добавлены `ATHENA_STRING_ENABLED` и append-only `ATHENA_FEATURE_STRING=37`. C++11/VS2013 API расположен в section 16A `athena.h`; `athena.cpp` и новые implementation files не требуются.
   - Inline capacity — 15 bytes с trailing null. `size`/`capacity`/`npos` — 32-bit, поэтому строки больше 65 535 байт не упираются в 16-bit vector index. Текущий object — 48 bytes x64/40 bytes x86, без serialization ABI.
   - Короткие строки работают без resource и allocations. Большие строки используют один contiguous resource allocation, а не linked character list или неявный chunk cache.
   - Copy/move/swap сохраняют resource ownership. Move между одинаковыми resources крадёт heap buffer; cross-resource assignment копирует через destination resource и очищает source только после успеха. `swap()` требует одинаковый resource.

2. **Runtime memory policy и failures.**
   - `ATHENA_REALLOCATION_ENABLED=1` физически включает growth, а per-instance `enable_growth(1)` разрешает его во время выполнения. Resource pointer не является владельцем и должен пережить строку и views.
   - Глобального default allocator нет. Null resource разрешает inline operations и возвращает `ATHENA_STATUS_OUT_OF_MEMORY` при необходимости роста.
   - Capacity growth начинается с 31/63/127 и использует exact requested value при необходимости. `clear()` сохраняет capacity, `shrink_to_fit()` возвращает inline storage при возможности.
   - Fallible operations возвращают `athena_status_t` и сохраняют прежнее содержимое при ошибке. `status()` возвращает результат последнего mutating call. Исключения, STL ownership и mutable global state отсутствуют.

3. **C++20-compatible operations и alias safety.**
   - Реализованы constructors, copy/move assignment, `assign`/`append` включая ranges, count+char `insert`/`replace`, `erase`, `resize`, `reserve`, `shrink_to_fit`, `push_back`/`pop_back` и `clear`.
   - Read-only API включает data/iterators, `at`, `try_at`, positional `compare`, `find`/`rfind`, first/last-of and first/last-not-of, `substr`, `view`, C++20 `contains`, `starts_with`, `ends_with`.
   - Embedded NUL поддерживается explicit length. `char8_t` используется только byte-preserving conversion, без `char8_t` в C99 ABI.
   - Self-insert/replace использует bounded temporary string с тем же resource, поэтому reallocation не портит source range. Compare/lookup использует прямые bounded ranges без temporary allocation.

4. **Shared-string policy.**
   - Обычный mutable string автоматически не дедуплицируется: hash/collision/lease costs были бы больше выгоды для одноразовых значений. Immutable keys могут передаваться в существующий shared-string pipeline через allocation-free `view()` без второго владельца или скрытого cache.
   - Документированы отличия от `std::pmr::string`: отсутствие global new/delete default allocator и status-based replacements для throwing paths. Другие safe call forms остаются привычными C++ operations.

5. **Tests, docs и offline integration.**
   - Создан `001163_pmr_string` с English README. C++11 проверяет SSO, aliases, copy/move/swap, ranges, positional compare, lookup, growth/fixed exhaustion и resource lifetime. C++20 дополнительно сравнивает результаты с `std::pmr::string` и проверяет `contains`/prefix/suffix/`char8_t`.
   - Disabled C target подтверждает отсутствие feature 37. Тесты не требуют package/pixel goldens и не создают artifacts.
   - Добавлены `docs/pmr-string.md`, root README usage и IDE documentation. Offline projects получили append-only GUID `62–64`: **69 projects VS2013/2017**, **107 projects VS2019/2022/2026**, **62 unique VS2013 tests**.
   - Test manifest содержит **1 163 cases** и **1 204 VS2022 tests**. Manifest validator подтверждает все 1 094 registry cases, 2 205 baseline mappings и 5/5 solutions.

### Проверка на текущем дереве

- VS2022 Debug и Release: **1 204/1 204** каждый, включая C++11/C++20/disabled targets и `std::pmr::string` differential behavior.
- WSL GCC Debug: **1 203/1 203**.
- VS2013 выявил `C4127` в test macro `do { ... } while (false)`; macro заменён на проектный `if/else` pattern. GCC Release выявил optimizer warning на записи trailing null. После `reserve` добавлена проверка `count <= capacity_`, а завершение строки выбирает storage по `size_`. Дополнительно union heap/local заменён отдельными полями, исключая union aliasing; move обнуляет source heap pointer. Layout — 48 bytes x64/40 bytes x86.
- Финальный review подтвердил probe: после heap growth `resize(2)` оставлял stale byte вместо null. `terminate()` теперь использует inline storage только при `size_ <= 15 && capacity_ <= 15`, иначе записывает null в heap. `resize` и `clear` после роста покрыты отдельным regression test и повторной матрицей.
- Native matrix после trailing-null fix завершена: VS2013 Win32/x64 × Debug/Release, VS2017/2019/2022/2026 committed solutions и все applications успешны; PMR smoke подтверждён на каждой студии. WSL GCC/Clang Debug/Release и обе ASan+UBSan конфигурации — **1 203/1 203** каждая; всего шесть успешных WSL runners. Manifest validation: 1 163 cases, 1 094 registry cases, 2 205 baseline mappings, 62 VS2013 tests и 5/5 solutions — PASS. `git diff --check`, отсутствие root artifacts и `athena.cpp` подтверждены.
- В `TASKS.md` добавлен этап 18: измеряемый cache audit всех секций `athena.h`, pinned Emscripten/WASM gallery со всеми ordered cases и held-key navigation, отдельный Debug UI control для Athena DevTools, GitHub Pages workflow/deploy и Brave acceptance. Responsive проверка охватывает 12 заданных разрешений при DPR 1 с настоящим relayout, screenshots и console evidence. Правила измерений и публикации зафиксированы в `AGENTS.md`.

## 2026-12-26 — Этап 4.4: HTML 4.01 profiles и table sections

### Реализовано

1. **Strict/Transitional/Frameset и binary feature.**
   - Добавлены `ATHENA_HTML401_ENABLED`, optional feature ID `36`, HTML profile `4` и baker selection `html-profile html4.01`. Exact public identifiers выбирают Strict, Transitional или Frameset; несовместимые declarations отклоняются.
   - Strict fixture покрывает все 77 элементов pinned inventory. Transitional добавляет 14 legacy элементов и presentation attributes; Frameset добавляет `FRAMESET`, `FRAME`, `NOFRAMES` и запрещает обычный root `BODY`.
   - Источники — W3C HTML 4.01 Recommendation 24-Dec-1999 и опубликованные DTD. Strict SHA-256 `b286ff1eaa438fd4a8510000e0acb2e6568ecb8d1406157f509e957e6070f9cc`, Transitional `193c294dd5df542297dd8f6109916776f7ef274691a3cb98c9fcc7a4a00cfb49`, Frameset `5be98c2e61b4ebc90244cb8891c28764258406d0edbac56fc705dacaa2f56cef`.
   - Iterative parser сохраняет preorder DOM, raw STYLE/SCRIPT, optional end tags, `PLAINTEXT` EOF, historical entities и supported implied document structure. Empty `FRAMESET`, misplaced `NOFRAMES` и DTD-incompatible content отклоняются без output.

2. **Table groups, rowspan occupancy и layout.**
   - `TABLE` принимает `CAPTION?`, leading `COL|COLGROUP*`, optional `THEAD`, optional `TFOOT` и nonempty `TBODY+`; captions внутри sections и columns после rows запрещены.
   - Direct `TR` создаёт настоящий implied `TBODY` с корректными parent/sibling/subtree ranges. Optional `THEAD`/`TFOOT`/`TBODY`/`COLGROUP`/`OPTGROUP` и legacy inline content используют общий bounded stack без рекурсии.
   - Fixed 256-column occupancy теперь сохраняет rowspan на следующую строку. Исправлена обработка direct rows: sibling traversal больше не повторяет одну и ту же строку и не завышает table height.
   - Каждая section получает отдельный group ID, поэтому rowspan не может перейти в другой `TBODY`. Позитивный fixture имеет `ROWSPAN=2` и cell height 42; следующая cell располагается во второй колонке вместе с предыдущей nonspanning cell.
   - Visual order `THEAD → TBODY → TFOOT` вычисляется offline через absolute section offsets. При закрытии section восстанавливается исходный table-flow, сохраняя preorder DOM и независимость nested tables.
   - Strict table — width 512, height 132, top caption width 508. `COL`/`COLGROUP`/row sections не создают лишних independent paint primitives; geometry остаётся в существующих linear layout/paint records.

3. **DTD attributes и FORM behavior.**
   - Добавлены core/i18n и applicable event attributes, unique IDs, required `SCRIPT`/`STYLE TYPE`, `OPTGROUP LABEL`, `BDO DIR`, `PARAM NAME`, `IMG`/`AREA ALT`, `FORM ACTION`, `MAP NAME` и первый `FIELDSET LEGEND`.
   - `FRAME`, `RULES`, `SCOPE`, input/button types и positive spans до 255 проверяются lookup/number validators. Strict deprecated elements/presentation attributes отклоняются; event attributes сохраняются как metadata без script execution.
   - Обязательные ограничения отделены от набора разрешённых attributes, поэтому HTML4 additions не мешают legacy validation того же элемента.
   - `athena_html20_form_encode` принимает HTML4.01 и сохраняет caller-output/no-allocation API. `OPTION` обходится в document order через `OPTGROUP`; disabled controls/options/groups исключаются, readonly сохраняется, file и неактивированный BUTTON не участвуют в initial submit.
   - Strict FORM POST: target `submit`, body `field=value&readonly=read&choice=Option&area=Text`, field count 4. GET добавляет тот же query. `ATHENA_LAYOUT_TEXT_CONTROL` и public comments обновлены для feature 36 без изменения существующего ABI.

4. **HTML 3.2 regression и executable evidence.**
   - Исправлены rowspan occupancy и однократная обработка direct `TR`. HTML3.2 fixture теперь явно использует три колонки: `TH` и wide cell имеют `COLSPAN=3`; continuation cell разделяет вторую колонку с предыдущей nonspanning cell.
   - HTML3.2 package — 26 048 bytes, `0xE5AB314F`, 192 nodes, 69 boxes, 81 texts, 398 glyphs, 96 commands, 26 batches. Table остаётся 512×100, rowspan 38, nested 40×20; RGBA — `0xCF963BE4`, PNG — 6 202 bytes / `0x480434A3`.
   - HTML4.01 Strict: **24 640 bytes / `0x05E9714F`**, 25 sections, 208 nodes, 83 boxes, 61 texts, 292 glyphs, 77 commands, 29 batches, two reads. RGBA — `0xF6702265`; PNG — **5 045 bytes / `0xFF860266`**.
   - Transitional: **8 512 bytes / `0x4C391442`**, 52 nodes, 17 boxes, 28 texts, 151 glyphs, 29 commands, two batches; RGBA `0x32DB6F45`, PNG **3 261 bytes / `0x95458DD9`**.
   - Frameset: **2 368 bytes / `0x8CA04F76`**, 19 nodes, five boxes, three texts, nine glyphs, three commands, one batch; RGBA `0x17C860E5`, PNG **2 044 bytes / `0x3AD37954`**.
   - `001162_html401_profiles` содержит English README, три input profiles, C99/C++11/C++20/disabled tests, deterministic package/PNG/JSON manifests и 38 rejection documents плюс malformed UTF-8. Rebuild/reordered/CRLF outputs побайтово совпадают.

5. **Registry, offline solutions и документация.**
   - Registry cases `000334–000336` получили shared `SPEC_GOLDEN` links; generator возвращает zero changed files. Registry имеет 13 PASS и сохраняет `IMPLEMENTING` для непроверенных later profiles.
   - Committed solutions получили append-only GUID `5D–61`: **67 projects** для VS2013/VS2017 и **104 projects** для VS2019/VS2022/VS2026. VS2013 runner — **60 unique tests** per configuration.
   - Добавлены `docs/html-4.01.md` и `tools/html401_evidence.py`; обновлены root README, IDE documentation, HTML3.2 evidence и project rules. Все PNG визуально проверены после генерации.

### Проверка на текущем дереве

- VS2022 Debug и Release: **1 201/1 201** tests каждый, включая все три applications.
- WSL GCC 13.3 Debug и Clang 20.1 Debug: **1 200/1 200** каждый.
- Manifest validator: **1 162 cases**, 2 236 focused mappings, 2 205 baseline mappings, 5/5 solutions и 60 VS2013 tests. HTML4.01/HTML3.2 evidence regeneration возвращает zero changed files.
- WSL GCC 13.3 Release и Clang 20.1 Release: **1 200/1 200** каждый. GCC Release сначала выявил `-Werror=stringop-overflow` в `parse_color`; явный bound `index < 4` для short-form color устранил optimizer warning без изменения поведения, после чего повторная сборка и тесты прошли.
- GCC и Clang ASan+UBSan: **1 200/1 200** каждый, `detect_leaks=1` и `halt_on_error=1`.
- Committed native solutions: **5/5** успешно, включая VS2013 Debug/Release × Win32/x64 и VS2026 fallback. Повторные VS2019/2022/2026 после bound-fix также успешны.
- Итоговая матрица и manifests зелёные; `git diff --check`, отсутствие root `.obj`/executables и `athena.cpp` подтверждены. Этап 4.4 готов к публикации через `git acp`.
- В план добавлены **1.9 VS2013-compatible PMR string** и **1.10 Boost.JSON streaming**. Для string предусмотрены bounded SSO и explicit shared IDs без обязательной дедупликации. JSON адаптирует pinned Boost `926b8eda434bf76d0beb7ab2c49a9102cc60faf9` с BSL-1.0, caller stack scratch и запретом whole-document temporary/скрытого heap fallback. Следующий порядок: **1.9 → 1.10 → 4.5**.

## 2026-12-26 — Этап 4.3: HTML 3.2, tables и legacy presentation

### Реализовано

1. **HTML 3.2 profile и все 70 элементов.**
   - Добавлены `ATHENA_HTML32_ENABLED`, optional feature ID `35`, HTML profile `3` и exact W3C `-//W3C//DTD HTML 3.2//EN` declaration. Источник — W3C HTML 3.2 Recommendation 14-Jan-1997, SHA-256 `61e75644c6351f93fd5f8b0d4e92fbcd93686b8cdf5b3a5fe70a44155b9ff27d`.
   - Общий iterative builder поддерживает все 70 элементов pinned inventory: DTD attrs/content, APPLET/PARAM, AREA/MAP, STYLE/SCRIPT raw hidden content, legacy font/presentation и FORM без runtime reconstruction.
   - Реализованы Latin-1 и дополнительные entity names (`&nbsp;`, `&copy;`, `&iexcl;` и остальные), optional `TR`/`TH`/`TD`, plaintext EOF и iterative nested FORM ancestor validation. `NEXTID` и `&apos;` отклоняются.
   - Добавлены bounded attribute checks для pixel/percent lengths, positive spans до 255, 16 VGA colors/#RRGGBB, legacy font sizes, images, lists и FORM controls.

2. **Linear table grid и nested tables.**
   - Fixed 256-column occupancy размещает cells в preorder без рекурсии. Rowspan резервирует колонки для следующих rows; colspan охватывает только свободный contiguous range. Row/column/span и node indices — 16-bit.
   - Content/declared widths вычисляют column shares, pixel/percentage table width ограничивает итоговый available width. После final widths считаются wrapped lines, content/row heights, covered spacing и vertical alignment.
   - `TR`/`TH`/`TD` используют вычисленные geometry offsets; rowspan не сдвигает последующие cells к своему нижнему краю. `TH` центрирует glyph positions, `TD` по умолчанию left, `VALIGN` по умолчанию middle, `NOWRAP` разрешает overflow без line-break flags.
   - Bottom caption остаётся первым DOM child, но позиционируется относительно table bottom. Nested tables измеряются отдельно при preorder traversal и используют containing content width; sorted binary lookup не полагается на positional ranges другой таблицы.
   - Table/cell backgrounds формируют border/grid в обычных paint batches. Все geometry остаётся offline и превращается в существующие linear layout/paint records без новых serialized pointers.

3. **Legacy presentation и FORM inheritance.**
   - `BASEFONT` levels 1–7 и relative `FONT SIZE` используют bounded seven-step metric; `BIG`/`SMALL` меняют один шаг. Исправлена первоначальная ошибка трактовки абсолютного `size=3` как `+3`.
   - Body `BGCOLOR`/`TEXT`, `FONT COLOR`, image dimensions, `BR`, `HR`, raw STYLE/SCRIPT, hidden MAP/AREA/PARAM и APPLET fallback реализованы в basic visual profile. Цвета — `0xRRGGBBAA`.
   - `athena_html20_form_encode` принимает HTML2 и HTML3.2 без изменения C99 ABI. Fixture возвращает POST target `submit`, body `field=value&choice=Option&area=Text`, field count 3.
   - `ATHENA_LAYOUT_TEXT_CONTROL` validation допускает HTML2 feature 34 или HTML3.2 feature 35; другие profiles/flags отклоняются.

4. **70-element package и измеренные результаты.**
   - Package: **26 048 bytes**, FNV-1a `0xBBEA95F3`, 25 sections, 192 nodes, 69 boxes, 81 texts, 399 glyphs, 96 commands, 26 batches, one document/three sources и two sequential reads.
   - Outer table: x=64, y=0, width=512, height=100. First row — 508×18, header — x=68/width=504, centered first glyph x=299. Двухрядная cell — height=38, wide cell — width=504.
   - Bottom caption имеет width=508 и нижний край на table bottom. Nested fixed-width table — 40×20; nowrap text выходит за её границу без line-break glyphs.
   - Reference RGBA8 640×480 — FNV-1a `0x0B70365D`; PNG — 6 118 bytes, `0xE166DE5F`. Реальный PNG визуально проверен после генерации.
   - Созданы `001161_html32_tables`, `docs/html-3.2.md`, English README, `tools/html32_evidence.py`, C99/C++11/C++20/bake/disabled tests и deterministic JSON/manifest/PNG evidence.
   - Rebuild/reversed/CRLF packages побайтово совпадают. Rejection suite содержит 26 documents и malformed UTF-8: table structure, span past end, nested FORM, required attrs, bad values, wrong DTD/entity и другие ошибки не создают output.

5. **Registry и offline integration.**
   - Registry cases `000330–000332` связаны с исполняемым evidence без дублирующих папок; добавлены четыре focused mappings для table grid/spans/alignment/legacy presentation.
   - Committed solutions получили append-only GUID `8E–92`: **64 projects** для VS2013/VS2017 и **99 projects** для VS2019/VS2022/VS2026. VS2013 runner — **57 unique tests** per configuration.
   - При verification устранены HEAD singleton mismatch для STYLE/SCRIPT, optional plaintext EOF, attribute fallback к HTML2 validator, positional nested-table ranges, measure-before-presentation ordering и bottom-caption lifecycle.

### Фактическая проверка

| Проверка | Результат |
| --- | --- |
| VS2022 Debug / Release | **1 196/1 196** каждый |
| WSL GCC 13.3 Debug / Release | **1 195/1 195** каждый |
| WSL Clang 20.1 Debug / Release | **1 195/1 195** каждый |
| GCC / Clang ASan+UBSan | **1 195/1 195** каждый |
| Committed offline solutions | **5/5**: VS2013–VS2026 build и registered native tests успешны |
| VS2013 configurations | Debug/Release × Win32/x64, **57 executable** в каждой; C99/C++11/fixed binary parity успешна |
| VS2026 resolver | `vswhere` не перечислил существующую установку; direct committed build прошёл с **0 warnings**, затем fallback `18\Community\MSBuild\Current\Bin\MSBuild.exe` прошёл официальный runner со всеми tests |
| Applications | Conformance, stress и profiler smoke успешны; deterministic output сохранён |
| Manifests и registry | 1 161 cases, 2 236 focused mappings, 2 205 baseline mappings, 5/5 solutions, 57 VS2013 tests, feature generator 0 changed files |
| Evidence regeneration | 70-element package и RGBA/PNG byte-identical; HTML3.2 rejection suite 26/26 |

Следующий пункт — **4.4: HTML 4.01 Strict/Transitional/Frameset и quirks-related rules**. Hosted CI проверяется по cadence после 15 завершённых задач и обязательно перед release; текущий локальный gate завершён без известных failures.

## 2026-12-26 — Этап 4.2: HTML 2.0, FORM и document structure

### Реализовано

1. **RFC 1866 profile и линейный DOM.**
   - Добавлены `ATHENA_HTML20_ENABLED`, stable optional feature ID `34`, HTML profile `2` и offline normalization поддерживаемых old-style `HEAD`/`BODY`.
   - Общий iterative tokenizer используется после bounded normalization; preorder DOM не содержит serialized pointers и не требует runtime reconstruction.
   - Проверяются четыре точных IETF DOCTYPE: default, Level 1, Strict, Strict Level 1. Level 1 отклоняет FORM controls, Strict — `XMP`, `LISTING`, `PLAINTEXT`; HTML 3.0 и неизвестные declarations не принимаются по подстроке.
   - Реализованы Latin-1→UTF-8, historical entities, required attributes, content/EMPTY rules, optional `HTML`/`HEAD`/`BODY`/`P`/`LI`/`DT`/`DD`/`OPTION`, unique anchors, nested FORM/A restrictions и `ISMAP` ancestor validation.
   - Raw TITLE/TEXTAREA scanner и общий parser согласованы для whitespace перед `>`; comments принимают whitespace между `--` и `>`. Ancestor traversal останавливается на document root, включая radio groups вне FORM.

2. **C99 FORM initial-state encoding.**
   - Добавлены `athena_html20_form_request_t`, GET/POST method IDs и `athena_html20_form_encode` с caller-provided output и 16-bit field count.
   - Target выбирается ACTION→BASE→logical document path; GET добавляет query, POST возвращает отдельные target/body и `application/x-www-form-urlencoded`.
   - Поддержаны empty text/password, hidden, checked checkbox, default-first radio во всём FORM subtree, selected/first option, MULTIPLE и TEXTAREA. Unchecked choices, submit/reset и initial image-submit исключаются.
   - Кодирование сохраняет document order и empty values, заменяет spaces на `+`, использует uppercase `%HH`, CR LF как `%0D%0A`; output ограничен capacity и не создаёт allocations или network operations.
   - Основной RFC questionnaire имеет 7 fields и POST body `name=&gender=male&family=&other=&flavor=Peach+and+Orange%0D%0A&password=secret&nickname=`. Расширенный fallback — 6 fields и body `q=a+b%26c&token=H&enabled=yes&multi=a&multi=B%0D%0A&lines=one%0D%0Atwo`.

3. **Precomputed control layout и reference rendering.**
   - Добавлен `ATHENA_LAYOUT_TEXT_CONTROL`: run ссылается на INPUT/SELECT element и generated visible text ID, validation разрешает flag только при HTML2 profile и optional feature bit 34.
   - Password создаёт `*` glyphs; empty TEXT и radio VALUE не создают value run; hidden не создаёт box; submit/reset получают compact labels.
   - Radio layout повторяет FORM encoder: первый unchecked group member выбирается во всём subtree, последующий остаётся unchecked. Проверены цвета `0x202020FF` и `0xA0A0A0FF`.
   - SELECT сохраняет исходный text для encoding, но collapses presentation whitespace и не рисует trailing newline; TEXTAREA сохраняет `one\\ntwo` и создаёт два content runs с настоящим line advance.
   - HTML2 defaults используют RGBA8 `0xRRGGBBAA`: opaque black text, light-gray fields и grayscale choices. PNG визуально проверены после исправления alpha/channel order.

4. **Два deterministic packages и доказательства.**
   - Main package: **10 240 bytes**, FNV-1a `0xBE6355F4`, 23 sections, 65 nodes, 26 boxes, 33 texts, 132 glyphs, 45 commands, 21 batches. RGBA8 640×480 — `0x34870B45`; PNG — 3 688 bytes, `0xB5E63576`.
   - Expanded package: **3 776 bytes**, FNV-1a `0x11F8EDEC`, 23 sections, 30 nodes, 8 boxes, 5 texts, 22 glyphs, 10 commands, 8 batches. RGBA8 — `0xC8D915C5`; PNG — 2 275 bytes, `0x024A7384`.
   - Каждый package загружается одним header read и одним payload read. Rebuild/reordered/CRLF builds побайтово совпадают с goldens; 26 invalid documents и malformed UTF-8 отклоняются без output package.
   - Созданы `001160_html20_forms`, English README, `docs/html-2.0.md`, `tools/html20_evidence.py`, package/PNG/JSON evidence и C99/C++11/C++20/bake/disabled tests.
   - Registry cases `000326–000328` связаны с исполняемым evidence без дублирующих папок; добавлены четыре focused FORM/document mappings. Navigation и полный later-profile corpus не отмечены как завершённые.

5. **Offline integration и исправления verification.**
   - Committed solutions получили append-only GUID `89–93`: **61 projects** для VS2013/VS2017 и **94 projects** для VS2019/VS2022/VS2026; VS2013 runner — **54 unique tests** per configuration.
   - Устранены duplicate-anchor/document-root assertion, принятие HTML 3.0 по substring, missing HIDDEN NAME, raw-end whitespace mismatch и stale rejection output.
   - Исправлены RGBA8 defaults, nested radio rendering, empty TEXT/radio value rendering, SELECT/TEXTAREA whitespace и GCC `dangling-else` macro warning.
   - VS2013 обнаружил constant conditional в тестовом failure guard; test-only fix через `ATHENA_INVALID_ID16` прошёл полный committed-solutions rerun.

### Фактическая проверка

| Проверка | Результат |
| --- | --- |
| VS2022 Debug / Release | **1 191/1 191** каждый |
| WSL GCC 13.3 Debug / Release | **1 190/1 190** каждый |
| WSL Clang 20.1 Debug / Release | **1 190/1 190** каждый |
| GCC / Clang ASan+UBSan | **1 190/1 190** каждый |
| Committed offline solutions | **5/5**: VS2013–VS2026 build и registered native tests успешны |
| VS2013 configurations | Debug/Release × Win32/x64, **54 executable** в каждой; C99/C++11/fixed binary parity успешна |
| Applications | Conformance, stress и profiler smoke успешны; deterministic output сохранён |
| Manifests и registry | 1 160 cases, 2 232 focused mappings, 2 205 baseline mappings, 5/5 solutions, 54 VS2013 tests, feature generator 0 changed files |
| Evidence regeneration | Оба packages и оба RGBA/PNG outputs byte-identical; HTML2 rejection suite 26/26 |

Следующий пункт — **4.3: HTML 3.2, tables и legacy presentation behavior**. Hosted CI проверяется по cadence после 15 завершённых задач и обязательно перед release; текущий локальный gate завершён без известных failures.

## 2026-12-26 — Этап 2.9: runtime text compilation и from-memory input

### Реализовано

1. **C99 compiler session и независимые runtime switches.**
   - Добавлены `ATHENA_SOURCE_COMPILE_ENABLED`, stable feature ID `33` (`ATHENA_FEATURE_SOURCE_COMPILER`), versioned config/session, input/document/reference/dependency/output descriptors и statistics.
   - Реализованы `config_create`, `init`, `add_document`, `set_default`, `add_source`, `add_reference`, `add_dependency`, `finish`, `cancel` и `release`.
   - Source descriptors содержат logical UTF-8 path, byte array/size, kind, storage mode и external size. STL strings, exceptions, RTTI, globals и serialized pointers отсутствуют.
   - Compile-time source compiler требует baker/semantic/layout/paint/package loader; streamed mode дополнительно проверяет CPU semantic streaming. Physically disabled API возвращает `NOT_COMPILED`, включая все operations.
   - Runtime flags независимо управляют semantic/layout/paint, debug/runtime sources, ATCH streaming и upstream reallocation. Повторный `finish`, cancellation, malformed UTF-8, invalid profiles, invalid paths и OOM имеют явные statuses.

2. **Единый file/raw-memory pipeline и binary parity.**
   - `add_source` копирует входные bytes до возврата; caller может уничтожить исходные arrays до `finish`. HTML/CSS нормализуются к LF, binary resources не изменяются.
   - File input передаётся через тот же C99 descriptor после caller-controlled read; отдельного расходящегося text-render path нет.
   - Для `000047_source_to_pixel` runtime compiler создаёт ровно **3 008 bytes и 23 sections**, FNV-1a `0x564C3601`, полностью совпадающие с текущим offline baker и committed golden.
   - Matched package загружается двумя sequential reads; `athena_paint_open` использует готовые records без HTML/CSS parsing, DOM/layout/paint reconstruction или pointer fixups.
   - Reference renderer создаёт один draw call и RGBA FNV-1a `0x1840DDC5`, совпадающий с ранее проверенным Brave 159.1.101.67 fixture при 640×480/DPR 1.

3. **Canonical multi-document packages и shared sources.**
   - Logical paths нормализуются; absolute/drive/traversal/control/malformed paths отклоняются. Documents/sources/references/mappings/dependencies сортируются детерминированно.
   - Default document remapping выполняется после canonical sort, поэтому reversed input order не меняет `default_document_id` или output bytes.
   - Одна и та же CSS/resource может присоединяться к нескольким documents только при полном совпадении path/kind/mode/external size/bytes. Conflicting duplicates отклоняются.
   - CSS matching ограничен mappings конкретного document ID; shared HTML получает DOM root для каждого attached document.
   - Source path storage повторно используется для совпадающего document name. Document shared-style/resource flags вычисляются по фактическому source usage, а не по наличию любых resources в других documents.
   - Advanced fixture содержит два documents, два navigation edges, shared CSS/logo, external-baked RGBA4 и 16-byte external-runtime resource. Две independent sessions в прямом и обратном порядке дают идентичные package/sidecar bytes.

4. **Resource policies и external I/O.**
   - Поддержаны metadata, embedded, external-baked и external-runtime modes; output package/resources/chunks имеют отдельные caller-owned buffers/capacities.
   - External-baked resources получают deterministic `ATHR` sidecar с 16-byte header, absolute offsets и payload в canonical source order. Test sidecar содержит 20 bytes с RGBA4 payload.
   - External-runtime resources сохраняют declared size/path и читаются через `athena_resource_read` с checked offsets и short-read protection на caller I/O thread.
   - Debug/runtime-source flags больше не встраивают external resources: `source_is_embedded` учитывает сначала external mode. Metadata/embedded sources могут получать embedded/source-map/runtime-source records.
   - Empty optional sections не добавляются в directory; byte blobs получают canonical chunk descriptors и ABI alignment, включая 4-byte document mappings/resource lookup/paint batches.

5. **Chunked string pool и bounded streamed output.**
   - Внутренний pool использует `athena::chunked_vector<uint8_t>`: stable chunks, 16-bit string IDs и 32-bit serialized offsets; insertion-order bytes сохраняются для binary parity, lexical table сортируется отдельно.
   - `chunked_vector` получил 32-bit `size()` и bounded `resize()`: grow default-initializes values, shrink вызывает destructors, clear/release сохраняют ownership rules.
   - Исправлен общий `vector_operations::move_construct`: mutable source позволяет настоящий move вместо попытки copy move-only records. Для VS2013 добавлены явные move-only constructors/assignments для source records.
   - Internal layout/CSS lookup читает original contiguous string, поэтому переход serialized string через chunk boundary не влияет на поведение. Обычный package использует bounded flatten; streamed output читает pool напрямую по chunks без дополнительного плоского source buffer.
   - `EXTERNAL` sections не требуют main-package data pointer. ATCH содержит header и последовательные bounded chunks; main package сохраняет two-read contract, sidecar имеет отдельный I/O callback.
   - Test компилирует ровно **65 400 bytes текста** и aggregate pool свыше 65 535 bytes. Восемь range passes по 256-byte chunks возвращают каждый byte; stream session — **4 400 bytes**, **2 045 evictions**, zero leases after each pass. Эти цифры не выдаются за минимальный compile-arena размер.

6. **Memory lifecycle, errors и C++ interoperability.**
   - Caller arena используется без скрытых allocations; при `ATHENA_SOURCE_COMPILE_REALLOCATION` разрешены только явные upstream callbacks при включённом compile-time reallocation.
   - Advanced test подтверждает фактический upstream growth, balanced allocate/deallocate counts, independent sessions и byte-identical output.
   - `release` безопасен после failed init; finished/cancelled states отслеживаются per session. Output sizes инициализируются перед `finish`, повреждённое состояние не используется.
   - При `ATHENA_REALLOCATION_ENABLED=0` прежний `enable_growth` сохраняет `NOT_COMPILED`; отдельный `enable_bounded_growth` разрешает chunks только для `has_bounded_storage()` resources. Fixed C99/C++20 targets подтверждают ordinary parity и huge streaming без upstream allocations, а запрос runtime reallocation возвращает `NOT_COMPILED`.
   - Все selector/declaration interning failures проверяются и возвращаются наружу. C99, C++11 wrapper и C++20 consumer проходят один scenario; C++20 `char8_t` adapter проверен compile-time и runtime без STL strings.
   - Текущий grammar/layout subset и ограничения явно зафиксированы в `docs/from-memory.md`; полный HTML5/CSS3 conformance не объявляется.

7. **Tests, manifests и offline integration.**
   - Создан `001159_from_memory` с English README, C99, C++11, C++20, disabled и fixed targets. Existing chunked-vector test дополнен grow/shrink/destructor checks; fixed-vector test проверяет старый и новый bounded-growth contracts.
   - Добавлены `docs/from-memory.md`, updates для root README, binary format, shared strings, semantic streaming, `AGENTS.md`, `TASKS.md` и native docs.
   - `tests/manifest.txt` содержит 1 159 cases. Validator проверяет feature ID 33, six targets, exact parity golden, streamed assertions, 5/5 solutions и 51 unique VS2013 executable.
   - Offline solutions перегенерированы с append-only GUID `82–88`: **58 projects** для VS2013/VS2017 и **89 projects** для VS2019/VS2022/VS2026. Все paths относительные, outputs только под `build/`.

### Исправленные проблемы verification

- Устранены class-scope и chunk-header initializer errors в первоначальном builder, повторные method declarations и mismatched conditional sections.
- Локальные source vectors получили доступ к caller arena; local metadata records используют тот же bounded growth path.
- Канонические string-pool insertion order, attribute lexical sort и section alignment приведены к offline builder; optional empty sections устранили лишние 64 bytes directory/padding.
- Исправлены default-document remap, shared CSS scope, canonical dependency/reference ordering и external-baked offset assignment.
- Устранён capture copy semantics для move-only records и добавлена VS2013 совместимость; C99 declarations перенесены в начало блоков для v120.
- Проверены warnings-as-errors: enum/status conversions, 16-bit counters/indices, constructor declaration order и Release GCC maybe-uninitialized remap.
- Фоновые compiler jobs переведены на стабильный source snapshot, чтобы исключить чтение частично записанного header.

### Фактическая проверка

| Проверка | Результат |
| --- | --- |
| VS2022 Debug / Release | **1 186/1 186** каждый |
| WSL GCC 13.3 Debug / Release | **1 185/1 185** каждый |
| WSL Clang 20.1 Debug / Release | **1 185/1 185** каждый |
| GCC / Clang ASan+UBSan | **1 185/1 185** каждый |
| Committed offline solutions | **5/5**: VS2013–VS2026 build и registered native tests успешны |
| VS2013 configurations | Debug/Release × Win32/x64, **51 executable** в каждой; C99/C++11/fixed binary parity успешна |
| Applications | Conformance, stress и profiler smoke успешны; deterministic output сохранён |
| Manifests и registry | 1 159 cases, 2 228 mappings, 5/5 solutions, 51 VS2013 test, feature generator 0 changed files |

Следующий пункт — **4.2: HTML 2.0, forms и базовая document structure**. Hosted CI проверяется по cadence после 15 завершённых задач и обязательно перед release; текущий локальный gate завершён без известных failures.

## 2026-12-26 — Этап 1.8: bounded shared-string storage

### Восстановление последовательности

- Пункт 1.8 был добавлен в план позже первоначальных этапов и ошибочно оставался `pending` при переходе к 4.x. Он реализован и опубликован до 2.9 и дальнейших HTML profiles; пропуск зафиксирован как процессная ошибка.

### Реализовано

1. **Char arrays/views вместо STL strings.**
   - `std::string` и `path.string()` исключены из applications, tools и test C++ sources.
   - Добавлены bounded `apps/common/text.hpp` и `tests/support/path_test.h`: checked assign/append/trim/format, native file opening, path suffixes и bounded command construction.
   - Stress/profiler/conformance сохраняют CLI, native visual/registry views и exact rendered output. Одиннадцать CLI test targets переведены на общий helper; C++20 `char8_t` interop сохранён.
   - `tools/check_manifests.py` отклоняет `std::string`, `std::to_string`, `std::stoul` и `.string()` в apps/tools/tests.

2. **Executable shared-string case.**
   - Создан `001158_shared_strings` с English README, C99/C++11/C++20 consumers и C++20 bake/evidence runner.
   - `LGKDIUXG` и `GMIIZGAK` имеют одинаковый FNV-1a `0x1B75C11C`, но разные DOM/interned IDs; lookup использует full-byte comparison и case-sensitive identity.
   - Два `shared` text nodes используют один stable string ID. Linear stack search и binary interned-table lookup возвращают одинаковые IDs.
   - Package: 1 408 bytes, 16 sections, FNV-1a `0xBC35FB0C`; repeated/reordered builds byte-identical, две sequential reads.

3. **Huge streamed strings и bounded writer.**
   - C++20 runner создаёт 65 400-byte text node и external sidecar с 256-byte chunks.
   - `semantic_chunk_output` переведён с одного 16-bit contiguous vector на `athena::chunked_vector<uint8_t>` и 32-bit payload size. Header и chunks записываются одним output stream; internal 16-byte header placeholder не дублируется.
   - Sidecar может превышать 65 535 bytes после padding/header без изменения `ATCH`/directory ABI. Прежний `000036/000037` stream golden остаётся byte-identical.
   - Исправлен reader guard для empty sections: `next_offsets` инициализируется при регистрации каждой секции, поэтому documents без attributes/classes не отклоняются.

4. **Leases, repeated access и memory ceiling.**
   - Восемь ranges по 65 400 bytes проверяют каждый byte, lease busy path, `first_record` offsets и generation-safe eviction.
   - Default stream session: 4 400 bytes, four slots; 2 045 evictions, zero leased chunks after each pass и отсутствие роста с размером строки.
   - Linear stack lookup и binary lookup измерены на 32 768 queries каждый. Один VS2022 x64 Debug run: 9 679 µs и 5 746 µs соответственно; результаты не используются как machine-independent performance threshold.

5. **Документация и offline integration.**
   - Добавлены `docs/shared-strings.md` и case evidence `shared-v1.json`/`manifest.txt`; `docs/semantic-streaming.md` описывает chunked writer и empty-section validation.
   - Root README, `AGENTS.md`, `TASKS.md`, `ide/vs/README.md`, `docs/feature-registry.md` обновлены до 1 158 cases и 1 180 VS2022 tests.
   - Offline solutions содержат 53 projects для VS2013/VS2017 и 82 projects для VS2019/2022/2026; VS2013 runner вызывает 47 executables per configuration.

### Фактическая проверка

| Проверка | Результат |
| --- | --- |
| VS2022 Debug / Release | **1 180/1 180** каждый |
| VS2026 / VS2019 committed solutions | Build и registered native tests успешны |
| VS2017 committed solution | Build и 47 core executables успешны |
| VS2013 committed solution | Debug/Release × Win32/x64, 47 executables per configuration успешны |
| WSL GCC 13.3 Debug / Release | **1 179/1 179** каждый |
| WSL Clang 20.1 Debug / Release | **1 179/1 179** каждый |
| GCC / Clang ASan+UBSan | **1 179/1 179** каждый |
| Applications | Stress, profiler и conformance smoke успешны, прежний output сохранён |
| Manifests | 1 158 cases, 2 228 mappings, 5/5 solutions, shared evidence и прежние goldens PASS |

Следующий пункт по восстановленной последовательности — **2.9: runtime text compilation и from-memory input**. Hosted CI проверяется по cadence после 15 завершённых задач и перед release.

## 2026-12-26 — Этап 4.1: HTML 1.0 draft

### Реализовано

1. **Versioned offline HTML 1.0 profile.**
   - Добавлены `ATHENA_HTML10_ENABLED`, HTML profile `1` и stable optional feature ID `32` (`ATHENA_FEATURE_HTML_1_0`).
   - Offline baker выбирает профиль через `html-profile html1.0` или `--html-profile html1.0`.
   - Optional marker позволяет consumer без offline parser открывать уже вычисленные semantic/layout/paint sections; текстовый HTML 1.0 bake требует compile-time feature.
   - Существующие binary records, feature IDs и goldens не изменены.

2. **Все 44 элемента pinned inventory.**
   - Источник: `draft-ietf-iiir-html-01`, June 1993, document version 1.2; SHA-256 исходника `77e9ffd0d0433da9e4f7c525c6ed7f204ad804d877063e3c8eceaca09d1c8908`.
   - Реализованы compact lookup для 44 element names, их DTD attributes, content models, raw text и historical EMPTY declarations.
   - Поддерживаются document/metadata, hypertext, character highlighting, headings, lists, `PRE`, `XMP`, `LISTING` и `PLAINTEXT`.
   - `P`, `DT`, `DD`, `LI`, `PLAINTEXT`, `ISINDEX`, `NEXTID`, `LINK`, `BASE` и `IMG` сохраняют historical EMPTY semantics; современные HTML5 implied end tags не подменяют этот профиль.

3. **Tokenizer, content validation и linear DOM.**
   - Tag/attribute names ASCII case-insensitive; значения атрибутов остаются case-sensitive.
   - Old-style input получает настоящий implied `HTML` element в preorder DOM, включая корректные parent/sibling/subtree ranges и optional unclosed root at EOF.
   - `HEAD` проверяет допустимые children и уникальность singleton metadata; проверяются inline-only content, anchors, headings, `DL`, list variants, quotations, `ADDRESS` и `PRE`.
   - `NEXTID N` требует NAME, `A NAME` — NMTOKEN и document-wide uniqueness, `PRE WIDTH` — NUMBER. Duplicate/unknown attributes и required nonempty groups отклоняются.
   - SGML comments принимают whitespace между closing `--` и `>`.
   - `TITLE` раскрывает character references; `XMP`, `LISTING` и `PLAINTEXT` сохраняют `&lt;` буквально как CDATA/raw bytes.

4. **Encoding и historical text layout.**
   - ASCII/ISO Latin-1 source bytes через bounded scratch декодируются в UTF-8; null source проверяется до decode.
   - Поддержаны 65 named entity mappings из DTD tables, `&quot;`, decimal/hex references через 255. Undeclared entities, `&apos;`, zero, out-of-range values и embedded NUL отклоняются.
   - Ordinary text сохраняет repeated ASCII spaces. Preformatted text учитывает boundary newlines, nested inline ancestors и 8-column tab stops.
   - `PLAINTEXT` остаётся raw text через EOF; его DOM relation учитывается при layout без добавления children в EMPTY marker.
   - Historical defaults разделены на hidden metadata, inline и block boxes; `P` имеет отдельные margins внутри и вне `PRE`.

5. **Image resources, navigation и precomputed rendering.**
   - `IMG SRC` разрешается offline в declared resource; missing resource отклоняется, omitted optional `SRC` допускается.
   - RGBA4 и bounded 1×1 24-bit BMP получают intrinsic 1×1 geometry. Test проверяет source bytes, HTML→image `uses|prefetch` dependency, image command и exact alpha-blended pixel.
   - `BASE`/`LINK`/`A` attributes сохраняются. Два HTML documents используют shared CSS и explicit baked navigation records; C99 tests проверяют roots, source mappings, forward edge и отсутствие reverse edge.
   - Semantic/layout/glyph/paint/batch/resource sections формируются offline. Loading выполняет header+payload reads; runtime DOM/layout/batch rebuilding и pointer fixups отсутствуют.

6. **Executable evidence и feature registry.**
   - Создан case `001157_html10_draft` с English README, inputs, `html10_smoke.c`, C++11/C++20 consumers и C++20 bake suite.
   - C99 test итеративно проверяет все DOM preorder/sibling/subtree relations, 44 element display groups, attributes, EMPTY nodes, exact text, glyphs и actual image pixel.
   - Проверены 22 rejected documents: 19 matrix cases, missing `NEXTID N`, empty heading и embedded NUL. Отдельные valid fixtures покрывают Latin-1, old-style documents, optional `SRC`, navigation и repeated/reordered/CRLF deterministic baking.
   - Финальный package: **17 024 bytes**, 25 sections, 121 DOM nodes, 45 boxes, 43 text runs, 297 glyphs, 49 commands, 12 batches, FNV-1a `0xC8117CFE`.
   - Reference RGBA8: 640×480, stride 2560, FNV-1a `0x564B5E3A`; PNG 4 153 bytes, FNV-1a `0x638DB172`; zero pixel tolerance.
   - `tools/html10_evidence.py` детерминированно создаёт manifest/JSON/PNG. `tools/check_manifests.py` проверяет exact source revision, binary sections/counts/hashes, decoded pixels, inputs, evidence links и прежние goldens.
   - Behavior cases `000322–000325` получили evidence-backed PASS. 44 HTML 1.0 element coverage mappings связаны с shared spec golden; later HTML profiles не помечаются завершёнными.
   - Добавлен optional `evidence_case` в schema1. Python validator и bounded C99 runner без heap/recursive paths проверяют sibling evidence links; прежний required mask совместим.
   - Registry: 1 094 cases, 2 205 baseline mappings, 4 behavior PASS with evidence, 25 N/A; всего 1 157 numbered cases и 2 228 coverage mappings.

7. **Документация и offline solutions.**
   - Добавлены `docs/html-1.0.md` и подробный English README с revision, inputs, expected behavior, limits, commands и pass criteria.
   - Root README, `AGENTS.md`, `TASKS.md`, `tests/standards/README` contract и `ide/vs/README.md` актуализированы.
   - Committed solutions перегенерированы: VS2013/VS2017 — 51 project, VS2019/2022/2026 — 79 projects; все source paths относительные, artifacts только под `build/`.
   - Добавлены native C99/C++11/C++20/bake runners; VS2013 runner проверяет 45 unique executables в каждой из четырёх configurations.

### Исправленные проблемы verification

- Initial synthetic document box заменён настоящим implied `HTML` element, поскольку serialized layout требует element root и полные preorder ranges.
- Добавлены actual image resource resolution и intrinsic sizing вместо attribute-only coverage.
- CDATA/PLAINTEXT entity expansion исправлен на literal raw storage; Latin-1 null source проверяется до scratch decode.
- Bounded test package capacity увеличена до 32 KiB после явного boundary failure на 16 384 bytes; overflow rejection сохранён.
- Для VS2013 test macros переведены с `do/while(0)` на project-compatible `if/else`; dangling-else в image assertion получил explicit braces.
- Для GCC/Clang добавлены explicit `<cstring>`, enum/status casts и warnings-as-errors fixes без изменения ABI.
- Offline runner gate дополнительно проверяет success marker, чтобы partial MSBuild output не считался успешным. Пути запуска через переменные используют forward slashes для Git Bash/CMD interop.

### Фактическая проверка

| Проверка | Результат |
| --- | --- |
| VS2022 CMake Debug | **1 177/1 177** |
| VS2022 CMake Release | **1 177/1 177** |
| VS2022 committed offline solution | Build и все registered native tests успешны |
| VS2026 committed offline solution | Build и все registered native tests успешны |
| VS2019 committed offline solution | Build и все registered native tests успешны |
| VS2017 committed offline solution | Build и 45 core executables успешны |
| VS2013 committed offline solution | Debug/Release × Win32/x64, 45 executables per configuration успешны |
| WSL GCC 13.3 Debug / Release | **1 176/1 176** каждый |
| WSL Clang 20.1 Debug / Release | **1 176/1 176** каждый |
| GCC ASan+UBSan, leak detection | **1 176/1 176** |
| Clang ASan+UBSan, leak detection | **1 176/1 176** |
| `athena_conformance --smoke` | 1 157 cases, README validation, real Win32 visual/registry views и held-key repeat успешны |
| `athena_stress --smoke` | simulation/render/task modes имеют одинаковый checksum/operations/frames |
| `athena_profiler --smoke` | synthetic history и integrated overlay успешны |
| `tools/check_manifests.py` | 1 157 cases, 2 228 mappings, 5/5 solutions, previous goldens и HTML 1.0 evidence PASS |
| `tools/embed_d3d_shaders.py --require-fxc` | VS 916 bytes, PS 1 268 bytes; source/arrays совпадают |

Следующий profile по `TASKS.md` — этап 4.2, HTML 2.0. Hosted CI проверяется по установленному cadence после 15 завершённых задач и обязательно перед release; новый hosted run в этом пункте не заявляется.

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


## 2026-12-19 — Этап 0.5: три C++20 smoke-приложения

### Реализовано

1. **`athena_conformance`.**
   - Читает `tests/manifest.txt` без hardcoded absolute source paths.
   - Проверяет record shape, six-digit IDs, duplicate IDs/targets и обязательные README sections.
   - Поддерживает `--root`, `--list`, `--case`, `--smoke`, `--help` и ошибки аргументов.
   - Реализована циклическая Left/Right navigation и held-key repeat: delay 350 ms, interval 90 ms, обработка нескольких elapsed intervals одним update.
   - Добавлен case `000005_conformance_smoke` с README.

2. **`athena_stress`.**
   - Render-thread single-thread baseline.
   - Simulation/render режим с двумя реальными threads, bounded four-packet SPSC queue и acquire/release synchronization.
   - Task-system режим с двумя worker threads, atomic task distribution и unique output slots.
   - Numeric arguments обрабатываются без exception-based parsing; tasks ограничены размером fixed packet.
   - Все modes сравниваются по checksum/operations/frames.
   - Добавлен case `000006_stress_smoke` с README.

3. **`athena_profiler`.**
   - Bounded 64-sample profiling history с ring storage.
   - Average FPS, GPU percentile, heavy-document nodes/attributes/declarations/selectors, draw calls и batches.
   - Integrated CPU/GPU overlay в output того же приложения: GPU MainUI bar и CPU DOM/Style/Layout/Paint bars.
   - Synthetic samples явно помечены `FPS/CPU/GPU(simulated)`, поэтому smoke data не выдаётся за hardware measurement.
   - Добавлен case `000007_profiler_smoke` с README.

4. **CMake.**
   - Добавлен `ATHENA_BUILD_APPLICATIONS`.
   - Applications-only и tests-only configurations независимы.
   - C++20 applications создаются только на поддерживающих toolchain.
   - MSVC C++20 targets используют `/utf-8`.
   - `Threads::Threads` подключается только stress application, не core.
   - Добавлены три новых CTest entries.

### Исправленное в ходе проверки

- В navigation smoke были исправлены ожидания количества repeat steps: после repeat в 1350 ms следующий interval наступает в 1440 ms, поэтому к 1530 ms выполняются два repeat steps. Реализация соответствует заданному contract.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 2 core executables | 2/2 успешны |
| VS2017 | 2 core tests | 2/2 успешны |
| VS2019 | 4 core + 3 application tests | 7/7 успешны |
| VS2022 | 4 core + 3 application tests | 7/7 успешны |
| VS2026 | 4 core + 3 application tests | 7/7 успешны |
| WSL GCC | 4 core + 3 application tests | 7/7 успешны |
| WSL Clang | 4 core + 3 application tests | 7/7 успешны |

Итого: **39/39 успешных invocations**.

Дополнительно:

- Applications-only VS2022 configuration собрана; все три приложения запущены напрямую.
- Tests-only WSL configuration собрана; 4/4 tests успешны.
- `athena_conformance --list` и `--case 000005` выдали ожидаемые семь records и выбранный case.
- Stress checksum во всех modes: `2207944547019`, operations `1024`, frames `16`.
- VS2022 stress повторён 20 раз подряд успешно; WSL GCC stress повторён 20 раз подряд успешно.
- Profiler output вручную проверен: synthetic labels, heavy-document counters и CPU/GPU bars присутствуют.

### Связанные задачи

- Завершён `TASKS.md` 0.5.
- Следующий пункт: 0.6, offline Visual Studio generators.


## 2026-12-19 — Этап 0.6: offline Visual Studio generators

### Реализовано

1. **VS2013 native generator.**
   - `ide/vs/vs13/generate.ps1` создаёт `athena.sln` и три v120 projects без downloads и без зависимости от CMake VS2013 generator.
   - `athena_implementation_cpp11` — static library; C99 и C++11 consumers имеют project references.
   - Source/include paths относительные и вычисляются от output directory.
   - Поддержаны Debug/Release и Win32/x64, warnings-as-errors, disabled exceptions/RTTI и отдельные object/output directories.
   - `verify.bat` использует `VS120COMNTOOLS` или `ATHENA_VS13_ROOT`, вызывает `vcvarsall.bat`, собирает все четыре конфигурации и запускает оба executable в каждой.

2. **VS2017–VS2026 generators.**
   - Добавлены versioned `generate.bat` и `verify.bat` для CMake generators Visual Studio 15/16/17/18.
   - Default outputs: `build/ide/vs17`, `vs19`, `vs22`, `vs26`.
   - Индивидуальный output можно передать первым аргументом.
   - Verify выполняет generate, Debug x64 build и все применимые CTest.

3. **Общий workflow.**
   - `ide/vs/generate_all.bat` создаёт все solutions в отдельных output directories.
   - `ide/vs/verify_all.bat` последовательно проверяет все toolchains и останавливается при первой ошибке.
   - `ide/vs/README.md` содержит mapping папок к реальным CMake generators, requirements, commands и VS2013 root override.
   - Добавлен numbered case `000008_offline_vs_generators` с README и manifest entry.

### Исправленные в ходе проверки

- Исправлен solution project configuration format VS2013 (`GUID.Configuration.ActiveCfg = ...`), найденный ошибкой MSB5007.
- Исправлено quoting `Condition` в generated project XML, найденное ошибкой MSB4025.
- Общие wrappers используют отдельные default outputs и не перенаправляют один custom output во все IDEs.
- README conformance case обновлён до восьми manifest cases.

### Фактическая проверка

- `generate_all.bat`: все пять solution configurations созданы успешно.
- VS2013: `Debug/Release × Win32/x64`, оба applications успешны в каждой конфигурации — 8/8 invocations.
- VS2017: 2/2 CTest успешны.
- VS2019: 7/7 CTest успешны.
- VS2022: 7/7 CTest успешны.
- VS2026: 7/7 CTest успешны.
- `verify_all.bat` завершился `All Visual Studio generators and tests passed`.

### Связанные задачи

- Завершён `TASKS.md` 0.6.
- Следующий пункт: 0.7, CI/CD и manifest validation.


### Дополнительная WSL verification

После изменения generator scripts повторно пройдены WSL GCC 7/7 и WSL Clang 7/7 tests. Общий результат данного среза: **45/45 successful invocations** на Windows и WSL.


## 2026-12-19 — Этап 0.7: CI/CD и manifest validation

### Реализовано

1. **Dependency-free manifest validator.**
   - `tools/check_manifests.py` использует только Python standard library.
   - Проверяет record fields, test IDs/targets, directory registration, README titles/sections, standards statuses и immutable commit hashes.
   - Содержит ожидаемый список всех 36 Level 3 directories и сообщает о пропущенных modules.
   - Добавлен numbered case `000009_ci_manifest_validation`.

2. **Hosted CI (`.github/workflows/ci.yml`).**
   - Push, pull request и manual dispatch.
   - Отдельный manifests job с Python validation и `git diff --check`.
   - Debug/Release matrix: MSVC Windows, GCC Linux, Clang Linux и AppleClang macOS.
   - Для каждого entry выполняются configure, build, CTest и отдельная applications-only configuration/build.
   - Используются только preinstalled compiler/CMake/Python tools и repository code.

3. **Legacy Windows workflow (`.github/workflows/legacy-windows.yml`).**
   - Manual dispatch на self-hosted runner с labels `windows`, `athena-toolchain`.
   - Отдельные jobs для VS2013, VS2017, VS2019, VS2022 и VS2026 через проверенные offline generators.
   - Отдельный WSL GCC/Clang job с преобразованием GitHub Windows workspace через `wslpath`.
   - Workflow не запускается автоматически при отсутствии legacy runner и не оставляет обычные CI runs ожидающими назначения.

### Локальная проверка

- Validator: `9 cases, 11 HTML, 66 CSS, 12 RML records`, Level 3 coverage `36/36`.
- Оба YAML workflows распарсены PyYAML; jobs обнаружены корректно.
- VS2022 Release: 7/7 tests успешны.
- WSL GCC Release: 7/7 tests успешны.
- WSL Clang Release: 7/7 tests успешны.
- VS2013 Release и все остальные Debug configurations проверены на предыдущем generator slice.

### Текущий статус

- `TASKS.md` 0.7 остаётся `in progress` до подтверждения фактического hosted GitHub Actions run.
- После успешного hosted run результат будет добавлен отдельной записью, а статус изменён на `done`.


## 2026-12-19 — Этап 0.7: публикация CI и ограничение hosted verification

- Commit `90ef245` (`STAGE0: add CI and manifest validation`) отправлен в `origin/main`.
- Запрос публичного GitHub Actions API `repos/wh1t3lord/athena/actions/runs` вернул HTTP 404, поэтому фактический hosted run через доступную мне неаутентифицированную API connection не подтверждён.
- YAML structure, manifest validator, локальные Debug/Release builds и applications/tests успешно проверены. Пункт 0.7 отмечен `done` как реализованная и локально проверенная CI configuration; статус конкретного hosted run здесь не объявляется успешным.
- Root `README.md` полностью обновлён: актуальные integration examples, C++20 `char8_t`, build/test commands, offline generators, applications, manifests и CI.
- Начат финальный acceptance пункт 0.8.


## 2026-12-19 — Этап 0.6 follow-up: committed native solutions и CI matrix review

### Реализовано

1. **Единый native generator для всех Visual Studio versions.**
   - `ide/vs/common/Generate-NativeSolution.ps1` поддерживает v120/v141/v142/v143/v145 и соответствующие ToolsVersion/IDE metadata.
   - VS2013/2017 solutions содержат C++11 static library и два consumers.
   - VS2019/2022/2026 solutions дополнительно содержат C++20 implementation, mixed-link и implementation-as-C++20 targets и все три applications.
   - C++20 projects получают `stdcpp20` и `/utf-8`; exceptions/RTTI отключены, warnings являются errors.
   - `Invoke-NativeVerify.ps1` находит подходящий MSBuild через `vswhere`, выполняет Rebuild и запускает applications.

2. **Готовые solutions в репозитории.**
   - Добавлены `ide/vs/vs13/athena.sln`, `vs17/athena.sln`, `vs19/athena.sln`, `vs22/athena.sln`, `vs26/athena.sln` и все связанные `.vcxproj`.
   - Всего: 5 solutions и 33 projects.
   - Source/include paths относительные; object/output directories направлены в `build/ide/<version>`.
   - `generate_committed.bat` обновляет committed projects; `generate_all.bat` создаёт build-tree variants.
   - Validator теперь проверяет наличие solutions, counts projects, toolsets, отсутствие absolute repository paths и output paths.

3. **README и документация.**
   - Root `README.md` оформлен заново: CI/status badges, краткий status, integration examples, solutions table, applications, manifests, CI matrix и repository map.
   - `ide/vs/README.md` обновлён для committed solutions и единого native generator.
   - Cases `000008` и `000009` отражают committed solution verification.

4. **CI matrix review.**
   - Публичный run `50510457594` завершился успешно, но jobs API показал только manifests и AppleClang Debug/Release.
   - Matrix исправлена на восемь явных OS/compiler/configuration entries: MSVC, GCC, Clang и AppleClang × Debug/Release.
   - Для нового run требуется подтвердить manifests + все восемь build jobs отдельно через API.

### Фактическая проверка

- Каждый committed solution был открыт и пересобран через MSBuild; applications успешно запущены.
- `generate_committed.bat` успешно обновил все пять solutions.
- `verify_all.bat`: VS2013 8/8, VS2017 2/2, VS2019 7/7, VS2022 7/7, VS2026 7/7.
- WSL GCC 7/7 и WSL Clang 7/7 успешны.
- Итого локально: **45/45 successful invocations**.
- Manifest validator: 9 cases, 36/36 Level 3 modules, 5/5 committed solutions.
- Оба YAML workflows успешно распарсены.

### Статус

- Локальный acceptance завершён.
- `TASKS.md` 0.8 остаётся `in progress` только до проверки полного hosted matrix после push исправления.


## 2026-12-19 — CI hosted MSVC generator fix

- Run `50512748479` подтвердил создание всех девяти jobs, однако MSVC Debug/Release завершились на Configure.
- Для устранения зависимости от VS generator на меняющемся `windows-latest` image MSVC jobs переведены на `NMake Makefiles` через `ilammy/msvc-dev-cmd` с `arch: x64`.
- Action закреплён по commit `0b201ec74fa43914dc39ae48a89fd1d8cb592756` (`v1`).
- Локальная идентичная NMake configuration собрана через VS2022 `vcvars64.bat`: все 7/7 tests успешны, включая три applications.
- YAML после изменения успешно распарсен.


## 2026-12-19 — Этап 0.8: финальный acceptance

### Hosted CI подтверждён

- Run: https://github.com/wh1t3lord/athena/actions/runs/50513699112
- Commit: `e17eefe` (`STAGE0: use NMake for hosted MSVC builds`).
- Общий статус: `completed / success`.
- `manifests`: success.
- `MSVC / Debug`: success.
- `MSVC / Release`: success.
- `GCC / Debug`: success.
- `GCC / Release`: success.
- `Clang / Debug`: success.
- `Clang / Release`: success.
- `AppleClang / Debug`: success.
- `AppleClang / Release`: success.

Итого hosted: **9/9 successful jobs**. Каждая build job выполнила configure, build, CTest и applications-only build.

### Локальный acceptance

- Все пять committed native solutions пересобраны и applications запущены.
- Локальная матрица native generators и WSL: **45/45 successful invocations**.
- Manifest validator: 9 cases, 36/36 Level 3 modules, 5/5 committed solutions.
- YAML workflows распарсены успешно.
- Root `README.md` оформлен с CI badges, integration examples, solutions table, applications, manifests и build instructions.
- `TASKS.md` 0.1–0.8 отмечены `done`.

Этап 0 завершён. Следующий этап: 1 — memory resources и containers.


## 2026-12-19 — Этап 0.9: интернационализация документации

### Реализовано

1. **Вся пользовательская документация переведена на English:**
   - root `README.md` с сохранением badges, integration examples, build commands, solutions table, applications, CI и repository map;
   - `ide/vs/README.md`;
   - `tests/standards/README.md`;
   - все девять `tests/cases/NNNNNN_slug/README.md`.

2. **Языковая политика.**
   - `AGENTS.md` остаётся на Russian и теперь явно требует English для `README.md` и всей остальной документации.
   - `TASKS.md` и `HISTORY.md` также сохранены на Russian по требованию пользователя.
   - Документы сохраняют нормативные English terms для HTML/CSS/API/rendering.

3. **Validators.**
   - Обязательные README sections заменены на `What is tested`, `Expected behavior`, `Pass criteria`, `Run`.
   - Изменения внесены одновременно в `tools/check_manifests.py` и `apps/conformance/main.cpp`.
   - Manifest validator дополнительно подтвердил 9 cases, 36/36 Level 3 modules и 5/5 committed solutions.

### Фактическая проверка

- Поиск Cyrillic в Markdown: остались только разрешённые `AGENTS.md`, `TASKS.md`, `HISTORY.md`.
- В `apps/` русские строки отсутствуют.
- `athena_conformance --smoke`: 9 cases успешно проверены.
- Native Visual Studio и WSL matrix: **45/45 successful invocations**.
- `verify_all.bat` завершился `All Visual Studio generators and tests passed`.

### Связанные задачи

- Завершён `TASKS.md` 0.9.


### Hosted verification после интернационализации

- Commit документации: `a144706`.
- GitHub Actions run: https://github.com/wh1t3lord/athena/actions/runs/50515191303
- Общий статус: `completed / success`.
- Все 9/9 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release.
- Валидаторы английских README sections прошли на всех hosted platforms.


## 2026-12-19 — Этап 1.1: memory resources и allocation statistics

### Реализовано

1. **Общий resource contract (`athena.h`, SECTIONS 13–14).**
   - `memory_resource` с allocate/deallocate/is_equal без exceptions и mutable global state.
   - `allocation_stats` в каждом resource: allocations, deallocations, failures, used_bytes и peak_bytes.
   - Alignment helpers проверяют power-of-two и overflow при выравнивании адресов.

2. **Fixed и temporary buffers.**
   - Non-owning storage с monotonic allocation и явным reset.
   - Constructor учитывает alignment начального buffer и уменьшает доступную ёмкость.
   - OOM возвращает null и увеличивает failure counter; reset сохраняет high-water mark.
   - `temporary_buffer_resource` использует тот же non-owning contract.

3. **Monotonic buffer с optional upstream growth.**
   - Начальный non-owning chunk и максимум восемь chunks на resource.
   - Рост доступен только при `ATHENA_REALLOCATION_ENABLED=1` и явно включённом runtime growth.
   - Новые chunks выделяются через upstream resource с увеличением ёмкости и alignment checks.
   - При выключенном macro возвращается `ATHENA_STATUS_NOT_COMPILED`.
   - Reset и destructor освобождают только owned chunks и восстанавливают initial chunk.
   - Ресурс non-copyable, поэтому owned chunks не освобождаются дважды.

4. **Pool resource.**
   - До 64 fixed-size blocks с выравниванием.
   - Free indices и allocation bitmap хранятся в static arrays; linked list не используется.
   - Pool возвращает null при exhaustion, поддерживает valid deallocation/reuse и reset.
   - Invalid/double deallocation получает debug assertion.

5. **Callback и system allocators.**
   - Пользовательские allocate/deallocate callbacks с `user_data`.
   - System allocation через `_aligned_malloc` на MSVC и `posix_memalign` на POSIX.
   - Статистика callback/system allocations отслеживается независимо.

6. **MSVC v120 compatibility.**
   - `ATHENA_ALIGNAS` использует `__declspec(align)` для VS2013 и `alignas` для остальных compilers.
   - Ранее добавленный `ATHENA_NOEXCEPT` сохраняет compatibility `throw()` для v120.

7. **Tests и native projects.**
   - Case `000010_fixed_memory_resources`: fixed/temporary/pool/callback/system resources, alignment, OOM, high-water, reuse и disabled growth.
   - Case `000011_monotonic_memory_growth`: runtime growth, new chunks, peak usage, reset и upstream release counting.
   - `tests/support/implementation_realloc_cpp11.cpp` предоставляет отдельную realloc implementation.
   - Native solutions расширены до 6 projects на VS2013/2017 и 12 projects на VS2019/2022/2026.

### Исправленные в ходе проверки

- В callback test добавлено полное `athena::memory_resource` qualification.
- Realloc feature macro явно задан в consumer test для согласованной конфигурации implementation и consumer.
- `alignas` заменён на кросс-toolchain `ATHENA_ALIGNAS` после ошибки VS2013.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 4 executables | 16/16 успешны |
| VS2017 | 4 core executables | 4/4 успешны |
| VS2019 | 9 core/application executables | 9/9 успешны |
| VS2022 | 9 core/application executables | 9/9 успешны |
| VS2026 | 9 core/application executables | 9/9 успешны |
| WSL GCC | 9 CTest cases | 9/9 успешны |
| WSL Clang | 9 CTest cases | 9/9 успешны |

Итого: **65/65 successful invocations**. Manifest validator: 11 cases, 36/36 Level 3 modules, 5/5 committed solutions.

### Связанные задачи

- Завершён `TASKS.md` 1.1.
- Следующий пункт: 1.2, PMR-like vector и growth policies.


## 2026-12-19 — Этап 1.1 hosted verification

- GitHub Actions run `50517873851` завершился `completed / success`.
- Все 9/9 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release.
- Memory resources и tests прошли на всех hosted platforms.

## 2026-12-19 — Этап 1.2: PMR-like vector и generation-safe handles

### Реализовано

1. **Move-only `athena::vector<T>` (SECTIONS 15–16).**
   - 16-bit size/capacity с ограничением 65535 элементов.
   - External non-owned storage и resource-backed owned storage.
   - Runtime `enable_growth` отдельно от compile-time `ATHENA_REALLOCATION_ENABLED`.
   - Move constructor/assignment и swap переносят ownership, resource и generation metadata.
   - `release` освобождает только owned memory и не трогает external buffers.

2. **Growth и allocation behavior.**
   - Первая ёмкость 4 элемента, далее удвоение до 65535.
   - `reserve` перемещает elements через placement move и освобождает старую owned memory.
   - External-to-owned transition сохраняет исходный external buffer.
   - `resize`, `clear`, `pop_back`, `push_back`, `emplace_back` возвращают status без exceptions.
   - `reallocation_count` предоставляет counter для последующей diagnostics.

3. **Generation-safe handles.**
   - Optional parallel `uint16_t` generation array включается через `ATHENA_VECTOR_GENERATIONS_ENABLED` и runtime `enable_generations`.
   - Каждый элемент получает уникальное generation value; zero reserved as invalid.
   - Handles сохраняются при reallocation и swap.
   - Удаление элемента invalidates только его handle; остальные handles остаются valid.
   - `clear` invalidates все handles; следующие insertions получают новые generations.
   - При выключенном macro возвращается `ATHENA_STATUS_NOT_COMPILED`.
   - Пустой vector может включить generations заранее без pointer allocation.

4. **Lifetime и optimization.**
   - Scalar types перемещаются через `std::true_type` overload с `memcpy`; non-scalar types — через placement constructors.
   - Non-trivial destructors вызываются ровно один раз на element.
   - `end()` избегает pointer arithmetic на null для пустого vector.
   - `ATHENA_ALIGNOF` добавлен для MSVC v120 (`__alignof`) и стандартного `alignof` остальных compilers.

5. **Tests.**
   - Case `000012_vector_fixed_storage`: OOM, external pointer identity, placement destruction, resize/pop/clear, move/swap и disabled features.
   - Case `000013_vector_growth`: relocation, owned transition, generation handles, external storage и upstream memory balance.
   - Native solutions расширены до 8 projects на VS2013/2017 и 14 projects на VS2019/2022/2026.

### Исправленные в ходе проверки

- Generation buffer теперь освобождается с ёмкостью старого, а не нового массива.
- Отдельный flag разрешает включать generations на пустом vector.
- `reserve/resize` получили отсутствующий `ATHENA_NOEXCEPT`.
- Includes `<type_traits>`, `<utility>` и `<new>` размещены до template declarations.
- Два vectors в fixed smoke получили независимые external arrays, устранив aliasing в ожиданиях теста.
- Выбор memcpy переведён на overload по `std::true_type/false_type`, устранив VS2013 C4127 и C4100.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 6 executables | 24/24 успешны |
| VS2017 | 6 core executables | 6/6 успешны |
| VS2019 | 11 core/application executables | 11/11 успешны |
| VS2022 | 11 core/application executables | 11/11 успешны |
| VS2026 | 11 core/application executables | 11/11 успешны |
| WSL GCC | 11 CTest cases | 11/11 успешны |
| WSL Clang | 11 CTest cases | 11/11 успешны |

Итого: **85/85 successful invocations**. Manifest validator: 13 cases, 36/36 Level 3 modules, 5/5 committed solutions.

### Связанные задачи

- Завершён `TASKS.md` 1.2.
- Следующий пункт: 1.3, inplace vector, span и chunks.

## 2026-12-19 — Этап 1.2 hosted verification

- Commit `b83c110`, GitHub Actions run `50521026139` завершился `completed / success`.
- Все 9/9 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release.

## 2026-12-19 — Уточнение roadmap памяти и backend coverage

- Изучены upstream README, MIT License и все 10 pull requests sebbbi/OffsetAllocator; pinned upstream commit `3610a7377088b1e8c8f1525f458c96038a4e6fc0`.
- В `TASKS.md` 1.6 добавлены regression/model tests для PR #10/#11/#14/#15, явная ownership/init policy и сохранение MIT notice. Конкурирующие bin-search patches #11/#14 не приняты без проверки invariants.
- Добавлены этапы 9.10/9.11: embedded generated glad для OpenGL 2/3 compatibility без extensions, runtime loader callbacks и `ATHENA_OPENGL_EXTERNAL_GLAD` для user-provided glad.
- Добавлен этап 9.12 для wgpu-native с C99 adapter, explicit queue/surface/fence ownership и platform CI.
- Уточнение пользователя о disabled reallocation зафиксировано в 1.7/2.8/9.13: bounded CPU/GPU streaming обязателен; adaptive mode использует per-session high-water/EMA, sustained thresholds, hysteresis, capped headroom и large/sequential bypass.
- Для streaming заданы admission control, backpressure, separate CPU/GPU budgets, double-buffered CPU scratch, GPU staging ring и fence-delayed reuse. Two-read contract сохраняется для self-contained package; streamed external chunks получают отдельный callback contract.

## 2026-12-19 — Этап 1.3: inplace vector, span и chunked storage

### Реализовано

1. **`athena::span<T>` (SECTION 17).**
   - Non-owning bounded view с 16-bit element count и `uint32_t size_bytes()`.
   - Array/vector constructors, mutable-to-const conversion, clamped first/last/subspan.
   - Empty/null views и `end()` без pointer arithmetic на null.

2. **`athena::inplace_vector<T, Capacity>`.**
   - Inline aligned storage без heap allocations и с 16-bit size/capacity.
   - Copy/move construction/assignment, swap разных sizes, resize, pop/clear и status на overflow.
   - Non-trivial lifetime управляется placement constructors/destructors через общие vector operations.

3. **VS2013 alignment compatibility.**
   - Bounded compile-time storage specializations для alignment 1/2/4/8/16/32/64/128 bytes.
   - `alignof(T)` выбирает specialization через template parameter, без runtime cost.
   - Измеренная проблема v120: `std::aligned_storage<32,16>` имел alignment 8; новый storage даёт требуемые 16.

4. **`athena::chunked_vector<T, ChunkCapacity>` (SECTION 18).**
   - `chunked_index` содержит два 16-bit indices; flat 32-bit element count не нужен.
   - External non-owned chunks и resource-owned fixed-stride chunks, отдельный directory vector.
   - Stable element pointers при directory reallocation, chunk lookup/spans, safe get и back/pop/clear.
   - Runtime growth управляет directory и allocation новых chunks; external-only режим работает без reallocation macro.
   - 16-bit append cursor даёт amortized O(1) insertion вместо повторного scan всех chunks.
   - `release_chunks` сохраняет directory для reuse, `release` освобождает owned directory; external buffers не освобождаются.

5. **Template availability и ownership fixes.**
   - Template definitions vector/containers доступны consumers без `ATHENA_IMPLEMENTATION`; non-template C API implementation остаётся под macro.
   - Move assignment vector сбрасывает generation-enabled state источника.
   - Chunk move constructor/assignment переносят resource, append cursor и owned-chunk count.

6. **Tests и native solutions.**
   - `000014_inplace_vector_span`: alignment, inline lifetime, copy/move/swap, views, fixed chunks, reuse и disabled features.
   - `000015_chunked_vector_growth`: stable pointers, all chunk-local indices, mixed ownership, growth, refill, move assignment и upstream balance.
   - Manifest содержит 15 cases; VS2013/2017 — 10 projects, VS2019/2022/2026 — 16 projects.

### Исправленные в ходе проверки

- Добавлен недостающий namespace для новых containers.
- Исправлены array alignment declaration и macro arguments с template comma в test.
- Append сначала заполняет ранее attached chunks; последующий cursor устраняет повторный directory scan.
- Для v120 отклонённые формы `__alignof`/`align(T)`/dependent alignment заменены literal-specialized storage.
- В test добавлены явные uint16 casts для `/W4 /WX` на VS2013.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 8 executables | 32/32 успешны |
| VS2017 | 8 core executables | 8/8 успешны |
| VS2019 | 13 core/application executables | 13/13 успешны |
| VS2022 | 13 core/application executables | 13/13 успешны |
| VS2026 | 13 core/application executables | 13/13 успешны |
| WSL GCC | 13 CTest cases | 13/13 успешны |
| WSL Clang | 13 CTest cases | 13/13 успешны |

Итого: **105/105 successful invocations**. Manifest validator: 15 cases, 36/36 Level 3 modules, 5/5 committed solutions.

### Связанные задачи

- Завершён `TASKS.md` 1.3.
- Следующий пункт: 1.4, per-container counters и high-water snapshots.

## 2026-12-19 — Этап 1.3 hosted verification

- Commit `ea6fb92`, GitHub Actions run `50525147558` завершился `completed / success`.
- Все 9/9 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release.

## 2026-12-19 — Этап 1.4: container counters и high-water snapshots

### Реализовано

1. **Opt-in container diagnostics.**
   - `ATHENA_CONTAINER_COUNTERS_ENABLED` физически добавляет invalidation/peak state.
   - Runtime `enable_counters` независимо включает сбор без allocation.
   - `vector_counters` содержит relocations, invalidations, peak_size и enabled.
   - Без compile-time feature `enable_counters(1)` возвращает `ATHENA_STATUS_NOT_COMPILED`; relocation/resource statistics остаются доступны.

2. **Counter behavior и ownership.**
   - Pop/shrink/clear учитывают число удалённых elements; saturating arithmetic предотвращает wraparound.
   - Peak size обновляется при push/resize/enable; disable скрывает optional values и сохраняет историю для re-enable.
   - `reset_counters` начинает новую epoch без освобождения storage; release сбрасывает container state.
   - Move constructor/assignment и swap переносят counters вместе с ownership, source становится empty/disabled.

3. **Chunk и resource statistics.**
   - `chunked_vector::directory_counters()` использует counters своей directory; `release_chunks` показывает invalidation directory entries.
   - Existing `allocation_stats` покрывает allocations/deallocations/failures, used/peak bytes и reset high-water behavior.
   - Mutable globals, shared counters и скрытые allocations отсутствуют.

4. **Tests и native solutions.**
   - `000016_container_counters`: compile/runtime switches, invalidations, peaks, reset epochs, move/swap, directory counters и pool statistics.
   - `000012_vector_fixed_storage` дополнительно проверяет physically disabled counters.
   - Manifest содержит 16 cases; VS2013/2017 — 11 projects, VS2019/2022/2026 — 17 projects.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 9 executables | 36/36 успешны |
| VS2017 | 9 core executables | 9/9 успешны |
| VS2019 | 14 core/application executables | 14/14 успешны |
| VS2022 | 14 core/application executables | 14/14 успешны |
| VS2026 | 14 core/application executables | 14/14 успешны |
| WSL GCC | 14 CTest cases | 14/14 успешны |
| WSL Clang | 14 CTest cases | 14/14 успешны |

Итого: **115/115 successful invocations**. Manifest validator: 16 cases, 36/36 Level 3 modules, 5/5 committed solutions.

### Связанные задачи

- Завершён `TASKS.md` 1.4.
- Следующий пункт: 1.5, stress, sanitizers и compatibility acceptance.

## 2026-12-19 — Этап 1.4 hosted verification

- Commit `595c188`, GitHub Actions run `50526458994` завершился `completed / success`.
- Все 9/9 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release.

## 2026-12-19 — Этап 1.5: stress, sanitizers и compatibility acceptance

### Реализовано

1. **Deterministic memory stress (`000017_memory_stress`).**
   - Eight-block pool с начальным exhaustion и 2048 deterministic allocate/free choices.
   - Generation-enabled vector сравнивается с bounded stack model на 4096 mutations и periodic shrinking.
   - Проверяются values/size, stale handles, invalidation counters, alignment, allocation/deallocation balance и upstream release.

2. **Budget и independent contexts.**
   - 512-byte fixed buffer прекращает growth на budget; failed append сохраняет elements и peak size.
   - Два system resources и vectors имеют независимые pointers, allocation peaks, failure counts и release behavior.
   - Исправлено ожидание test: cumulative high-water первого resource равен 24 bytes (8 + 16 живых allocations).

3. **ASan/UBSan toolchain support.**
   - `ATHENA_ENABLE_SANITIZERS=ON` добавляет address/undefined instrumentation, frame pointers и `-fno-sanitize-recover=all` на GCC/Clang.
   - Отдельные local build trees `build/wsl-gcc-asan` и `build/wsl-clang-asan`.
   - CTest запускается с `ASAN_OPTIONS=detect_leaks=1` и `UBSAN_OPTIONS=halt_on_error=1:print_stacktrace=1`.
   - Hosted CI получил два новых jobs: GCC / ASan+UBSan и Clang / ASan+UBSan; каждый выполняет весь suite.

4. **Source contract guards.**
   - Validator отклоняет try/catch/throw constructs и mutable static declarations в `athena.h`.
   - Проверяются CMake sanitizer flags и hosted ASan/UBSan environment.
   - Guards дополняют фактические disabled-exception/RTTI builds и runtime tests.

5. **Integration и документация.**
   - Manifest содержит 17 cases с English README; VS2013/2017 — 12 projects, VS2019/2022/2026 — 18 projects.
   - `athena_conformance`, `athena_stress` и `athena_profiler` проходят как в обычных, так и sanitizer builds.
   - Root README обновлён: memory/container stage и sanitizer CI задокументированы.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 10 executables | 40/40 успешны |
| VS2017 | 10 core executables | 10/10 успешны |
| VS2019 | 15 core/application executables | 15/15 успешны |
| VS2022 | 15 core/application executables | 15/15 успешны |
| VS2026 | 15 core/application executables | 15/15 успешны |
| WSL GCC | 15 CTest cases | 15/15 успешны |
| WSL Clang | 15 CTest cases | 15/15 успешны |
| WSL GCC ASan/UBSan | 15 CTest cases | 15/15 успешны |
| WSL Clang ASan/UBSan | 15 CTest cases | 15/15 успешны |

Итого: **155/155 successful invocations**. Manifest validator: 17 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer guards `PASS`.

### Этап 1 acceptance

- Пункты `TASKS.md` 1.1–1.5 реализованы, проверены и отмечены done.
- Memory resources, vectors, inline storage, spans, chunks и counters работают с compile/runtime fixed/growth policies.
- Mutable global state и exception constructs в Athena implementation отсутствуют.
- Следующие roadmap items: 1.6 Offset Allocator и 1.7 adaptive memory/streaming policy.

## 2026-12-19 — Этап 1.5 hosted acceptance

- Commit `142e193`, GitHub Actions run `50527442281` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Public CI подтвердил новую sanitizer matrix и работу всех 17 registered test cases на hosted platforms.
- Этапы 1.1–1.5 завершены; реализация и verification results опубликованы отдельными commits.

## 2026-12-19 — Этап 1.6: checked Offset Allocator

### Реализовано

1. **Upstream analysis и compatibility.**
   - Зафиксированы upstream revision `3610a7377088b1e8c8f1525f458c96038a4e6fc0` и полный MIT notice в `athena.h`, SECTIONS 19–20.
   - Изучены исходный allocator, PR #10/#11/#14/#15, discussions и reproduction case.
   - PR #14 не перенесён: round-down при поиске может выбрать undersized node и создать overlap, что также подтверждено в discussion.
   - PR #11 использован только как отправная точка для guarded floor-bin fallback: проверяется `dataSize >= request`, выбирается best fit, bin links/masks обновляются согласованно.
   - PR #15 учтён устранением compiler intrinsics: portable nibble lookup одинаково работает на MSVC, clang-cl, GCC и Clang.

2. **Bounded memory и ownership.**
   - `ATHENA_OFFSET_ALLOCATOR_ENABLED` управляет физической реализацией; runtime `init` и `set_enabled` управляют использованием.
   - Metadata выделяется одним block из явного Athena memory resource и освобождается через `release`.
   - `2 * max_allocations + 1` metadata nodes покрывает worst-case чередование live allocations и free regions, включая initial free node.
   - Поддерживаются до 32767 live allocations и 65535 metadata nodes; `metadata_bytes()` делает бюджет явным.
   - Move constructor/assignment переносят metadata и live handles; source пуст и не освобождает перенесённую память.

3. **Allocation и handles.**
   - `offset_allocation` содержит `uint32_t offset`, `uint16_t metadata` и `uint16_t generation`.
   - Free increment generation, stale/double free отклоняется, allocation size и validity проверяются по handle.
   - Runtime disable сохраняет state, но возвращает `ATHENA_STATUS_INVALID_STATE` на mutations; re-enable не требует allocation.
   - Explicit init/clear/release и disabled-feature stubs возвращают `ATHENA_STATUS_NOT_COMPILED`.

4. **Bin lookup и coalescing.**
   - Small-float bins сохраняют O(1) regular lookup; fragmented fallback сканирует только floor bin и ограничен metadata budget.
   - Каждый free node содержит bin index, поэтому removal из head/middle/tail не требует поиска по размеру.
   - Bin mask очищается только при фактически пустом bin.
   - Максимальный bin для 32-bit sizes ограничен 239, исключены переполняющиеся shifts выше `0xF0000000`.
   - Recycled metadata очищает offset/size и bin/neighbor links, сохраняя generation history.
   - `validate()` проверяет bin membership/masks, neighbor links, coalescing, metadata и byte accounting без allocation/recursion.
   - `largest_free_region()` возвращает фактический размер, а не приблизительный bin representative.

5. **Tests и native integration.**
   - `000018_offset_allocator`: PR regressions, 324/255/67 fitting, tail/middle removal, metadata limits, coalescing, generations, runtime switches, moves, huge offsets и upstream balance.
   - `000019_offset_allocator_model`: 4096 deterministic operations, overlap checks, independent sorted-gap model, exact statistics/largest gap, false-OOM detection и invariant validation после каждой операции.
   - `000010_fixed_memory_resources` дополнительно проверяет disabled offset feature.
   - Manifest содержит 19 cases; VS2013/2017 — 15 projects, VS2019/2022/2026 — 21 project.

### Исправленные в ходе проверки

- Recycled nodes очищают старые neighbor links после coalescing.
- Bin mask остаётся корректным после удаления tail/middle, а не только head.
- Устранены bin-size shifts за пределами 32-bit диапазона.
- В regression test исправлен live-allocation limit для трёх одновременно живых ranges.
- Validator static declarations разрешает функции, сохраняя запрет mutable static variables.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 12 executables | 48/48 успешны |
| VS2017 | 12 core executables | 12/12 успешны |
| VS2019 | 17 core/application executables | 17/17 успешны |
| VS2022 | 17 core/application executables | 17/17 успешны |
| VS2026 | 17 core/application executables | 17/17 успешны |
| WSL GCC | 17 CTest cases | 17/17 успешны |
| WSL Clang | 17 CTest cases | 17/17 успешны |
| WSL GCC ASan/UBSan | 17 CTest cases | 17/17 успешны |
| WSL Clang ASan/UBSan | 17 CTest cases | 17/17 успешны |

Итого: **179/179 successful invocations**. Manifest validator: 19 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer guards `PASS`.

### Связанные задачи

- Завершён `TASKS.md` 1.6.
- Следующий пункт: 1.7, adaptive memory и CPU/GPU streaming policy.

## 2026-12-19 — Этап 1.6 hosted verification

- Commit `73797ca`, GitHub Actions run `50532738517` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Public CI подтвердил оба новых offset allocator cases и все 19 registered tests на hosted platforms.

## 2026-12-19 — Этап 1.7.1: adaptive streaming policy

### Реализовано

1. **C99 fixed-size policy.**
   - `athena_streaming_config_t`, `athena_streaming_policy_t`, decisions и stats имеют собственные versioned layouts; binary header не изменён.
   - Caller-owned state без allocations, mutable globals, exceptions или скрытого pool growth.
   - `ATHENA_STREAMING_POLICY_ENABLED`, `ATHENA_CPU_STREAMING_ENABLED` и `ATHENA_GPU_STREAMING_ENABLED` независимы друг от друга и от runtime flags.

2. **Fixed/growth/adaptive decisions.**
   - Fixed mode выбирает resident/stream без изменения capacity.
   - Growth mode увеличивает target только до требуемого bounded значения и возвращает OOM на исчерпании budget.
   - Adaptive mode разрешает growth только после warmup и sustained high pressure; steady-state admissions не вызывают повторный рост.
   - Large/sequential/transient requests используют bounded stream chunks; persistent hint подавляет size bypass, но pressure fallback остаётся доступен.

3. **SOTA occupancy heuristics.**
   - До 16 regular-occupancy samples в ring, операции используют configured window size.
   - Integer EMA без переполнения, high-water diagnostics и window peak.
   - Sustained high/low thresholds реализуют hysteresis; одиночный spike и high/low oscillation не вызывают growth.
   - Recommended capacity ограничен window working set + capped headroom и никогда не превышает regular budget.

4. **Admission и reserved memory.**
   - Pinned/in-flight requests используют отдельный reserve и не вытесняются.
   - Обычные requests не могут занять reserve; превышение budget возвращает явный OOM или bounded stream.
   - Decisions содержат action, target capacity, chunk size и bypass/evict/reserve/capacity flags.
   - CPU/GPU domains имеют независимые runtime switches и validation.

5. **Tests.**
   - `000020_adaptive_streaming_policy`: C99 ABI, warmup/plateau, spike, oscillation, growth-only, fixed streaming, huge bypass, pinned reserve и GPU independence.
   - `000010_fixed_memory_resources` дополнительно проверяет disabled feature configuration/init.
   - Manifest содержит 20 cases; VS2013/2017 — 17 projects, VS2019/2022/2026 — 23 projects.

### Исправленные в ходе проверки

- Ring читает последние samples по configured window size, а не по физической ёмкости массива.
- Enum ternary получили явные uint8 casts для GCC.
- Hints mask заменён на `0xC0`, устранив VS2013 C4310.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 13 executables | 52/52 успешны |
| VS2017 | 13 core executables | 13/13 успешны |
| VS2019 | 18 core/application executables | 18/18 успешны |
| VS2022 | 18 core/application executables | 18/18 успешны |
| VS2026 | 18 core/application executables | 18/18 успешны |
| WSL GCC | 18 CTest cases | 18/18 успешны |
| WSL Clang | 18 CTest cases | 18/18 успешны |
| WSL GCC ASan/UBSan | 18 CTest cases | 18/18 успешны |
| WSL Clang ASan/UBSan | 18 CTest cases | 18/18 успешны |

Итого: **191/191 successful invocations**. Manifest validator: 20 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer guards `PASS`.

### Связанные задачи

- Завершён подпункт 1.7.1.
- Следующий пункт: 1.7.2, bounded CPU streaming и double-buffered scratch.

## 2026-12-19 — Этап 1.7.1 hosted verification

- Commit `e85cf81`, GitHub Actions run `50535756937` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.

## 2026-12-19 — Этап 1.7.2: bounded CPU streaming и double-buffered scratch

### Реализовано

1. **Fixed-layout caller memory.**
   - `athena_cpu_stream_config_t` и `athena_cpu_stream_layout()` описывают state, request metadata, payload slots и два scratch buffers в одном aligned caller block.
   - CPU runtime flag независим от policy/GPU switches. `ATHENA_CPU_STREAMING_ENABLED=0` предоставляет `NOT_COMPILED` stubs.
   - Hidden C++ state использует atomics только внутри block; C99 ABI содержит opaque pointer, sizes и versions.

2. **Requests и I/O lifecycle.**
   - Atomic states: `ALLOCATING`, `PENDING`, `READING`, `READY`, `IN_USE`, `CANCELLED`, `FAILED`.
   - `enqueue` атомарно резервирует request и slot, не допуская пересечения payload owners.
   - Явный `pump_io` вызывает callback на выбранном пользователем I/O thread и поддерживает priority order.
   - Ready views содержат data pointer, resource ID, offset, bytes и flags; payload нельзя переиспользовать до `release_request`.
   - Generation проверяется на каждом consume/cancel/release; released handles отклоняются.

3. **Cancellation и backpressure.**
   - Полные slots возвращают `ATHENA_STATUS_BUSY`, без скрытого growth или unbounded queue.
   - Pending/ready cancellation освобождает slot сразу; reading cancellation ждёт только завершения callback перед recycle.
   - Failed reads возвращают `ATHENA_STATUS_IO_ERROR` и могут быть отменены без утечки.
   - Перед stream release caller завершает I/O и views; release не освобождает caller buffer.

4. **Chunked ranges и scratch.**
   - Caller-owned range iterator делит большие resources на `slot_bytes` chunks без allocation.
   - BUSY не продвигает `next_offset` или `remaining_bytes`; после освобождения slots продолжение идёт с того же места.
   - Scratch double buffering имеет атомарную reader/writer mask, published index и запись на другом buffer при активном чтении.
   - Перезапись buffer при активном reader возвращает BUSY, без ожидания или копирования.

5. **Tests и compatibility.**
   - `000021_cpu_streaming`: priority, pending/ready, generation reuse, large ranges, pending/in-flight cancel, failed reads и scratch transitions.
   - Real worker callback отменяется во время active read; slot освобождается только после callback exit.
   - VS2013 worker использует Win32 `CreateThread`, так как его `std::thread` несовместим с disabled exception semantics. Остальные toolchains используют `std::thread`.
   - Callback typedef очищен от C++17-only exception specification; C++11/C++20 ABI совместимы.
   - Manifest содержит 21 case; VS2013/2017 — 18 projects, VS2019/2022/2026 — 24 projects.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 14 executables | 56/56 успешны |
| VS2017 | 14 core executables | 14/14 успешны |
| VS2019 | 19 core/application executables | 19/19 успешны |
| VS2022 | 19 core/application executables | 19/19 успешны |
| VS2026 | 19 core/application executables | 19/19 успешны |
| WSL GCC | 19 CTest cases | 19/19 успешны |
| WSL Clang | 19 CTest cases | 19/19 успешны |
| WSL GCC ASan/UBSan | 19 CTest cases | 19/19 успешны |
| WSL Clang ASan/UBSan | 19 CTest cases | 19/19 успешны |

Итого: **203/203 successful invocations**. Manifest validator: 21 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer guards `PASS`.

### Связанные задачи

- Завершён подпункт 1.7.2.
- Следующий пункт: 1.7.3, bounded GPU staging, fence lifecycle и backpressure.

## 2026-12-20 — Этап 1.7.2 hosted verification

- Commit `8f9ab61`, GitHub Actions run `50539001567` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.

## 2026-12-20 — Этап 1.7.3: GPU staging и fence lifecycle

### Реализовано

1. **Fixed-layout GPU model.**
   - `athena_gpu_stream_config_t` задаёт resident pages, max requests, page size, staging slots и staging chunk size.
   - Один aligned caller block содержит state и staging payload. GPU memory/contexts/queues остаются на стороне backend.
   - `ATHENA_GPU_STREAMING_ENABLED` и runtime GPU flag независимы от CPU policy/stream switches; disabled configuration возвращает `NOT_COMPILED`.

2. **Upload packets и ranges.**
   - Пакеты содержат source offset, bytes, resident/staging slots, generation, priority и last-chunk flag.
   - Caller записывает staging bytes и выполняет backend command до `submit`; библиотека не вызывает driver.
   - `upload_begin` резервирует request и resident slot атомарно. Полные pools возвращают `BUSY` без роста или ожидания.
   - Page-sized range helpers разбивают большие resources; BUSY не продвигает offset/remaining.

3. **Partial submits и fences.**
   - Staging slots получают per-slot fence на submit; `poll` обрабатывает только уже известный completed fence и никогда не ждёт GPU.
   - Partial upload продолжается после освобождения соответствующих slots; resident readiness требует последнего submitted fence.
   - Out-of-order fences освобождают только готовые staging slots и resources.
   - Stats включают resident/staging budgets, peak staging, active/free slots, completions и cancellations по фактическим размерам pools.

4. **Cancellation и lifetime.**
   - Producer calls `next_packet`/`submit` сериализуются для каждого request; `cancel` и `poll` могут идти на других потоках.
   - При `staged > 0` cancel не освобождает staging до `submit`/fence после завершения записи, поэтому caller не теряет активный staging pointer.
   - Cancelled `submit` возвращает `ATHENA_STATUS_CANCELLED` и только помечает staging для reclaim; GPU command при этом не подразумевается.
   - Немедленный reclaim возможен при `staged == 0` или ready resource. `release_request` инвалидирует generation перед reuse.
   - Producer/cancel guards задерживают recycle во время создания пакета.

5. **Tests и native integration.**
   - `000022_gpu_streaming`: ring exhaustion, partial upload, per-slot fences, out-of-order completion, cancel/discard, ranges и statistics.
   - `000010_fixed_memory_resources` дополнительно покрывает disabled GPU layout/init.
   - Manifest содержит 22 cases; VS2013/2017 — 19 projects, VS2019/2022/2026 — 25 projects.
   - Применён исправленный подсчёт этапа 1.7.2: **203/203** вместо ошибочно записанных 205; таблица конфигураций остаётся той же.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 15 executables | 60/60 успешны |
| VS2017 | 15 core executables | 15/15 успешны |
| VS2019 | 20 core/application executables | 20/20 успешны |
| VS2022 | 20 core/application executables | 20/20 успешны |
| VS2026 | 20 core/application executables | 20/20 успешны |
| WSL GCC | 20 CTest cases | 20/20 успешны |
| WSL Clang | 20 CTest cases | 20/20 успешны |
| WSL GCC ASan/UBSan | 20 CTest cases | 20/20 успешны |
| WSL Clang ASan/UBSan | 20 CTest cases | 20/20 успешны |

Итого: **215/215 successful invocations**. Manifest validator: 22 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer guards `PASS`.

### Этап 1.7 acceptance

- Подпункты 1.7.1–1.7.3 реализованы, проверены и отмечены done.
- Adaptive memory, bounded CPU streaming и backend-neutral GPU lifecycle опубликованы с independent compile/runtime switches.
- Следующий этап: 2, versioned section directory и two-read binary package loader.

## 2026-12-20 — Этап 1.7 hosted verification

- Commit `eeff852`, GitHub Actions run `50541778531` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Этап 1.7 завершён и опубликован.

## 2026-12-20 — SOTA backend architecture rules

- В `AGENTS.md` зафиксирована allocation-only public resource model: `athena_gpu_allocation_t` содержит offset/size, mapped CPU pointer, `uint64_t` GPU address и 16-bit generation. Размерность 64 бит разрешена только для native GPU addresses и fences.
- Vertex/index/root args одного draw packet размещаются в одном contiguous mapped heap region через `offset_allocator`; CPU пишет напрямую, GPU читает без staging copy там, где GAPI это допускает. Heap allocations получают generation/fence ownership и adaptive budget.
- Typed-pointer path использует shared C++/Slang structures, arrays, nested pointers и pointer arithmetic. Root args — pointer/offset на structure с pointers, texture/sampler indices и constants; resource-binding и vertex layouts не входят в pipeline key.
- Bindless resources передаются application-owned 16-bit descriptor/atlas/sampler indices как material data, без per-material descriptor rebuild.
- D3D12 использует placed resources/GPU VA, Vulkan — buffer device address. Persistently mapped и non-coherent memory получает явный flush/invalidate contract.
- Fallbacks не подменяют pointer ABI фиктивными адресами: D3D11/D3D10/D3D9/OpenGL/BGFX/Sokol/wgpu используют offsets, atlases, lookups и native objects только внутри adapters. OpenGL 2/3 сохраняют core/compatibility без extensions.
- Public barriers описывают work через stage/access bit flags, не resource lists. D3D12 enhanced/global barriers и Vulkan synchronization2 выбираются по capability; offscreen images остаются GENERAL, а presentation boundary обрабатывается отдельно.
- Pipeline key содержит только shader/blend/attachment formats/depth behavior; viewport, scissor и depth/stencil state независимы. Batching сохраняет paint order и учитывает pipeline/atlas/clip/barrier boundaries.
- В roadmap добавлены пункты 9.14–9.17: mapped heaps, typed shader/root args, bindless resources/fallbacks и work-based global barriers с real pipeline tests.


## 2026-12-20 — Этап 2.1–2.2: section directory и two-read binary loader

### Реализовано

1. **Совместимый fixed header.**
   - `ATHENA_BINARY_FORMAT_MINOR` увеличен до 1; размер `athena_binary_header_t` сохранён равным 64 bytes.
   - `reserved[0]` хранит размер section directory в bytes, `reserved[1]` остаётся нулевым.
   - Будущие minor-версии отклоняются до чтения payload; совместимость C99/C++11/C++20 и strict C99 alignment проверяется compile-time assertions и interop tests.

2. **Versioned section directory.**
   - Добавлен 24-byte `athena_package_section_t`: `id`, bit flags, version, stride, relative offset, size, count, chunk count, alignment и reserved field.
   - Serialized pointers отсутствуют; адреса section views вычисляются относительно начала caller-owned payload.
   - Определены DOM, CSS, strings, resources, layout, paint и application/user numeric IDs. Существующие IDs не перенумеровываются.
   - Bit flags различают required, chunked, external, compressed и runtime-source sections; неизвестные flag bits отклоняются у required records и не препятствуют forward-compatible optional records.

3. **Structural validation.**
   - `athena_package_directory_validate` проверяет directory bounds, record version, nonzero sizes/strides, stride/count consistency, overflow-safe ranges, power-of-two alignment и chunk metadata.
   - Duplicate section IDs и unknown required sections/features отклоняются.
   - Unknown optional sections пропускаются без интерпретации содержимого, что позволяет добавлять parallel optional sections без изменения старых readers.
   - `athena_package_section_find` и `athena_package_section_view` не выделяют память и не создают промежуточные копии.

4. **Instrumented two-read loader.**
   - `athena_package_load` получает callback, caller-owned aligned buffer и `ATHENA_PACKAGE_RUNTIME_READ` permission flag. Required compiled features проверяются через header bitmap.
   - Первый callback читает ровно 64-byte header. После валидации header и runtime features второй callback читает весь payload непосредственно в финальный aligned buffer.
   - После второго read доступны header и прямые section views; per-record pointer fixups, HTML/CSS parsing, DOM construction и layout/paint не выполняются.
   - Package сообщает фактическое число read calls. Короткий header/payload read, malformed directory, недостаточный buffer, invalid alignment и unavailable runtime features останавливают загрузку с явным status.
   - Для self-contained package успешная загрузка использует ровно два sequential read calls; external/streamed resources сохраняют отдельный callback contract.

5. **Compile-time и runtime feature switches.**
   - `ATHENA_PACKAGE_LOADER_ENABLED` управляет физической компиляцией loader; `ATHENA_FEATURE_PACKAGE_LOADER` независимо разрешает его во время выполнения.
   - Disabled configuration возвращает `ATHENA_STATUS_NOT_COMPILED`; отсутствие `ATHENA_PACKAGE_RUNTIME_READ` возвращает `ATHENA_STATUS_INVALID_STATE` до I/O.

6. **Tests и native integrations.**
   - `000023_package_directory` проверяет fixed layouts, flags, lookup, chunks, malformed records, duplicate IDs, unknown optional/required sections и version compatibility.
   - `000024_two_read_loader` проверяет instrumented reads, final aligned storage, direct views, runtime-disabled loading, short reads, malformed headers/directories, undersized buffers и unknown required features.
   - `000002_cpp11_cpp11_interop` дополнительно проверяет MINOR compatibility, `000010_fixed_memory_resources` — disabled package loader.
   - Добавлен `athena_implementation_package_cpp11`; обновлены CMake и committed offline solutions для всех пяти Visual Studio versions.
   - Manifest содержит 24 cases; VS2013/2017 — 22 projects и 17 executables, VS2019/2022/2026 — 28 projects и 22 executables.
   - Исправлена документация executable counts для VS2013/VS2017: 17 вместо прежних ошибочных 16.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 17 executables | 68/68 успешны |
| VS2017 | 17 core executables | 17/17 успешны |
| VS2019 | 22 core/application executables | 22/22 успешны |
| VS2022 | 22 core/application executables | 22/22 успешны |
| VS2026 | 22 core/application executables | 22/22 успешны |
| WSL GCC | 22 CTest cases | 22/22 успешны |
| WSL Clang | 22 CTest cases | 22/22 успешны |
| WSL GCC ASan/UBSan | 22 CTest cases | 22/22 успешны |
| WSL Clang ASan/UBSan | 22 CTest cases | 22/22 успешны |

Итого: **239/239 successful invocations**. Оба новых package tests успешно выполнены восемь раз в native Visual Studio matrix. Conformance, stress и profiler applications корректно завершились во всех применимых configurations. Manifest validator: 24 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer guards `PASS`. `git diff --check` успешен.

### Связанные задачи

- Завершены пункты 2.1 и 2.2.
- SOTA-правила mapped heap, typed shader pointers, bindless resources и work-based barriers зафиксированы в `AGENTS.md` и roadmap 9.14–9.17; реальные graphics backends относятся к этапу 9 и не объявляются реализованными.
- Следующий пункт: 2.3, deterministic `athena_bake`, source manifest, profiles и debug-only source maps.


## 2026-12-20 — Этап 2.1–2.2 hosted verification

- Commit `fcc5ef6`, GitHub Actions run `50545096391` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Section directory, two-read loader и SOTA backend architecture rules опубликованы; этап 2.1–2.2 завершён.


## 2026-12-20 — Этап 2.3: deterministic `athena_bake` и source manifest

### Реализовано

1. **Reusable C99 package writer.**
   - Добавлены `ATHENA_BAKER_ENABLED`, `ATHENA_FEATURE_BAKER` и независимый `ATHENA_BAKE_RUNTIME_WRITE`.
   - `athena_bake_config_create`, `athena_bake_measure` и `athena_bake_write` создают fixed 64-byte header и canonical aligned payload в caller-owned memory.
   - Writer проверяет sorted unique section IDs, record metadata, ranges, flags, stride/count/chunks и overflow-safe alignment. Padding и trailing bytes заполняются нулями.
   - Writer не выделяет память, не использует рекурсию, temporary payload copies или serialized host pointers. Insufficient output возвращает `ATHENA_STATUS_OUT_OF_MEMORY`; disabled feature — `ATHENA_STATUS_NOT_COMPILED`.
   - `athena_bake_content_id` реализует deterministic 32-bit FNV-1a для change detection, без security-назначения.

2. **Stable source representation.**
   - В existing optional ID space добавлены source manifest, source strings, sources и source maps (IDs 7–10). Старые IDs, 64-byte header и format MINOR 1 сохранены.
   - Source manifest использует 20-byte records с content ID, path/data offsets, original byte size, kind и bit flags.
   - Debug source maps используют 24-byte records с content ID, target/source offsets, line/column, target section ID и 16-bit source index.
   - Large byte pools получают 16-bit stride/count/chunk representation с deterministic zero padding и bounded product validation.

3. **C++20 `athena_bake` CLI.**
   - Human-readable `.athbake` manifest поддерживает `html-profile`, `css-profile` и `source` для HTML, CSS, resources, RML и RCSS.
   - CLI читает реальные source files через C stdio, использует Athena memory resource и bounded `athena::vector` с reserve для максимум 256 sources; core dependencies отсутствуют.
   - Logical paths нормализуются в relative UTF-8 с `/`, удаляются redundant separators и `.`. Absolute paths, parent traversal, malformed UTF-8, duplicates и missing files отклоняются.
   - Source sorting использует unsigned byte comparison для одинакового UTF-8 order независимо от implementation-defined signedness `char`.
   - HTML 1.0–5.3, XHTML, RML, CSS1/2/2.1/3 и RCSS profiles записываются в header; CLI overrides повторно проверяют source/profile compatibility.
   - Machine-specific manifest root не сериализуется.

4. **Release, debug и runtime-source modes.**
   - Release содержит deterministic source manifest и path strings без source payload/maps.
   - `--debug-source-maps` независимо добавляет source bytes и whole-source debug map records.
   - `--runtime-sources` независимо добавляет source bytes, runtime-source flags и `ATHENA_PACKAGE_HAS_RUNTIME_SOURCES`, не создавая debug maps.
   - Output записывается через temporary file после полной валидации и serialization. Invalid manifests/profiles не оставляют output или temporary file.

5. **Tests и build integrations.**
   - `000025_deterministic_bake`: C99 canonical layout, identical repeated writes, zero padding, empty package, malformed inputs и writer→two-read-loader round trip.
   - `000026_bake_cli`: реальный executable, реальные HTML/CSS fixtures, byte-identical release/debug builds, manifest/content verification, embedded bytes, source maps, profile overrides и malformed-input rejection.
   - `000010_fixed_memory_resources` дополнительно покрывает disabled baker configuration/write/content ID.
   - Добавлены `athena_implementation_bake_cpp11`, `ATHENA_BUILD_TOOLS` и applications/tools-only CMake build.
   - Manifest содержит 26 cases. VS2013/2017 — 24 projects и 18 test executables; VS2019/2022/2026 — 32 projects, 24 test executables и separately built `athena_bake`.
   - Все committed offline solutions перегенерированы. README, IDE docs и binary writer rules обновлены.

### Исправленные в ходе проверки

- Package flag mask заменён на явный `0xFFE0`, устранив VS2013 C4310 при `/WX`.
- Новые C++20 translation units получили локальный `_CRT_SECURE_NO_WARNINGS` для intentional portable C stdio, без глобального ослабления warnings.
- Windows CLI test использует дополнительный внешний quoting для `cmd /c`; реальные CLI invocations подтверждены на MSVC.
- Source guard дополнительно отклоняет NUL bytes в `athena.h`.
- Исправлена старая README-опечатка `C++22 core` на `C++11 core`.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 18 executables | 72/72 успешны |
| VS2017 | 18 core executables | 18/18 успешны |
| VS2019 | 24 core/tool/application test executables | 24/24 успешны |
| VS2022 | 24 core/tool/application test executables | 24/24 успешны |
| VS2026 | 24 core/tool/application test executables | 24/24 успешны |
| WSL GCC | 24 CTest cases | 24/24 успешны |
| WSL Clang | 24 CTest cases | 24/24 успешны |
| WSL GCC ASan/UBSan | 24 CTest cases | 24/24 успешны |
| WSL Clang ASan/UBSan | 24 CTest cases | 24/24 успешны |

Итого: **258/258 successful invocations**. Дополнительно VS2022 Release успешно собрал `athena_bake` и прошёл CLI integration test. Real CLI дважды создаёт byte-identical release и debug packages во всех C++20 configurations. Conformance, stress и profiler корректно завершились; applications/tools-only build успешен. Manifest validator: 26 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer/null-byte guards `PASS`. `git diff --check` успешен.

### Связанные задачи

- Завершён пункт 2.3.
- Semantic DOM/CSS image не подменяется source packaging и реализуется в пункте 2.7; HTML/CSS parsing и rendering не объявляются завершёнными.
- Следующий пункт: 2.4, multi-document package, shared strings/styles/resources и cross-document IDs.


## 2026-12-20 — Этап 2.3 hosted verification

- Commit `d8eae4b`, GitHub Actions run `50549979310` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Deterministic writer, C++20 `athena_bake`, source manifests и debug-only source maps опубликованы; этап 2.3 завершён.


## 2026-12-20 — Этап 2.4: multi-document package и shared sources

### Реализовано

1. **Versioned document metadata.**
   - В optional ID space добавлены documents, document references и document sources (IDs 11–13). Старые records, header size и format MINOR сохранены.
   - 20-byte `athena_document_record_t` содержит name offset/size, stable 16-bit document ID, HTML source index, first source index/counts и bit flags.
   - 8-byte `athena_document_source_t` описывает document ID, local slot, global source index и kind.
   - 8-byte `athena_document_reference_t` описывает source/target document IDs, relation bit и source HTML index. Serialized pointers отсутствуют.

2. **Lookup APIs.**
   - `athena_package_document_find` выполняет binary lookup по canonical document IDs.
   - `athena_package_document_sources` проверяет точное совпадение document record и возвращает bounded direct subview общей mapping section без копирования.
   - `athena_package_document_navigate` выполняет binary lookup по source/target IDs и возвращает global HTML source index.
   - Unknown IDs, forged records и out-of-range subviews отклоняются; disabled loader сохраняет `NOT_COMPILED`/zero behavior.

3. **Multi-document manifest.**
   - Добавлены `document`, `default-document` и `reference` commands. Single-document input получает implicit scope без изменения прежнего `.athbake` формата.
   - Разрешены forward references. Duplicate documents, HTML и references, missing default/reference targets и documents без HTML отклоняются до создания output.
   - Global sources сортируются по unsigned UTF-8 path bytes, затем documents по имени; source/document remapping сохраняет корректность indices независимо от порядка declarations.
   - Source mappings canonical сортируются по document ID, HTML/CSS/resource rank и path; references — по source/target/relation. Default document выбирается по имени после canonical sort.

4. **Shared strings, styles и resources.**
   - Одинаковый logical source может использоваться несколькими documents и хранится один раз в global source manifest, source payload и debug maps.
   - Повторное использование в одном document отклоняется; использование разными documents является shared mapping, а не duplicate input.
   - Shared sources получают `ATHENA_SOURCE_FLAG_SHARED`; documents получают shared-style/resource bit flags. Default flag независим.
   - Document names intern в общий source string pool с relative offsets, включая повторное использование имени, совпадающего с source path.
   - Bounded budgets: 256 global sources/documents и 4096 mappings/references, явный memory resource, bounded vector growth.

5. **Tests и integrations.**
   - `000027_document_manifest`: C99 writer→two-read-loader round trip, binary document lookup, direct mapping subviews, directed navigation и forged-range rejection.
   - `000028_multi_document_cli`: два разных declaration orders дают byte-identical release/debug packages, shared CSS/resources, canonical IDs/default, forward/backward references и malformed-input rejection.
   - `000026_bake_cli` подтверждает backward compatibility single-document input; `000010_fixed_memory_resources` покрывает disabled document APIs.
   - Manifest содержит 28 cases. VS2013/2017 — 25 projects и 19 test executables; VS2019/2022/2026 — 34 projects и 26 test executables плюс `athena_bake`.
   - CMake, committed offline solutions, CLI help, README и binary package rules обновлены.

### Исправленные в ходе проверки

- Conditional enum return разделён на явные validation branches для MSVC C4244.
- Loop variable в reference serialization переименован для устранения MSVC C4456 shadowing.
- Повторные CLI tests после fixes успешны на WSL GCC/Clang и ASan/UBSan.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 19 executables | 76/76 успешны |
| VS2017 | 19 core executables | 19/19 успешны |
| VS2019 | 26 core/tool/application test executables | 26/26 успешны |
| VS2022 | 26 core/tool/application test executables | 26/26 успешны |
| VS2026 | 26 core/tool/application test executables | 26/26 успешны |
| WSL GCC | 26 CTest cases | 26/26 успешны |
| WSL Clang | 26 CTest cases | 26/26 успешны |
| WSL GCC ASan/UBSan | 26 CTest cases | 26/26 успешны |
| WSL Clang ASan/UBSan | 26 CTest cases | 26/26 успешны |

Итого: **277/277 successful invocations**. Дополнительно VS2022 Release успешно собрал baker и прошёл document manifest, single-document CLI и multi-document CLI tests. После финальных warning fixes оба затронутых CLI tests дополнительно прошли на всех четырёх WSL configurations. Conformance, stress и profiler корректно завершились; applications/tools-only build успешен. Manifest validator: 28 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer/null-byte guards `PASS`. `git diff --check` успешен.

### Связанные задачи

- Завершён пункт 2.4.
- Shared source relationships сформированы; semantic CSS tables, DOM и resource graph traversal относятся к следующим этапам и не объявляются реализованными.
- Следующий пункт: 2.5, embedded/external-baked/external-runtime resources, content IDs, cycles и callback I/O.


## 2026-12-20 — Этап 2.4 hosted verification

- Commit `01e3d49`, GitHub Actions run `50553526093` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Multi-document manifests, canonical IDs, shared sources и navigation lookup опубликованы; этап 2.4 завершён.


## 2026-12-20 — Этап 2.5: resource graph и external resource modes

### Реализовано

1. **Versioned resource records.**
   - Existing section 4 содержит 28-byte resource records: content ID, data offset/size, path size, source/resource indices, mode, target section, flags и dependency range.
   - Path offsets разрешаются через existing source manifest и не дублируются в resource records. Все indices — 16-bit, serialized pointers отсутствуют.
   - Dependency section 14 использует 8-byte records с source/target indices и `USES`/`PREFETCH` bit flags.
   - Content lookup section 15 использует 4-byte entries, canonical сортированные по content ID/resource index для binary search с deterministic collision order.
   - External-baked sidecar имеет 16-byte `ATHR` header с format version, resource count, payload size и reserved zero.

2. **Lookup и data APIs.**
   - `athena_resource_find` выполняет binary index lookup; `athena_resource_find_content` — binary content-ID lookup.
   - `athena_resource_dependencies` возвращает bounded direct subview и отклоняет forged records/ranges.
   - `athena_resource_data` возвращает embedded bytes без I/O и проверяет record identity, target section и диапазон. Raw source/string pools допускают compact arbitrary stride.
   - `athena_resource_read` проверяет path/source metadata и exact byte range, вызывает external callback только на выбранном caller I/O thread, отклоняет short reads и не вызывает callback для zero-length requests.
   - Disabled loader сохраняет zero/`NOT_COMPILED` behavior для всех resource APIs.

3. **Resource modes в `athena_bake`.**
   - `source <kind> [metadata|embedded|external-baked|external-runtime] <path>` выбирает storage независимо для каждого source.
   - Embedded sources размещаются в main payload один раз; metadata остаётся без обязательного payload, а debug maps сохраняют правильные target offsets.
   - External-baked sources читаются offline и записываются в deterministic `<output>.resources` sidecar с absolute offsets. Source maps указывают на sidecar, не дублируя bytes в main package.
   - External-runtime sources не читаются на bake machine. `size=<N>` задаёт допустимый runtime byte range; content ID равен zero, а logical path сохраняется для callback.
   - Package flags отражают external resources, runtime sources и prefetch requirements. Self-contained two-read loading сохраняется; external I/O имеет отдельный callback contract.

4. **Deterministic dependency graph.**
   - `depends <source> <target> [prefetch]` разрешает dependencies между HTML, CSS и resources, включая cross-document sources.
   - Duplicate source/target declarations объединяют relation bits, поэтому declaration order не влияет на output.
   - Edges canonical сортируются по source/target/relation; dependency ranges записываются в resource records.
   - Iterative Kahn cycle detection использует bounded arrays без рекурсии. Self-dependencies, missing targets и cycles отклоняются до создания main package или sidecar.
   - Main package и sidecar byte-identical при изменении порядка source/dependency declarations.

5. **Tests и integrations.**
   - `000029_resource_graph`: C99 writer→two-read-loader, index/content lookup, embedded data, dependency subviews, external-baked offsets, runtime callbacks и short-read rejection.
   - `000030_resource_cli`: реальные embedded/external-baked/external-runtime inputs, deterministic main/sidecar output, content lookup, dependency flags, debug maps, cycles и invalid modes/sizes.
   - `000010_fixed_memory_resources` дополнительно покрывает disabled resource APIs; multi-document tests учитывают embedded resource bytes в release packages.
   - Manifest содержит 30 cases. VS2013/2017 — 26 projects и 20 test executables; VS2019/2022/2026 — 36 projects и 28 test executables плюс `athena_bake`.
   - CMake, committed offline solutions, CLI help, README и resource rules обновлены.

### Исправленные в ходе проверки

- Source manifest/string buffers переведены с positional indices на section-ID lookup после добавления resource section, исключив неверное выделение памяти.
- Raw source/string validation допускает arbitrary compact stride вместо обязательного stride 1.
- Устранены VS2013 C4127 в sidecar size check и MSVC C4244 в resource mode selection.
- Enum/conditional casts и section allocation sizes проверены ASan/UBSan и native matrix.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 20 executables | 80/80 успешны |
| VS2017 | 20 core executables | 20/20 успешны |
| VS2019 | 28 core/tool/application test executables | 28/28 успешны |
| VS2022 | 28 core/tool/application test executables | 28/28 успешны |
| VS2026 | 28 core/tool/application test executables | 28/28 успешны |
| WSL GCC | 28 CTest cases | 28/28 успешны |
| WSL Clang | 28 CTest cases | 28/28 успешны |
| WSL GCC ASan/UBSan | 28 CTest cases | 28/28 успешны |
| WSL Clang ASan/UBSan | 28 CTest cases | 28/28 успешны |

Итого: **296/296 successful invocations**. Дополнительно VS2022 Release успешно собрал baker и прошёл resource graph и resource CLI tests. После финальных fixes resource tests повторно прошли на всех четырёх WSL configurations. Conformance, stress и profiler корректно завершились; applications/tools-only build успешен. Manifest validator: 30 cases, 36/36 Level 3 modules, 5/5 committed solutions, source/sanitizer/null-byte guards `PASS`. `git diff --check` успешен.

### Связанные задачи

- Завершён пункт 2.5.
- Resource metadata и callback graph реализованы; semantic DOM/CSS tables и layout/render snapshots относятся к следующим этапам.
- Следующий пункт: 2.6, compatibility suite, golden binaries, MAJOR/MINOR/PATCH, unknown flags/sections и offline migration policy.


## 2026-12-20 — Этап 2.5 follow-up: CRLF-safe resource CLI tests

- GitHub Actions run `50559570840` выявил failure только в MSVC Debug/Release; остальные 9/11 jobs успешны.
- CRLF-копия fixtures локально воспроизвела тот же `data_size` failure: assertions использовали LF-specific размеры `index.html` и `site.css`.
- Expected source sizes и debug offsets теперь вычисляются из фактических bytes входных файлов, поэтому LF и CRLF checkouts корректно проверяют одинаковую семантику без маскировки различий содержимого.
- Исходные LF fixtures и независимая CRLF-копия успешно проходят все resource CLI assertions, включая embedded offsets, source maps, dependency metadata и callbacks.
- После исправления вся обязательная Visual Studio matrix снова завершена: **296/296** запусков. Resource graph и resource CLI tests также успешны на всех четырёх WSL configurations и в VS2022 Release.


## 2026-12-20 — Этап 2.5 hosted verification

- Functional resource graph commit: `3f96496`; CRLF compatibility fix: `4321d72`.
- GitHub Actions run `50560796494` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- MSVC Debug и Release, ранее упавшие из-за LF-specific assertions, теперь успешно выполняют resource CLI tests.
- Этап 2.5 завершён и опубликован.


## 2026-12-20 — Этап 2.6: compatibility suite и pinned golden

### Реализовано

1. **Проверяемый golden package.**
   - Добавлен `tests/cases/000031_compatibility/golden/single-document-v1.athb`, созданный реальным `athena_bake` из `tests/cases/000026_bake_cli/input/release.athbake` и исходных HTML/CSS.
   - Зафиксированы 384 bytes и FNV-1a `0x0A6184C2`. Golden содержит format `1.1.0`, serialization ABI 1, directory version 1, шесть sections и один default document.
   - `golden/manifest.txt` хранит размер, content ID, versions и путь к исходному manifest. `tools/check_manifests.py` проверяет каждое поле, magic, фактические bytes и source path без перезаписи fixture.
   - `.gitattributes` закрепляет LF для byte-sensitive HTML/CSS inputs и binary mode для golden, поэтому platform checkout policy не меняет воспроизводимый output.

2. **MAJOR/MINOR/PATCH, ABI и directory compatibility.**
   - `000031_compatibility` загружает один и тот же committed golden через C99 API ровно двумя sequential read callbacks в финальный caller buffer. Проверяются original payload pointer, versions, section count, document/resource lookup и фактические callback counts.
   - Текущий format, backward MINOR 0 для пустого package и более новый PATCH принимаются. Empty package завершается после header read.
   - Future MAJOR, MINOR и directory version отклоняются с `ATHENA_STATUS_UNSUPPORTED_FORMAT`; incompatible serialization ABI возвращает `ATHENA_STATUS_UNSUPPORTED_ABI` после одного header read. Для каждого случая проверяются и package read count, и callback count.
   - Invalid header size, unknown optional/required feature words и boundary directory sizes добавлены в version matrix. Превышение 65 535 directory bytes / 2 730 sections возвращает `ATHENA_STATUS_UNSUPPORTED_FORMAT` вместо усечения 16-bit directory size.
   - `athena_package_directory_validate` и `athena_bake_measure` используют общие публичные limits `ATHENA_PACKAGE_DIRECTORY_MAX_BYTES`/`ATHENA_PACKAGE_MAX_SECTIONS`.

3. **Unknown sections и feature bits.**
   - `000032_unknown_sections` выполняет одинаковые проверки в C++11 и C++20 consumers, включая two-read golden loading и доступ к document/resource records.
   - Unknown optional section ID и optional flag bits не блокируют загрузку. Known sections остаются доступными через direct lookup, optional bytes не интерпретируются.
   - Unknown required section отклоняется после payload read с `ATHENA_STATUS_UNSUPPORTED_SECTION`; unknown required feature отклоняется после header read с `ATHENA_STATUS_NOT_COMPILED`.
   - Writer отклоняет unknown required section до serialization. Future MINOR и optional feature loads также проверяют точное число read calls.

4. **Reproducible rebuild и migration policy.**
   - `000033_golden_rebuild` дважды вызывает реальный C++20 CLI в независимые output paths. Каждый result обязан побайтно совпасть с committed golden и иметь тот же FNV-1a.
   - `docs/binary-format.md` документирует 64-byte header, 24-byte records, relative offsets, all current section IDs, version semantics и read contracts.
   - Runtime migration incompatible MAJOR запрещена. Для неё требуется offline converter или rebake из сохранённых sources с последующим review нового golden и compatibility/rendering tests.
   - Compatible MINOR extensions используют новые optional IDs, parallel sections и operations. Existing IDs, record strides и semantics неизвестных required flags не переопределяются; incompatible layout/semantic change требует MAJOR.

5. **Build integrations и C++20 correctness.**
   - Добавлены targets `athena_compatibility_smoke`, `athena_unknown_sections_cpp11_smoke`, `athena_unknown_sections_cpp20_smoke` и `athena_golden_rebuild_smoke`, включая real `athena_bake` dependency и аргументы golden/source/work paths.
   - Committed offline solutions перегенерированы: VS2013/2017 содержат 28 projects и 22 test executables; VS2019/2022/2026 — 40 projects и 32 test executables.
   - Для MSVC C++20 добавлен `/Zc:__cplusplus` в CMake и native generator вместе с существующими `/std:c++20` и `/utf-8`. Это устраняет неверную C++11 метку C++20 consumer и обеспечивает корректные language-version checks.
   - README, test manifest, CI validation description и development rules обновлены. Каждый новый numbered case содержит English README с inputs, expected behavior, pass criteria и run commands.

### Исправленные в ходе проверки

- Добавлен `_CRT_SECURE_NO_WARNINGS` в file-based C99/C++ tests для MSVC v120 `/W4 /WX`; полная VS2013 matrix повторена после исправления.
- Header rejection tests усилены реальными `athena_package_load` calls и точными read counts вместо проверки только standalone validator.
- Native C++20 projects получили conforming `__cplusplus` mode; affected modern IDE matrix и Release configuration повторены после изменения generator. C++20 unknown-section consumer теперь корректно печатает `(C++20)`.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 22 executables | 88/88 успешны |
| VS2017 | 22 core executables | 22/22 успешны |
| VS2019 | 32 core/tool/application test executables | 32/32 успешны |
| VS2022 | 32 core/tool/application test executables | 32/32 успешны |
| VS2026 | 32 core/tool/application test executables | 32/32 успешны |
| WSL GCC | 32 CTest cases | 32/32 успешны |
| WSL Clang | 32 CTest cases | 32/32 успешны |
| WSL GCC ASan/UBSan | 32 CTest cases | 32/32 успешны |
| WSL Clang ASan/UBSan | 32 CTest cases | 32/32 успешны |

Итого: **334/334 successful invocations**. После усиления read-count assertions вся WSL matrix и VS2013 повторены; после добавления `/Zc:__cplusplus` VS2019/2022/2026 повторены полностью. VS2022 native Release и отдельная CMake Release-сборка успешно выполнили compatibility, C++11/C++20 unknown-section и два byte-identical golden rebuild tests. Conformance, stress и profiler корректно завершились; applications/tools-only build успешен. Manifest validator: 33 cases, 36/36 Level 3 modules, 5/5 committed solutions, golden size/content ID/versions, source/sanitizer/null-byte guards `PASS`. `git diff --check` успешен.

### Связанные задачи

- Завершён пункт 2.6.
- Совместимость подтверждена на существующем binary/package layer; semantic DOM, interned strings и CSS tables относятся к следующему пункту.
- Следующий пункт: 2.7, semantic image, linear DOM, CSS tables и lookup acceleration без runtime DOM construction.


## 2026-12-20 — Этап 2.6 hosted verification

- Functional compatibility commit: `ab6ded9`.
- GitHub Actions run `50564460994` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Hosted MSVC Debug/Release подтвердили LF-pinned golden rebuild, version/read-count matrix и C++20 unknown-section behavior.
- Compatibility suite, deterministic golden и documented offline migration policy опубликованы; этап 2.6 завершён.


## 2026-12-20 — Этап 2.7: semantic image и offline DOM/CSS tables

### Реализовано

1. **Versioned semantic representation.**
   - Добавлены `ATHENA_SEMANTIC_ENABLED`, stable feature bit 25 и opt-in `athena_bake --semantic`. Runtime generation не включается из одного наличия compiled flag.
   - Existing format `1.1.0`, 64-byte header, section strides и прежний golden не изменены. Semantic sections используют optional flags; required feature bitmap позволяет старому reader корректно отклонить неизвестную обязательную возможность.
   - DOM/CSS/string pool используют section IDs 1–3. Добавлены optional IDs 16–22 для string table, attributes, selector parts, declarations, CSS lookup, ID lookup и class names.
   - Зафиксированы record layouts: 8-byte interned strings, 24-byte nodes, 8-byte attributes/declarations/CSS lookups, 16-byte rules/selector parts, 4-byte ID lookups и 2-byte class IDs. Все indices 16-bit; pool offsets 32-bit, serialized pointers отсутствуют.

2. **Linear DOM и interned strings.**
   - Каждый HTML source получает document root; nodes каждого document хранятся contiguous preorder с parent/first-child/next/previous-sibling и exclusive `subtree_end`.
   - Attributes хранятся contiguous per node и canonical сортируются по folded name. Duplicate folded names отклоняются. ID lookup сортируется по string ID/node index и использует binary search.
   - String table лексикографически отсортирована по unsigned UTF-8 bytes и не содержит дубликатов. Общие HTML/CSS strings реально переиспользуют один ID, включая `card` в HTML class attribute и CSS class lookup.
   - Builder сохраняет stable temporary IDs во время interning и выполняет одну финальную remap-перестановку, поэтому сортировка string table не повреждает semantic links.

3. **Validated allocation-free runtime API.**
   - `athena_semantic_open` создаёт caller-owned view из direct section spans и один раз проверяет string offsets/UTF-8/uniqueness, document/source links, tree links/subtree ranges, attributes/IDs, CSS ranges/classes/lookups, reserved fields и normalized names.
   - Повреждённые records возвращают `ATHENA_STATUS_UNSUPPORTED_FORMAT`; отсутствие required semantic feature возвращает `ATHENA_STATUS_UNSUPPORTED_FEATURE`; отсутствие compiled support — `ATHENA_STATUS_NOT_COMPILED`.
   - String, document-root, attribute, ID и CSS lookups используют binary search. Tag/attribute lookup складирует только входное ASCII name; IDs/classes и exact string lookup case-sensitive.
   - `athena_dom_subtree`, `athena_css_selector_parts` и `athena_css_declarations` возвращают bounded direct ranges за constant time после validation. Рекурсии, hidden allocations, runtime parsing и pointer fixups отсутствуют.

4. **Offline HTML/CSS semantic builder.**
   - Итеративный HTML stack глубиной 256 строит linear DOM без рекурсии. Поддержаны explicit nested elements, void elements, comments/doctypes, quoted/unquoted attributes, named predefined entities и numeric character references.
   - CSS builder сохраняет type/universal/ID/class/descendant parts, class-name table, selector source text, declarations, raw values, `IMPORTANT` и `CUSTOM_PROPERTY` flags. Non-custom names нормализуются, custom property case сохраняется.
   - Values корректно разбираются по delimiters с учётом quotes, escapes, comments и независимых parentheses/brackets counters. Mismatched, unterminated и unsupported input отклоняется без partial output.
   - Multi-document packages сохраняют один shared CSS source и общие semantic strings. Canonical source/section/attribute/class/lookup ordering обеспечивает byte-identical output при reverse declaration order.
   - Bounded limits документированы: 65 535 records/table и 65 535 pooled string bytes в этом этапе; превышение не усекается и возвращает status. Большие streaming windows относятся к следующему этапу.

5. **Tests, fixtures и integrations.**
   - `000034_semantic_image`: pinned 2 624-byte package, FNV-1a `0x9AD323B7`, два document roots, 34 nodes, 12 attributes, 45 unique strings, 4 rules, 7 selector parts, 5 declarations, 7 CSS lookups, 3 IDs и 3 class entries.
   - C99/C++11/C++20 consumers проверяют two reads, decoded text (`Alpha & β`, `Semantic & lookup`), case-folded attributes, case-sensitive IDs/classes, descendant parts, important declarations, custom properties и shared string IDs.
   - C99 malformed tests изменяют subtree/string records, проверяют отказ и восстанавливают исходные bytes. `000010_fixed_memory_resources` дополнительно покрывает disabled semantic feature.
   - `000035_semantic_cli`: два repeated rebuild и reverse-order rebuild побайтно совпадают с semantic golden; mismatched HTML, duplicate attributes, unsupported selectors, unterminated values и mismatched brackets отклоняются без output.
   - Добавлены targets `athena_semantic_smoke`, `athena_semantic_cpp11_smoke`, `athena_semantic_cpp20_smoke` и `athena_semantic_bake_smoke`. Manifest содержит 35 cases и 36 CTest invocations.
   - Committed solutions перегенерированы: VS2013/2017 — 30 projects/24 test executables, VS2019/2022/2026 — 44 projects/36 test executables.
   - `tools/check_manifests.py` проверяет оба golden, включая exact size/content ID/format versions. `docs/semantic-image.md`, binary-format documentation, README и development rules синхронизированы с реализацией.

### Исправленные в ходе проверки

- CSS identifier больше не поглощает declaration colon, сохраняя namespace-like HTML names отдельным grammar path.
- Folded binary lookup сравнивает normalized input с lowercase stored names без нарушения порядка общей string table. HTML/CSS non-custom names дополнительно валидируются как lowercase.
- Устранены empty-pool pointer arithmetic, rollback error и sibling subtree boundary errors; malformed tests проверяют эти invariants.
- Для disabled semantic configurations unused helper исключён preprocessor guard; `sources` value-initialized для VS2013 static analysis.
- 32-bit binary-search positions явно преобразуются в bounded 16-bit vector indices после range checks, устраняя MSVC C4244.
- CSS parentheses и brackets отслеживаются независимо; добавлен regression для mismatched closing types.


### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 24 executables | 96/96 успешны |
| VS2017 | 24 core executables | 24/24 успешны |
| VS2019 | 36 core/tool/application test executables | 36/36 успешны |
| VS2022 | 36 core/tool/application test executables | 36/36 успешны |
| VS2026 | 36 core/tool/application test executables | 36/36 успешны |
| WSL GCC | 36 CTest cases | 36/36 успешны |
| WSL Clang | 36 CTest cases | 36/36 успешны |
| WSL GCC ASan/UBSan | 36 CTest cases | 36/36 успешны |
| WSL Clang ASan/UBSan | 36 CTest cases | 36/36 успешны |

Итого: **372/372 successful invocations**. Полная VS2022 CMake Release-матрица дополнительно завершила **36/36** tests. VS2013/2017 повторены после финальных assertions; VS2019/2022/2026 — после portability и CSS bracket fixes. Conformance, stress и profiler корректно завершились; applications/tools-only build успешен. Прежний 384-byte golden и новый 2 624-byte semantic golden побайтно воспроизводятся. Manifest validator: 35 cases, 36/36 Level 3 modules, 5/5 committed solutions, оба golden, source/sanitizer/null-byte guards `PASS`. `git diff --check` успешен.

### Связанные задачи

- Завершён пункт 2.7.
- Semantic source tables готовы для следующих HTML/CSS/rendering этапов; полный HTML tree construction, cascade, layout и paint здесь не объявляются.
- Следующий пункт: 2.8, bounded CPU streaming semantic chunks, prefetch/cancellation и resident windows.


## 2026-12-20 — Этап 2.7 hosted verification

- Functional semantic-image commit: `71bbf7b`.
- GitHub Actions run `50607638659` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Hosted MSVC подтвердил C++20 consumers, deterministic two-document semantic rebuild и отклонение malformed inputs. Windows/Linux/macOS проверили оба golden и 36 CTest invocations.
- Linear DOM, interned strings, CSS source tables, binary lookup и offline semantic generation опубликованы; этап 2.7 завершён.


## 2026-12-20 — Этап 2.8: bounded semantic CPU streaming

### Реализовано

1. **External chunk directory и ATCH sidecar.**
   - Добавлены `ATHENA_SEMANTIC_STREAM_ENABLED`, stable feature bit 26, `athena_bake --semantic-stream` и `--chunk-bytes N`. Compile-time и runtime generation выбираются независимо.
   - Sidecar начинается с 16-byte `ATCH` header: version, 16-bit chunk count, 32-bit payload size и zero reserved field.
   - Section 23 содержит 16-byte chunk records: absolute 32-bit offset/size, 16-bit section/first-record/count/flags. Chunk ID — canonical zero-based directory index.
   - External semantic sections сохраняют absolute sidecar offsets. Generic section view возвращает `ATHENA_STATUS_UNSUPPORTED_FEATURE` вместо преобразования external offset в невалидный main-payload pointer.
   - Writer получил отдельный external path: offset сохраняется, inline data pointer не требуется, main payload не увеличивается. Inline sections и прежние golden сохраняют byte-identical layout.
   - Raw string chunks используют uniform compact stride и deterministic zero padding. `size % stride == 0` и complete sidecar coverage сохраняются, но range APIs не возвращают padding как string data.

2. **Validated caller-owned stream sessions.**
   - `athena_semantic_stream_open` проверяет `ATCH` header/actual size, feature bits, directory ordering, full section coverage, record boundaries, counts, alignments, ranges и max chunk bytes до инициализации CPU state. Sidecar payload при open не читается.
   - `athena_semantic_stream_config_t` самодостаточен и не зависит от порядка CPU declarations. `athena_semantic_stream_layout` включает session metadata, CPU state, fixed payload slots и double-buffered scratch.
   - Acquire/prefetch используют binary lookup по section/record или chunk ID. До готовности возвращается `PENDING`; при исчерпании slots/leases — `BUSY`; нет ожиданий или hidden allocations.
   - Fixed-slot enqueue добавлен в CPU stream primitives: exact slot резервируется до release/cancel, что предотвращает неконтролируемую перезапись resident data.
   - Session хранит максимум 32 fixed entries с atomic states. Empty slots выбираются до LRU eviction; resident entries с нулевыми leases вытесняются по age, pending и leased entries не вытесняются.
   - Каждый slot имеет независимую nonzero 16-bit generation, продвигаемую при reset/reuse. Это исключает collision разных CPU request generations и делает stale views недействительными.

3. **I/O publication, ranges и cancellation.**
   - `athena_semantic_stream_pump_io` вызывает callbacks только на выбранном I/O thread и публикует ready payload как resident views. `athena_cpu_stream_release_request` освобождает CPU request, но slot memory остаётся под контролем lease/eviction policy.
   - Acquire incrementирует lease; `release_view` проверяет slot, generation, pointer, coverage и range ownership. Занятые entries нельзя evict/cancel. Read-ahead ограничен slot count и не создаёт очередь роста памяти.
   - Sequential ranges пересекают произвольное число chunks, запрашивая только текущий byte range. Одна active range на session; повторный start и next с незакрытым view возвращают `BUSY`, `END_OF_STREAM` доступен после последнего release.
   - Pending cancellation помечает entry и использует generation-safe CPU cancellation. In-flight callback память не переиспользуется до выхода callback. Failed/truncated reads возвращают `ATHENA_STATUS_IO_ERROR` и допускают retry без slot leak.
   - `range_cancel` снимает range ownership. `athena_semantic_stream_release` требует завершения I/O, закрытия range и освобождения всех views. Runtime-disabled stream возвращает `ATHENA_STATUS_INVALID_STATE`; compile-disabled — `ATHENA_STATUS_NOT_COMPILED`.

4. **Deterministic baker integration.**
   - Streamed semantic sections сериализуются в один contiguous sidecar buffer с header, а directory остаётся в основном package. Main payload хранит только metadata/directories.
   - Fixed-record chunks не пересекают record boundaries. Raw ranges используют compact stride и deterministic padding; section offsets выравниваются перед записью.
   - `--semantic-stream` создаёт `<output>.chunks`; обычный `--semantic` сохраняет inline representation и удаляет stale sidecar. Обычный source-only и прежний semantic golden не изменились.
   - Invalid chunk sizes 0, 65 536 и values меньше record stride отклоняются без output. Alternate sizes 128/256 и reverse-order manifests воспроизводимы.

5. **Tests и integrations.**
   - `000036_semantic_stream`: C99/C++11/C++20 tests реальных acquire/prefetch/pump/release, priority/out-of-order completion, leases/LRU, read-ahead, concurrent sessions, failed/short reads и in-flight cancellation из I/O callback.
   - DOM range 816 bytes проходит четыре chunks и совпадает с inline records; string range 305 bytes проходит два raw chunks и совпадает с inline pool без padding.
   - `000037_semantic_stream_cli`: repeated/reverse-order main+sidecar rebuild, alternate chunk sizes, inline golden compatibility, stale sidecar removal и invalid-size rejection.
   - Stream golden: main 1 024 bytes/FNV-1a `0xA6ACFF83`, sidecar 1 886 bytes/FNV-1a `0xE1BF0E30`, 15 chunks. Validator проверяет оба hash, header version, payload size и chunk count.
   - `000010_fixed_memory_resources` дополнительно проверяет disabled semantic stream layout/open.
   - Manifest содержит 37 cases/40 CTest invocations. VS2013/2017 — 32 projects/26 test executables, VS2019/2022/2026 — 48 projects/40 test executables.
   - `docs/semantic-streaming.md`, binary-format docs, README, offline solutions и development rules синхронизированы с фактическим API.

### Исправленные в ходе проверки

- Raw chunks приведены к одному computed stride; исправлены padding, section coverage и arbitrary raw-stride validation.
- External sections отделены от main-payload ranges и inline writer copies.
- Исправлены range completion statuses: повторный start `BUSY`, unreleased final view `BUSY`, после release возвращается `END_OF_STREAM`.
- Добавлена независимая slot generation после обнаружения collision CPU request-local generations при cancellation/reuse.
- Свободные slots получают приоритет над eviction; active leases блокируют eviction/cancel. Чужой range handle возвращает `INVALID_STATE` и не сбрасывает активный range сессии.
- Устранены VS2013 constant-truncation warnings и ограничение `std::atomic<const uint8_t*>`: payload pointer хранится как `uintptr_t`.
- Strict C99 typedef duplication устранено; disabled-feature helpers не создают unused-function warnings.


### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 26 executables | 104/104 успешны |
| VS2017 | 26 core executables | 26/26 успешны |
| VS2019 | 40 core/tool/application test executables | 40/40 успешны |
| VS2022 | 40 core/tool/application test executables | 40/40 успешны |
| VS2026 | 40 core/tool/application test executables | 40/40 успешны |
| WSL GCC | 40 CTest cases | 40/40 успешны |
| WSL Clang | 40 CTest cases | 40/40 успешны |
| WSL GCC ASan/UBSan | 40 CTest cases | 40/40 успешны |
| WSL Clang ASan/UBSan | 40 CTest cases | 40/40 успешны |

Итого: **410/410 successful invocations**. Полная VS2022 CMake Release-матрица дополнительно завершила **40/40** tests. После range-handle regression первая sanitizer-сборка содержала предыдущий implementation и была повторена на согласованных исходниках: все четыре WSL configurations прошли полную матрицу. Conformance, stress и profiler корректно завершились; applications/tools-only build успешен. Existing inline golden, streamed main и ATCH sidecar побайтно воспроизводятся. Manifest validator: 37 cases, 36/36 Level 3 modules, 5/5 committed solutions, оба inline golden, streamed sidecar, source/sanitizer/null-byte guards `PASS`. `git diff --check` успешен.

### Связанные задачи

- Завершён пункт 2.8.
- CPU streaming для semantic chunks, bounded resident windows, prefetch/range reads и generation-safe cancellation опубликован в локальной матрице и ожидает hosted verification.
- Следующий пункт: 3.1, минимальный HTML/CSS rendering slice с block/inline layout и UTF-8 text.


## 2026-12-20 — Этап 2.8 hosted verification

- Functional semantic CPU streaming commit: `2e0ff9a`.
- GitHub Actions run `50618837682` завершился `completed / success`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Hosted платформы подтвердили C99/C++11/C++20 stream APIs, deterministic main+sidecar rebuild, bounded residency, range reads и cancellation behavior.
- Semantic chunk directory, bounded CPU streaming и generation-safe resident windows опубликованы; этап 2.8 завершён.


## 2026-12-20 — Этап 3.1: deterministic offline basic layout

### Реализовано

1. **Versioned layout representation.**
   - Добавлены `ATHENA_LAYOUT_ENABLED`, stable feature bit 27 и независимые `athena_bake --layout`, `--viewport WxH`, `--font-size N`. Два последних флага включают layout generation явно; defaults — 640×480 и 16 px.
   - Basic layout sections 5/24/25/26 хранят preorder boxes, text runs, glyph records и environment profile с strides 72/28/16/16 bytes. `ATHENA_LAYOUT_IMAGE_VERSION=1`, `ATHENA_LAYOUT_PROFILE_BASIC=1`; старые section IDs и record strides не изменены.
   - Boxes/text/glyphs содержат float coordinates, RGBA8 colors, 16-bit indices/counts и zero reserved fields. 32-bit values остаются только в Unicode codepoints и section offsets; serialized pointers отсутствуют.
   - Environment содержит собственные version/profile/viewport/base-font fields. Package environment profile устанавливается в basic ID, а `athena_layout_open` выполняет exact match без runtime relayout.

2. **Offline bounded cascade и block/inline builder.**
   - Реализованы `html/head/body/div/span/p`, default block/inline/none behavior, скрытие head subtree и явный `display:none`. Traversal использует iterative frames глубиной 256, рекурсии нет.
   - Поддержаны type/ID/class/descendant selectors, candidate lookup, полная дедупликация rule IDs, `!important`, specificity и source order. Color/font-size наследуются от ближайшего displayed ancestor.
   - Поддержаны width auto/px/percent, height auto/px, padding/margin с 1–4 px values, color/background/background-color и font-size. RGBA покрывает bounded named colors, short/long hex и alpha.
   - Реализованы sibling margin collapsing, auto-height line accounting, inline continuation на одной строке и boundary whitespace. Hidden elements не создают boxes/runs/glyphs.
   - Current basic profile ограничен одним document root и inline semantic sections. Multi-root и `--layout --semantic-stream` отклоняются до output; новые snapshot/streaming profiles остаются расширениями без изменения текущих records.

3. **UTF-8 text records и deterministic wrapping.**
   - UTF-8 декодируется offline с отклонением malformed sequences. HTML whitespace схлопывается, включая пробелы на границах inline elements.
   - Каждый codepoint получает deterministic `font_size / 2` advance и float position. Это precomputed codepoint geometry, а не HarfBuzz shaping или platform font output.
   - Words переносятся на новую строку по доступной ширине; первый glyph перенесённого слова получает `ATHENA_LAYOUT_GLYPH_LINE_BREAK`. Пробелы имеют `WHITESPACE`, codepoints выше ASCII 126 — `FALLBACK`.
   - Repeated/reverse-order manifests создают byte-identical package. Старые source-only/semantic/stream goldens не получают новых sections или feature bits.

4. **Validated allocation-free C99 API.**
   - `athena_layout_open`, `athena_layout_box`, `athena_layout_text` и `athena_layout_glyphs` возвращают copies/direct views без allocations, parsing, layout, shaping, pointer fixups или recursive traversals.
   - Validation проверяет section/profile shape, root/preorder node order, parent subtree/text containment, font bounds, finite coordinates, nonnegative size/padding, DOM/text ownership, complete contiguous glyph coverage и Unicode/flag ranges.
   - Ошибки среды возвращают `PROFILE_MISMATCH`; повреждённые ranges — `UNSUPPORTED_FORMAT` с zeroed image; missing feature — `UNSUPPORTED_FEATURE`; compile-disabled API — `NOT_COMPILED` или zero для lookup.
   - Image и direct views привязаны к lifetime package payload. Mutable globals, runtime caches и hidden state не добавлялись.

5. **Golden, tests и offline integrations.**
   - `000038_layout_image` фиксирует 4 928 bytes/FNV-1a `0xC45F0AC3`, 6 boxes, 23 text runs, 66 glyphs, viewport 640×480, base font 16. Проверены geometry, colors, cascade/inheritance, hidden nodes, inline spaces, β fallback и wrapping на y=86.
   - C99/C++11/C++20 consumers используют общий assertion set. C++20 дополнительно проверяет `ATHENA_TEXT`/`char8_t`; disabled feature checks добавлены в `000010_fixed_memory_resources`.
   - `000039_layout_cli` выполняет два repeated rebuild и reverse-order rebuild через реальный baker, открывает viewport/font-size variants через two reads и проверяет отказ на unsupported values, malformed UTF-8, bad arguments, streamed layout и multi-root input без partial output.
   - Manifest содержит 39 cases/44 CTest invocations. VS2013/2017 — 34 projects/28 test executables, VS2019/2022/2026 — 52 projects/44 test executables; добавлены stable GUIDs 49–52 и committed `.sln/.vcxproj`.
   - `tools/check_manifests.py` проверяет layout golden hash/size, strides/counts и environment fields вместе со всеми прежними goldens. `docs/layout-image.md`, binary-format docs, README, rules и test README синхронизированы.

### Исправленные в ходе проверки

- Inline box теперь начинается от parent cursor, а закрытие inline не создаёт ложный новый line box. Boundary whitespace сохраняется в предыдущем text run с корректным inherited color.
- Auto-height блока учитывает последнюю строку текста; trailing child margin обрабатывается по документированному basic profile. Sibling paragraphs получают корректный collapsed margin.
- Color/font-size наследуются, а не сбрасываются на default у каждого nested element.
- Исправлены short `#RGB/#RGBA` channels, включая видимый `#2020 → 0x22002200` regression. Numeric parsing отклоняет NaN/overflow, dimension kind использует `uint8_t` без MSVC narrowing warning.
- Candidate-rule allocation failures пробрасываются через `athena_status_t` вместо молчаливого пропуска CSS rules.
- VS2013 verifier теперь разделяет solution directory и фиксированный `build/ide/vs13/out` executable directory, поэтому committed/custom solutions запускают правильные binaries. Добавлен явный four-configuration success marker.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 28 executables | 112/112 успешны |
| VS2017 | 28 core executables | 28/28 успешны |
| VS2019 | 44 core/tool/application test executables | 44/44 успешны |
| VS2022 | 44 core/tool/application test executables | 44/44 успешны |
| VS2026 | 44 core/tool/application test executables | 44/44 успешны |
| WSL GCC | 44 CTest cases | 44/44 успешны |
| WSL Clang | 44 CTest cases | 44/44 успешны |
| WSL GCC ASan/UBSan | 44 CTest cases | 44/44 успешны |
| WSL Clang ASan/UBSan | 44 CTest cases | 44/44 успешны |

Итого основной матрицы: **448/448 successful invocations**. Полная VS2022 CMake Release-матрица дополнительно завершила **44/44** tests. Все три inline golden и streamed sidecar сохранены или воспроизведены побайтно. Manifest validator подтвердил 39 cases, 36/36 Level 3 modules, 5/5 solutions и source/sanitizer guards. `generate_committed.bat` успешно воспроизвёл все решения; `git diff --check` успешен.

### Связанные задачи

- Реализация пункта 3.1 завершена локально; hosted CI проверяется по SHA functional commit и фиксируется отдельной записью.
- Basic layout не объявляет полный HTML/CSS conformance, browser pixel comparison, font shaping, paint или GPU backend. Следующий пункт — 3.2, display list и batching.


## 2026-12-20 — Этап 3.1 hosted verification

- Functional basic-layout commit: `468a4f9`.
- GitHub Actions run `50632055449` завершился `completed / success` для точного SHA `468a4f930cafad1649bcece32dbddfffe8171663`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Hosted платформы подтвердили C99/C++11/C++20 layout consumers, two-read image loading, deterministic repeated/reverse-order rebuild, environment variants, malformed-input rejection и сохранение прежних golden.
- Versioned boxes/text runs/glyph records, bounded offline cascade/layout и validation-only C99 APIs опубликованы; этап 3.1 завершён.


## 2026-12-20 — Этап 3.2: deterministic display list и batching

### Реализовано

1. **Versioned frame packet и compile/runtime selection.**
   - Добавлены `ATHENA_PAINT_ENABLED`, stable feature bit 28 и независимый `athena_bake --paint`. Flag включает semantic/layout generation; `--layout` сам по себе paint sections не создаёт.
   - `PAINT` section 6 содержит 32-byte rect/text/image commands, `PAINT_BATCHES` section 27 — 12-byte batch records, `PAINT_CLIPS` section 28 — 24-byte clip records. `ATHENA_PAINT_FRAME_VERSION=1`; прежние IDs, strides и goldens не изменены.
   - Commands хранят float geometry, RGBA8 color и 16-bit source/box/clip links. Text source ссылается на готовый text run, image source — на resource graph index, rect source — invalid. Дублирования glyph records нет.
   - Frame содержит validated basic layout image и direct command/batch/clip views. Package получает render-ready-after-resources flag; external resource bytes не читаются при открытии paint.

2. **Offline paint order и maximal consecutive batching.**
   - Box background/image events и text events объединяются по DOM preorder в одном линейном проходе. Source paint order сохраняется, никакой reorder ради уменьшения batches не выполняется.
   - Каждый batch — maximal consecutive run с одинаковыми pipeline/atlas/clip/blend. Current blend — alpha, atlas page равен resource index; позднейший atlas allocator не подменяется фиктивной texture.
   - Команды покрываются ровно один раз. Runtime validation отклоняет gaps, overlaps, empty batches и соседние batches с одинаковым ключом.
   - Fixture содержит две последовательные image commands с одним resource и одну с другим: первая пара образует один batch, вторая resource создаёт отдельный batch.

3. **Background images и resource ownership.**
   - Offline layout cascade сохраняет `background-image` requests с приоритетом/specificity/source order. `background-image:none` и `background` color shorthand очищают image request.
   - Bounded parser поддерживает quoted/unquoted `url(...)` с surrounding whitespace и сопоставляет exact normalized logical path с `ATHENA_SOURCE_KIND_RESOURCE`. Missing/malformed paths возвращают error без output.
   - Runtime image validation проверяет resource index, source manifest и resource kind без decoding/upload/external I/O. Embedded/external modes сохраняют единый resource-reference contract.

4. **Nested clips и paint validation APIs.**
   - `overflow:hidden` создаёт clip requests, `overflow:visible` сбрасывает их. Clips вычисляются в общем preorder-проходе: ближайший clipped ancestor, parent index, depth и пересечённый float rect. Zero-size intersection допускается.
   - Commands получают ближайший clip владельца, включая отсутствие clip. Clip geometry сохраняется отдельно от исходной geometry commands для последующего scissor backend.
   - `athena_paint_open` проверяет profile, sections, box ownership, colors/geometry, text/resource links, complete maximal batch coverage, clip parent/depth/intersection и nearest-clip assignment через binary lookup и итеративный parent walk.
   - `athena_paint_command`, `athena_paint_batch`, `athena_paint_clip`, `athena_paint_commands` и `athena_paint_glyphs` возвращают copies/direct bounded views. Runtime painting, batching, allocations, pointer fixups и рекурсивные traversals отсутствуют. Disabled APIs возвращают `NOT_COMPILED` или zero.

5. **Golden, numbered tests и integrations.**
   - `000040_paint_frame` фиксирует 5 504 bytes/FNV-1a `0x79B5E5E0`, 15 commands, 7 batches и 2 clips. C99/C++11/C++20 consumers проверяют каждую command/batch, glyph subviews, resource indices, nested zero-height clip, profile mismatch и malformed records с восстановлением bytes.
   - `000041_paint_cli` проверяет repeated/reverse-order rebuild через реальный baker, viewport/font-size variant, отсутствие paint в layout-only package и отказ на missing resource, malformed URL, invalid overflow и streamed paint без partial output.
   - Disabled paint lookups добавлены в `000010_fixed_memory_resources`; C++20 consumer дополнительно проверяет `ATHENA_TEXT`/`char8_t`.
   - Manifest содержит 41 case/48 CTest invocations. VS2013/2017 — 36 projects/30 test executables, VS2019/2022/2026 — 56 projects/48 test executables; добавлены stable GUIDs 53–56 и committed solutions.
   - `docs/paint-frame.md`, binary-format docs, README, rules, native verification и golden metadata validator синхронизированы. Validator проверяет paint hash/size, section versions/strides/counts и nested clip geometry.

### Исправленные в ходе проверки

- Clip inheritance перенесён в общий preorder-проход: сначала обрабатывается parent clip, затем он назначается children и пересекается с собственным clip. Устранено ложное отсутствие clip у text/image descendants.
- Runtime validation теперь требует точный ближайший clip и корректный parent, а не только допустимость указанного clip. Duplicate adjacent batch keys отклоняются.
- Устранены использование неинициализированного text record при malformed source index и MSVC warning для previous batch record; initialization совместима с VS2013–VS2026.
- ASan/UBSan выявил `stack-use-after-return` в CLI helper: frame ссылался на локальные package/bytes. Caller теперь владеет package и aligned storage на всё время использования frame, в соответствии с library lifetime contract.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 30 executables | 120/120 успешны |
| VS2017 | 30 core executables | 30/30 успешны |
| VS2019 | 48 core/tool/application test executables | 48/48 успешны |
| VS2022 | 48 core/tool/application test executables | 48/48 успешны |
| VS2026 | 48 core/tool/application test executables | 48/48 успешны |
| WSL GCC | 48 CTest cases | 48/48 успешны |
| WSL Clang | 48 CTest cases | 48/48 успешны |
| WSL GCC ASan/UBSan | 48 CTest cases | 48/48 успешны |
| WSL Clang ASan/UBSan | 48 CTest cases | 48/48 успешны |

Итого основной матрицы: **486/486 successful invocations**. Полная VS2022 CMake Release-матрица дополнительно завершила **48/48** tests. Conformance, stress и profiler корректно завершились. Все inline goldens и streamed sidecar сохранены или воспроизведены побайтно. Manifest validator подтвердил 41 case, 36/36 Level 3 modules, 5/5 solutions и source/sanitizer guards. `generate_committed.bat` успешно воспроизвёл все решения; `git diff --check` успешен.

### Связанные задачи

- Реализация пункта 3.2 завершена; локальная матрица и hosted CI фиксируются после фактического завершения.
- Frame packet готов для reference backend. Этот этап не объявляет texture decode/upload, GPU drawing или browser pixel comparison. Следующий пункт — 3.3, offscreen output/readback и базовый GPU path.


## 2026-12-20 — Этап 3.2 hosted verification

- Functional display-list commit: `3e1182f`.
- GitHub Actions run `50639269173` завершился `completed / success` для SHA `3e1182fdcc5ba1c51f9573763a69c5997d3b379b`.
- Все 11/11 jobs успешны: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Hosted платформы подтвердили ordered commands, maximal consecutive batching, image/resource links, nested clips, C99/C++11/C++20 views и deterministic repeated/reverse-order rebuild.
- Versioned display list, frame packet и validation-only C99 APIs опубликованы; этап 3.2 завершён.

## 2026-12-20 — Roadmap: browser-style document zoom

По запросу пользователя в план добавлен отдельный пункт **3.6**:

- Zoom принадлежит текущему document session и хранится как `uint16_t` percent с default 100 и compile/runtime switches. OS DPR не смешивается с document zoom; глобальное mutable state и shared zoom между sessions запрещены.
- Ctrl+plus/minus/0, Ctrl+wheel и held-key repeat должны соответствовать pinned Brave. Точный step ladder, limits и browser version фиксируются при реализации после фактической проверки Brave.
- Effective CSS viewport пересчитывается с учётом zoom, поэтому text wrapping, layout boxes, clips и image placement меняются как при browser page zoom. Для binary path используются matched precomputed variants или явный offline rebake; 100% сохраняет текущие bytes/geometry.
- Тесты будут сравнивать Athena с Brave по versioned zoom steps, viewport/DPR/font environment, repeated navigation и independent sessions. Обязательны README, screenshots и pixel-diff после reference backend, а также проверка bounded per-session cache и отсутствия роста памяти при повторных переключениях.


## 2026-12-20 — Roadmap: per-feature conformance coverage

Пользователь повторно подтвердил обязательное требование: каждый случай, каждая HTML/CSS feature и каждое свойство получают отдельную numbered папку с README.

- Текущие 41 case покрывают только реализованный bounded subset и не объявляются полным покрытием HTML/CSS стандартов.
- В план добавлен этап **3.7 — coverage-driven registry**. `tests/standards/coverage.txt` будет связывать standard/revision, feature/property/behavior, case directory, source/reference и status. Module-level inventory не принимается как доказательство покрытия каждого свойства.
- Каждый feature case содержит exact spec reference, inputs, environment, expected behavior, pass criteria и run commands. Boundary variants документируются внутри своего feature case, без объединения независимых свойств в общий smoke test.
- Placeholder, незапущенный или отсутствующий test не считается PASS. `N/A` требует машинно читаемого обоснования и spec evidence. Validator будет отклонять missing mappings и скрытые skips.
- Visual comparisons используют уже зафиксированный `BRAVE_LOCAL`/`BRAVE_RELEASE` 1.101.67 (Chromium 159.1.101.67), versioned environment, screenshots и pixel-diff. Это также reference для этапа 3.6 document zoom.


## 2026-12-20 — Этап 3.3: reference offscreen rendering и базовый D3D11 path

### Реализовано

1. **C99 render API и независимые feature switches.**
   - Добавлены `athena_render_config_create`, `athena_render_context_layout`, `athena_render_init`, `athena_render_target_init`, `athena_render_draw`, `athena_render_readback`, `athena_render_target_release` и `athena_render_release`.
   - `ATHENA_BACKEND_REFERENCE_ENABLED` соответствует stable feature bit 29, `ATHENA_BACKEND_D3D11_ENABLED` — bit 14. Runtime backend выбирается через config; `ALLOW_WARP`, `DIRECT_TARGET` и `FORCE_WARP` являются независимыми bit flags.
   - `athena_render_draw` получает готовый versioned `athena_paint_frame_t` и выполняет существующие batches без HTML/CSS parsing, DOM construction, layout, display-list rebuilding или batching. Package storage остаётся владельцем borrowed frame/glyph/resource views.
   - `athena_render_context_t`, pixels и scratch размещаются в caller-owned storage. Reference layout — 64 bytes с alignment 64; D3D11 layout добавляет bounded vertex scratch, по умолчанию 16 384 vertices × 24 bytes.
   - Отсутствующая compiled support возвращает `ATHENA_STATUS_NOT_COMPILED`; disabled backend checks добавлены в `000010_fixed_memory_resources`. Исключения, RTTI, mutable globals, singleton contexts и hidden heap allocations не добавлялись.

2. **Portable RGBA8 reference backend.**
   - Реализованы opaque/alpha pixel composition, packed RGBA8 colors, clipped rectangle filling, raw image sampling и ordered batch execution.
   - Text использует custom 5×7 lookup с 2× pixel scale, positioned glyph records, пропуск space и outlined fallback для unsupported codepoints. Не заявляются platform font selection, shaping, BiDi или hinting.
   - Image slice принимает embedded 1×1 raw RGBA resource ровно 4 bytes и command tint. Другой payload size возвращает `ATHENA_STATUS_UNSUPPORTED_FEATURE` до rasterization.
   - Clip left/top округляются через floor, right/bottom — через ceil с target bounds. Parent clip уже пересечён offline; empty intersection пропускает emitted geometry и сохраняет фон.
   - Stats сохраняют все baked batches/commands, а `draw_call_count` учитывает только batches с emitted geometry и nonempty clip. Основной fixture содержит 15 commands/7 batches и даёт 6 draw calls в обоих backends.
   - Reference readback не выполняет лишнюю копию: caller pixels уже содержат результат draw. Повторный readback разрешён после активного target.

3. **Native D3D11 pipeline и offscreen lifetime.**
   - Device создаётся через dynamically loaded `d3d11.dll`, hardware или WARP; optional borrowed native device/context имеет explicit reference-counted lifetime.
   - Созданы реальные vertex/pixel shaders, input layout, dynamic vertex buffer с `D3D11_MAP_WRITE_DISCARD`, viewport/mode constant buffers, point sampler, alpha blend и scissor-enabled rasterizer.
   - Используются white 1×1 texture, 256×128 glyph atlas с cells 16×16 и максимум 16 raw image textures. Batches сохраняют paint order и получают atlas/resource lookup без runtime display-list generation.
   - Athena-owned offscreen texture имеет RTV/SRV и возвращается caller через native handles. `pixels == 0`, `pixels_size == 0` разрешены для native-only output; попытка CPU readback такого target возвращает `ATHENA_STATUS_INVALID_ARGUMENT`.
   - Readback использует explicit staging texture и копирует каждую scanline с учётом `mapped.RowPitch`. Обычный draw не выполняет GPU query waits или staging readback.
   - Одновременный second active target возвращает `ATHENA_STATUS_BUSY`; context release при live target возвращает `ATHENA_STATUS_INVALID_STATE`. Target release освобождает native views/texture и очищает handles/ownership flag, сохраняя caller pixels и context storage.
   - На не-Windows платформах D3D11 tests явно требуют `NOT_COMPILED` и отсутствие feature bit 14; такой результат не выдаётся за GPU PASS.

4. **Offline shaders и воспроизводимость.**
   - `tools/shaders/athena_render.hlsl` содержит точную vertex/pixel программу: pixel-to-NDC transform, packed RGBA8 tint, raw image mode и glyph-alpha mode.
   - `tools/embed_d3d_shaders.py` компилирует `athena_vs`/`athena_ps` через pinned Windows SDK `10.0.26100.0` x64 `fxc /nologo /O3 /WX`, targets `vs_4_0`/`ps_4_0`.
   - Source comment, compiler/targets/flags, source SHA-256, binary SHA-256 и DXBC arrays обновляются внутри одного marker-block в `athena.h`. Ручное редактирование shader bytes больше не требуется; runtime shader compiler отсутствует.
   - VS blob — 916 bytes, PS — 1 268 bytes. `--require-fxc` повторно компилирует source и сравнивает каждый byte. Default validation проверяет source identity, metadata, DXBC structure и array formatting на non-Windows CI.
   - GitHub Actions выполняет structural validation в manifests job и реальную fxc reproducibility в MSVC jobs. Shader byte arrays являются read-only data и не создают mutable global state.

5. **Numbered rendering cases и coverage registry.**
   - `000042_reference_offscreen` — C99/C++20 two-read load, caller-owned RGBA8 target/readback, batch stats, concrete pixels, busy/release errors и `char8_t` interop. Полный RGBA8 hash — `0xB350F915`.
   - `000043_reference_text` — C++11/C++20 nine text commands/one batch/one draw call, `A a . ? Ω`, точные bitmap rows, positions, spaces, fallback и полный hash `0x262F6B85`. Package — 2 176 bytes/FNV-1a `0x19CD3F91`.
   - `000044_reference_image` — C++11/C++20 background+image commands, `ABCD` RGBA bytes, tint/alpha, exact boundaries, two draw calls и полный hash `0xF49AA5C5`. Package — 1 792 bytes/FNV-1a `0x87E81B30`.
   - `000044` также запускает реальный baker для valid eight-byte image payload: package создаётся, render возвращает `UNSUPPORTED_FEATURE`, target не активируется, context корректно освобождается.
   - `000045_reference_clips` — C99/C++11 parent `(12,56,616,64)`, nested `(18,144,32,0)`, clip boundaries, background preservation и six-call policy.
   - `000046_d3d11_offscreen` — C99/C++20 native-only target, rejected null-pixel readback, native cleanup, repeated draw/readback и полный `memcmp` всех 1 228 800 bytes против reference на WARP.
   - `tests/standards/coverage.txt` связывает exact revisions, CSS/HTML features, behavior, case IDs и spec URLs. Шесть текущих mappings имеют статус `IMPLEMENTING`; полный per-feature inventory и Brave comparison остаются в 3.4/3.7, без ложных conformance PASS.
   - Каждый case имеет English README с inputs, environment, expected pixels, references, pass criteria и run commands. Документация добавлена в `docs/reference-renderer.md` и связана с paint/binary/root README.

6. **Golden PNG и build integrations.**
   - `tools/encode_reference_png.py` превращает caller RGBA8 buffer в deterministic PNG. `tools/check_manifests.py` проверяет PNG size/hash, chunk CRCs, IHDR, zlib scanlines и все PNG filter modes, затем независимо вычисляет decoded RGBA FNV-1a.
   - Актуальный `000042/golden/reference.png` — 2 705 bytes/FNV-1a `0xDD026CDB`; decoded RGBA8 — 640×480, stride 2 560, 1 228 800 bytes/FNV-1a `0xB350F915`, tolerance 0.
   - Text/image packages имеют собственные versioned manifests с binary и pixel hashes. Прежние compatibility/semantic/stream/layout/paint goldens не изменены.
   - Manifest содержит 46 cases и 57 CTest invocations на современных toolchains. VS2013/2017 solutions содержат 42 projects/36 test executables, VS2019/2022/2026 — 65 projects/57 test executables. Добавлены stable GUIDs 57–67, committed `.sln/.vcxproj`, native test args и offline generation.
   - VS2013 runner явно запускает шесть новых core executables в каждой из четырёх configurations, поэтому сборка и фактический запуск покрывают одинаковый набор.

### Исправленные в ходе реализации и проверки

- Исправлены viewport NDC coefficients, glyph-atlas dimensions/UV lookup, scissor enablement и zero-area scissor rejection. Shader arrays восстановлены из реальных `.cso`, HLSL packoffset согласован с constant-buffer layout.
- Reference/D3D11 draw-call policy согласована для пустого nested clip: обе реализации сообщают 6 вместо 7 для основного fixture.
- `athena_render_target_init` теперь проверяет `pixels_size` относительно stride/height только при наличии CPU pixel buffer. Это устраняет ошибочный отказ native-only D3D11 output и соответствует публичному lifetime contract.
- Первый golden PNG относился к раннему glyph atlas и имел decoded hash `0x2CE5405D`. Он пересоздан из актуального reference draw; validator теперь предотвращает расхождение PNG с asserted pixel hash.
- Test macros переведены с `do/while(0)` на существующий в проекте `if/else` шаблон из-за VS2013 `C4127` при `/WX`. Все четыре VS2013 configurations собираются без warnings/errors и запускают полный core set.
- Shared test helpers используют C99-compatible inline declarations и явный `_CRT_SECURE_NO_WARNINGS` до CRT includes. Package/pixel/context storage живёт в caller scope на всё время использования frame/target.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 36 executables | 144/144 успешны |
| VS2017 | 36 core executables | 36/36 успешны |
| VS2019 | 57 core/tool/application test executables | 57/57 успешны |
| VS2022 | 57 core/tool/application test executables | 57/57 успешны |
| VS2026 | 57 core/tool/application test executables | 57/57 успешны |
| WSL GCC Debug | 57 CTest cases | 57/57 успешны |
| WSL Clang Debug | 57 CTest cases | 57/57 успешны |
| WSL GCC ASan/UBSan | 57 CTest cases с leak detection и halt-on-error | 57/57 успешны |
| WSL Clang ASan/UBSan | 57 CTest cases с leak detection и halt-on-error | 57/57 успешны |

Итого основной матрицы: **579/579 successful invocations**. Дополнительно завершены WSL GCC Release — **57/57**, VS2022 CMake Debug — **57/57** и VS2022 CMake Release — **57/57**. Conformance, stress и profiler корректно завершились. Все три applications проверяются также в hosted matrix. Manifest validator подтвердил 46 cases, 6 partial feature mappings, 5/5 solutions, binary/PNG goldens и source/sanitizer guards. `generate_committed.bat` успешно воспроизвёл решения, `git diff --check` успешен, fxc shader bytes воспроизведены.

### Связанные задачи

- Локальная реализация 3.3 завершена; hosted CI проверяется по SHA functional commit и фиксируется отдельной записью.
- Browser comparison, визуальное conformance application и document zoom остаются в 3.4–3.6. Полный per-feature registry расширяется в 3.7. D3D11 direct-target integrations, mapped allocations, atlases, streaming и threading относятся к 9.x.


## 2026-12-20 — Этап 3.3 hosted verification

- Functional rendering commit: `c713e6260e733abdb5592f634bf0a787058d8726` (`c713e62`), опубликован через `git acp`.
- GitHub Actions run [`50661726993`](https://github.com/wh1t3lord/athena/actions/runs/50661726993) завершился `completed / success` для точного SHA `c713e6260e733abdb5592f634bf0a787058d8726`.
- Все **11/11 jobs успешны**: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Обе MSVC jobs воспроизвели embedded VS/PS blobs через pinned `fxc`. Hosted platforms подтвердили C99/C++11/C++20 render consumers, reference pixels, text/image/clipping behavior, malformed input и явный D3D11 `NOT_COMPILED` на non-Windows.
- Native D3D11/WARP parity проверен локально в C99/C++20 на VS2013/2017/2019/2022/2026 с exact full-buffer `memcmp` против reference. Полный local matrix: **579/579**, плюс GCC Release **57/57**, VS2022 CMake Debug **57/57** и Release **57/57**.
- Reference offscreen/readback, базовый D3D11 pipeline, offline shader generation, numbered tests `000042–000046`, partial coverage registry и golden PNG опубликованы; **этап 3.3 завершён**. Следующий пункт — 3.4, end-to-end source/package/render snapshot comparison с Chromium.


## 2026-12-20 — Этап 3.4: end-to-end source-to-pixel comparison с Brave

### Реализовано

1. **Deterministic source fixture и полный binary path.**
   - Добавлен `000047_source_to_pixel` с English README, исходными HTML/CSS, canonical и reverse-order manifests.
   - Fixture содержит parent `(16,16,256,128)`, oversized child `(16,16,400,64)` и nested child `(24,88,64,32)`. Solid colors и один rectangular hidden-overflow clip устраняют зависимость от font selection/shaping/rasterization.
   - Реальный `athena_bake --paint --viewport 640x480 --font-size 16` создаёт package **3 008 bytes**, FNV-1a **`0x564C3601`**. Повторный и reverse-order rebuild побайтово идентичны.
   - Package загружается ровно двумя sequential reads. `athena_paint_open` возвращает готовые layout/paint records: 5 boxes, 3 rect commands, 1 batch, 1 clip и ноль text/glyph records. Runtime parsing, DOM/layout construction и display-list rebuilding не выполняются.
   - Reference backend создаёт caller-owned RGBA8 с FNV-1a **`0x1840DDC5`**. Все три rect commands объединяются в один draw call; right boundary `x=272` проверен как внешний pixel и остаётся белым.

2. **Фактический Brave capture через DevTools Protocol.**
   - `tools/capture_brave.py` использует только Python standard library: subprocess, loopback HTTP и WebSocket framing без third-party packages.
   - Локальный **Brave Browser 159.1.101.67** запускается с isolated profile, dynamic loopback port, `Page.enable`, `Emulation.setDeviceMetricsOverride`, `Page.navigate` и `Page.captureScreenshot`.
   - Зафиксированы 640×480, DPR=1, browser version, capture method, repository-relative HTML path, PNG size и SHA-256. Browser profile, credentials, machine-specific profile paths и shared caches в golden не попадают.
   - Инструмент закрывает только созданный им browser process через `Browser.close` с bounded fallback termination. Таймауты DevTools endpoint/navigation/close и malformed screenshot обрабатываются явной ошибкой.
   - Built-in `--screenshot` в локальной Brave install не завершался даже на `data:` URL. Вместо подмены результата используется фактический DevTools `Page.captureScreenshot`, что позволяет получить настоящее browser image и управлять lifecycle.

3. **Portable PNG codec и pixel comparison.**
   - `tools/png_rgba.py` проверяет PNG signature, IHDR/IEND, chunk CRCs, compression/filter/interlace modes и scanline filters 0–4. Поддерживаются RGB8 и RGBA8; RGB расширяется до opaque RGBA.
   - `tools/encode_reference_png.py` использует общий codec и сохраняет прежний Athena PNG побайтово. `tools/compare_png.py` сравнивает decoded channels, а не compressed file bytes.
   - Для каждого pixel вычисляются channel deltas, maximum/total delta и mismatch count по заданному tolerance. Diff содержит black для совпадений и magenta для mismatches. `--require-equal` возвращает exit code 2 при любом mismatch.
   - `browser.json`, `comparison.json` и versioned `manifest.txt` фиксируют browser environment, SHA-256 трёх PNG, decoded RGBA hashes и zero-tolerance result. Package/golden metadata не содержит mutable runtime state.

4. **Подтверждённый результат сравнения.**
   - Brave screenshot: 2 017 bytes, SHA-256 `2cdd65121032742fd668b6ad4f7ad524f65cd36f6f5ffe7165b31813bc41f581`.
   - Athena PNG: 2 306 bytes, SHA-256 `a03257aa4f12f47a6b5b1b0fe6e3b0c52ab473a77cdbe02e8a982907d695e820`.
   - Diff PNG: 1 935 bytes, SHA-256 `bfcf19121a21f3b707e5a8fcb757c4011f40e138cc823f32866454c4671027db`.
   - Оба decoded RGBA images имеют FNV-1a **`0x1840DDC5`**. **different_pixels=0, max_channel_delta=0, total_channel_delta=0, tolerance=0**.
   - Это реальный PASS для конкретного solid rect/clip fixture. Полный HTML/CSS/browser/font conformance из него не объявляется; дальнейшие feature mappings остаются в 3.7 и профилях 4–7.

5. **Tests, validators и build integrations.**
   - C99/C++20 `source_to_pixel_smoke` проверяет two-read count, все command rectangles/colors/clips, batch stats, representative boundary pixels, полный hash и ordered target/context release. C++20 дополнительно проверяет `ATHENA_TEXT`/`char8_t`.
   - C++20 `source_to_pixel_bake_smoke` вызывает реальный baker три раза, сравнивает repeated/reverse-order bytes с golden и повторно открывает output через два reads.
   - `tools/check_manifests.py` проверяет package, PNG hashes, decoded equality, black diff, browser version/viewport/DPR/capture method, repository-relative path и все zero-delta fields на любой hosted OS без browser dependency.
   - Negative self-test изменяет один channel на единицу и требует comparator exit code 2, `different_pixels=1`, `max_channel_delta=1`, `total_channel_delta=1` и ровно один magenta pixel. Это предотвращает ложный PASS при неработающем comparison path.
   - Coverage registry содержит 9 mappings, включая три `PASS` с явным `BRAVE_LOCAL` для background-color, overflow и explicit box geometry. Остальные renderer slices сохраняют `IMPLEMENTING`.
   - Manifest содержит 47 cases/60 CTest invocations. VS2013/2017 — 43 projects/37 executables, VS2019/2022/2026 — 68 projects/60 executables. Добавлены GUIDs 68–70, committed solutions, native test args и runner registration guard.
   - `docs/browser-comparison.md`, reference/layout docs, root/IDE README и project rules синхронизированы. Прежние binary/render goldens и `athena.h` не изменены.

### Исправленные в ходе реализации и проверки

- Bounded grammar потребовал разделить `html, body` на отдельные selector rules и записать zero dimensions как `0px`; браузерная геометрия при этом не изменилась.
- Assertion right edge исправлен по фактическим command/raster records: `x=272` находится вне parent/child и не содержит parent color.
- Brave RGB PNG корректно нормализуется в RGBA с alpha=255 вместо ошибочного отклонения color type 2.
- DevTools handshake и source-path metadata исправлены; повторный capture даёт идентичный browser PNG, а committed `browser.json` использует repository-relative path.
- Negative mismatch path отдельно проверен, чтобы zero-diff validation не зависела только от положительного fixture.

### Фактическая проверка

| Toolchain | Tests | Результат |
| --- | --- | --- |
| VS2013 v120 | 4 configurations × 37 executables | 148/148 успешны |
| VS2017 | 37 core executables | 37/37 успешны |
| VS2019 | 60 core/tool/application test executables | 60/60 успешны |
| VS2022 | 60 core/tool/application test executables | 60/60 успешны |
| VS2026 | 60 core/tool/application test executables | 60/60 успешны |
| WSL GCC Debug | 60 CTest cases | 60/60 успешны |
| WSL Clang Debug | 60 CTest cases | 60/60 успешны |
| WSL GCC ASan/UBSan | 60 CTest cases с leak detection и halt-on-error | 60/60 успешны |
| WSL Clang ASan/UBSan | 60 CTest cases с leak detection и halt-on-error | 60/60 успешны |

Итого основной матрицы: **605/605 successful invocations**. Дополнительно завершены WSL GCC Release — **60/60**, VS2022 CMake Debug — **60/60** и VS2022 CMake Release — **60/60**. Все три applications успешно завершаются. Manifest validator подтвердил 47 cases, 9 coverage mappings, 5/5 solutions, 37 native runner tests, decoded browser/diff goldens и negative mismatch path. `generate_committed.bat`, `git diff --check` и pinned fxc shader validation успешны.

### Связанные задачи

- Локальная реализация 3.4 завершена; hosted CI проверяется по SHA functional commit и фиксируется отдельной записью.
- Следующий пункт — 3.5: визуальное conformance application с Athena/Brave/diff views и held-key navigation. Полный per-feature coverage и zoom остаются в 3.7/3.6 соответственно.


## 2026-12-20 — Этап 3.4: EOL portability и CI failure diagnostics

- Hosted MSVC failures были локализованы через public check-run annotations до `athena_source_to_pixel_bake_smoke`, line 58: baker выводил те же **3 008 bytes**, но output отличался от golden.
- Точный NMake Debug build и полный CTest на локальной Windows-машине первоначально проходил 60/60. Временная CRLF-копия fixture воспроизвела проблему: FNV **`0x9681444E`** вместо **`0x564C3601`**, первый mismatch — byte offset 118. Checkout EOL policy влияла на source content IDs, хотя aligned package size совпадал.
- `tools/athena_bake.cpp` теперь нормализует HTML/CSS source bytes in-place перед content IDs и baking: CRLF и bare CR преобразуются в LF без дополнительной памяти. Binary resources не изменяются. Source payloads/maps и content IDs используют одинаковые canonical text bytes независимо от EOL checkout.
- `source_to_pixel_bake_smoke` создаёт собственную CRLF-копию HTML/CSS/manifest в build directory и требует тот же golden вдобавок к repeated/reverse-order builds. Это regression test для фактической hosted проблемы, не зависящий от `.gitattributes`.
- `.gitattributes` получил явные LF/binary contracts для `000047_source_to_pixel`; `docs/binary-format.md`, `docs/browser-comparison.md`, case README, `AGENTS.md` и `TASKS.md` описывают canonical EOL behavior.
- CI diagnostics использует стандартный `Testing/Temporary/LastTest.log` вместо JUnit-only option. Reporter поддерживает hosted `N/60 Testing:` и `Test Failed.`, извлекает failed test/assertion, ограничивает annotation по размеру и проверен на отдельном CTest failure probe.
- VS2022 full Debug CTest после исправления: **60/60 успешно**. Отдельный CRLF rebuild теперь побайтово совпадает с golden package **3 008 bytes / `0x564C3601`**. Прежние goldens не изменились.
- Корневая папка очищена от `.obj`; build artifacts должны находиться только в `build/`. Правило итерации зафиксировано: VS2022 gate для промежуточного `git acp`, полная compiler matrix и hosted CI перед `[done]`/acceptance.
- В `TASKS.md` добавлен будущий этап 12: `.arcss`, `athena-rendering`, OpenPBR-inspired materials, versioned render operation IR, offline Slang variants, bake/runtime artifact policy, scheduling и numeric callback/script IDs без serialized pointers. Это задел архитектуры, а не объявление реализации.

- Последующие hosted failures в `000028_multi_document_cli` и `000030_resource_cli` показали, что старые assertions ожидали raw CRLF source payload. `tests/support/text_test.h` добавляет `canonical_text_bytes` для ожиданий HTML/CSS; `000026_bake_cli`, `000028` и `000030` теперь сравнивают payload/size/content IDs в той же canonical LF форме, что и baker. Binary resources и external sidecars не меняются. Полный VS2022 CTest после обновления: **60/60**.

- Multi-document payload comparison дополнительно разделяет source kinds: `ATHENA_SOURCE_KIND_RESOURCE` читается как raw bytes даже для текстового `admin.txt`, а HTML/CSS используют canonical LF. Полный CRLF-copy `000028_multi_document_cli` проходит с теми же package sizes/output, полный VS2022 CTest снова **60/60**.


## 2026-12-20 — Этап 3.4 hosted verification и acceptance

- Исходный functional comparison commit: `6afa66678a93cd3af417453dd98dc15e27f5c664`. После hosted failures исправлены canonical text normalization и legacy payload expectations; финальный correctness commit — `d3d65d01a5870311447c0b4022e1545025b0c04e`.
- GitHub Actions run [`50676409692`](https://github.com/wh1t3lord/athena/actions/runs/50676409692) завершился `completed / success` для точного SHA `d3d65d01a5870311447c0b4022e1545025b0c04e`. Все **11/11 jobs успешны**: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- `LastTest.log` annotations подтвердили исходный `source_to_pixel_bake_smoke` mismatch и последующие legacy source-payload assumptions. Reporter проверен на отдельном CTest failure probe, использует hosted `N/60 Testing:`/`Test Failed.` и ограниченный размер message.
- HTML/CSS canonical LF normalization и resource-kind-aware assertions проверены на generated-CRLF fixtures. Package size/FNV, source payload offsets/content IDs, embedded raw resources и external sidecars сохраняют детерминированный контракт. Прежние golden packages и rendered pixels не изменились.
- Финальная локальная матрица: **605/605 successful invocations** — VS2013 4×37, VS2017 37, VS2019/2022/2026 по 60, GCC/Clang Debug по 60, GCC/Clang ASan+UBSan по 60. Дополнительно WSL GCC Release **60/60**, VS2022 CMake Debug **60/60** и Release **60/60**. Все applications завершаются корректно.
- Manifest validator подтвердил 47 cases, 9 coverage mappings, 5/5 committed solutions, 37 native runner tests, browser/Athena/diff PNG hashes, zero pixel differences и negative mismatch path. `git diff --check`, offline solution generation и fxc reproducibility успешны.
- **Этап 3.4 завершён.** Следующий пункт — 3.5: визуальное conformance application с Athena/Brave/diff views и held-key navigation. Будущий этап 12 для ARCSS/Slang/materials/scripting остаётся заделом без объявления реализации.


## 2026-12-21 — Этап 3.5: визуальное conformance application

### Реализовано

1. **Actual visual scene.**
   - `apps/conformance/visual.hpp` загружает `000047_source_to_pixel` через два sequential reads, проверяет 3 rect commands/1 batch/1 clip и выполняет reference RGBA8 render без runtime parsing/layout/display-list rebuilding.
   - `athena_implementation_bake_cpp11` подключается вместо минимальной implementation, поскольку visual path требует package/layout/paint/reference features. Минимальные variants для остальных приложений сохранены.
   - Windows Imaging Component декодирует настоящий `brave.png` в `GUID_WICPixelFormat32bppRGBA`, с явными COM factory/decoder/frame/converter lifetime и парными `CoInitializeEx`/`CoUninitialize`.
   - Per-channel comparison формирует black/magenta diff и проверяет его побайтово с committed `diff.png`. Текущий case имеет zero different pixels и zero max channel delta. Non-Windows smoke проверяет render и mismatch model с явной пометкой об отсутствии native window.

2. **Native Win32 window и controls.**
   - Реальное per-instance окно создаётся через `CreateWindowExW`, `RegisterClassExW` и `GWLP_USERDATA`; mutable globals/singleton state отсутствуют. WIC/GDI lifetimes разделены по вызовам.
   - Left pane циклически переключается Tab между Athena/Brave/diff, right pane всегда показывает настоящий Brave capture с версией 159.1.101.67. `--view` выбирает начальный left mode.
   - `SetDIBitsToDevice` получает top-down 32-bit pixels с преобразованием RGBA в Windows channel order. Размеры двух panes — 640×480, статистика difference/delta выводится под ними.
   - Left/Right используют общий `case_navigation` с wraparound и case index из manifest. Held direction применяется немедленно, затем 350 ms delay и 90 ms interval. View/index invalidation вызывает repaint.
   - Escape закрывает окно. `--view`/`--ppm` требуют `--case`, PPM экспортирует выбранный image в caller path вместо интерактивного окна.

3. **Automated end-to-end smoke.**
   - `--smoke` сохраняет ordered manifest/README checks и 350/90 ms navigation assertions, а затем выполняет actual render/WIC/diff и создаёт реальный HWND.
   - Window smoke управляет Right, Left и Tab, проверяет возврат исходного case index и left view и автоматически закрывает window. Никаких hidden skips или незакрытых processes.
   - VS2022 Debug CTest: **60/60**, включая реальный window creation и zero-diff output. WSL GCC подтверждает Athena RGBA8 и mismatch model с явным сообщением о Windows-only native window.
   - `--view athena --ppm` экспортирует ожидаемые solid rectangles, `--view diff --ppm` — полностью чёрный diff. Экспортированные изображения проверены визуально.
   - CMake и offline generator подключают system `user32`, `gdi32`, `windowscodecs`. Условная link-library insertion не меняет остальные projects и не создаёт whitespace-only diffs.
   - Добавлены `docs/conformance-application.md`, обновления root/IDE README, `000005_conformance_smoke/README`, `AGENTS.md` и `TASKS.md`. Generated output остаётся в `build/`.

### Проверка и связанные задачи

- Functional VS2022 gate завершён; остальные compilers, sanitizers, Release и hosted CI проверяются перед `[done]`/acceptance.
- Следующий пункт — 3.6: browser-style document zoom с per-session effective viewport и сравнением со Brave.


## 2026-12-21 — Этап 3.5 hosted verification и acceptance

- Functional interactive application commit: `82b7355`. `athena_conformance` получил реальный Win32 visual case с Athena/Brave/diff panes, Tab switching, held-key navigation и PPM export.
- GitHub Actions run [`50679650979`](https://github.com/wh1t3lord/athena/actions/runs/50679650979) завершился `completed / success` для точного SHA `82b7355`. Все **11/11 jobs успешны**: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC / ASan+UBSan и Clang / ASan+UBSan.
- Hosted MSVC jobs подтвердили не только сборку и existing tests, но и автоматическое создание/render/close реального HWND. Native window state, WIC decode и zero-diff visual comparison работают на Windows runner. Non-Windows jobs проверяют Athena RGBA8 и mismatch model с явным отсутствием native GUI.
- Финальная локальная матрица: **605/605 successful invocations** — VS2013 4×37, VS2017 37, VS2019/2022/2026 по 60, GCC/Clang Debug по 60, GCC/Clang ASan+UBSan по 60. Дополнительно WSL GCC Release **60/60**, VS2022 CMake Debug **60/60** и Release **60/60**.
- Manifest validator подтвердил 47 cases, 9 coverage mappings, 5/5 solutions, 37 native runner tests и все browser/diff golden checks. Offline generator сохранил проектные references без whitespace-only diffs; `git diff --check` и fxc reproducibility успешны. Корневая папка не содержит `.obj` или generated artifacts.
- **Этап 3.5 завершён.** Следующий пункт — 3.6: browser-style document zoom с per-session percent, matched precomputed variants, controls и сравнением с pinned Brave.


## 2026-12-25 — Этап 3.6: реализация document zoom и расширение плана

### Реализация zoom

1. **Per-session API и binary variants.**
   - Добавлены `ATHENA_ZOOM_ENABLED`, feature ID 30, caller-owned `athena_zoom_config_t` размером 8 bytes и C99 API create/set_enabled/set_percent/step/reset/effective_viewport/paint_open_zoom.
   - Zoom percent хранится как `uint16_t`, default 100; runtime-disabled session сохраняет percent, но открывает исходный 100% frame. Изменение одной session не влияет на другие sessions или OS DPR.
   - `athena_bake --zoom` сортирует и deduplicates до 18 non-default variants. Non-default percent требует `--paint`; отсутствие опции сохраняет прежние packages byte-identical.
   - Optional sections 29–37 содержат 16-byte variant records и nested 24-byte directories. Общие DOM/CSS/resources не дублируются. Lookup возвращает direct views без runtime DOM/layout/display-list rebuilding и allocations.
   - Общий package имеет 16 064 bytes, 34 sections и 19 levels: 25, 33, 50, 67, 75, 80, 90, 100, 110, 125, 133, 140, 150, 175, 200, 250, 300, 400, 500.
   - Effective CSS viewport использует integer floor и рациональные ratios 33=1/3, 67=2/3, 133=4/3, 140=7/5. Physical target сохраняет base dimensions, поэтому 150% получает CSS viewport 426×320 при physical 640×480.

2. **Rendering и BMP.**
   - `ATHENA_RENDER_RUNTIME_ZOOM=0x08`, `ATHENA_RENDER_RUNTIME_BMP=0x10`, `ATHENA_RENDER_TARGET_ZOOMED=0x0004` управляют runtime behavior и явным target state.
   - Reference и D3D11 используют одинаковый nearest-physical-pixel snapping. RGBA FNV 100% identity — `0x1840DDC5`, 25% — `0x9982A5C5`, 500% — `0x621C31C5`.
   - Добавлен feature ID 31 и bounded BMP decoder для 58-byte uncompressed 24-bit 1×1 BMP: BGR→RGBA8, alpha 255, `biSizeImage` 0 или 4. Raw 4-byte RGBA path не изменён.

3. **Application и controls.**
   - Conformance application получил numbered visual cases `000048–000058`, Ctrl+plus/minus/0, Ctrl+wheel, Left/Right и held repeat 350/90 ms. HWND владеет bounded scene и собственным zoom state.
   - Native smoke проходит реальные Ctrl/wheel/reset/held transitions и проверяет изменённые frames для `000047` и `000051`, а не только default 100%.
   - Independent session test выполняет 19 steps, 2 048 lookups и 96 alternating renders с bounded storage. D3D11 WARP/reference parity подтверждён для 25%, 133% и 500%.
   - Baker integration проверяет deterministic repeated/reversed-percent/CRLF output и сохранение прежних packages.

4. **Brave references и документация.**
   - Brave 159.1.101.67, physical viewport 640×480, DPR 1 и `Page.captureScreenshot(fromSurface=true)` зафиксированы в manifests. Golden capture использует direct native Win32 zoom commands; настоящие Ctrl shortcuts отдельно проверяются application smoke.
   - Все 19/19 zoom levels получили реальные Brave screenshots и zero pixel/channel/total diff. Wrapping fixture получил 3 lines при 100% и 6 lines при 125%, оба zero-diff.
   - Добавлены `docs/document-zoom.md`, `tools/verify_zoom.py`, `tools/verify_zoom_wrapping.py` и cases `000048–000061` с English README. Shared package и дополнительные intermediate references не дублируются без необходимости.
   - Manifest validator исправлен для repository-relative shared packages и suffix wrapping manifests. Он подтвердил 61 case, 23 partial feature mappings, 5/5 solutions, 42 VS2013 runner tests и 21/21 zero-diff zoom/wrapping comparisons.
   - `py -3 tools/embed_d3d_shaders.py --require-fxc` подтвердил исходный HLSL и embedded VS 916 bytes/PS 1 268 bytes через pinned fxc.
   - VS2022 Debug build и полный CTest прошли **78/78**. Остальные compilers, Release, sanitizers и hosted CI выполняются перед отметкой 3.6 `[done]`.

### Новые архитектурные требования в плане

- `AGENTS.md` сокращён с 43,7 KB до 22,4 KiB; сохранены memory/ABI/no-exceptions/no-mutable-globals, testing, package/render/input и publication rules. Добавлены запрет собственного `std::string`, bounded shared strings, input-independent core, external GAPI ownership, Vulkan 1.0 baseline и evidence-based benchmarks.
- В `TASKS.md` добавлены 1.8 bounded shared-string storage, 2.9 runtime text→binary/from-memory compilation, 9.0 external graphics contexts, 9.18 Apple/mobile, 9.19 custom image codecs, 9.20 heavy CSS3 GPU stress. Vulkan 1.0 core отделён от optional device-address/synchronization2 capabilities.
- Этап 7.1 заменяет HarfBuzz на собственный bounded OpenType shaping; HarfBuzz не используется. Добавлены последовательные этапы 13–17: unified input и простая интеграция, embedded Brave-like DevTools/Elements/device toolbar, dependency policy, воспроизводимые benchmarks против RmlUi/webview/saucer/webui/CEF и расширенный acceptance.
- DevTools будет использовать встроенные HTML/CSS/binary assets, собственный renderer и per-session Ctrl+Shift+I. Первый scope — Elements/Styles/Computed/Layout/device toolbar; Console запланирован только после scripting. Измерения производительности публикуются с raw provenance и фактическими результатами без заранее заданного победителя.


### Cross-compiler verification fixes

- Functional zoom commit — `bc51555ec18caa0269055db8e554aeb4f100e8f5`. Первый WSL GCC build выявил C++20 conditional expression `0u : ATHENA_RENDER_TARGET_ZOOMED`: GCC `-Werror=extra` отклоняет смешивание unsigned и enum. Четыре call sites получили общий unsigned conditional и явный `uint16_t` target flag; VS2022 Debug после исправления прошёл **78/78**. Fix опубликован как `5a937c2`.
- Следующий GCC build выявил dangling-else в `CONTROL_CHECK` из `000060_zoom_controls`. Макрос заменён на `do { ... } while (false)`, все call sites сохранили assertions и line diagnostics. Non-Windows build также выявил `case_index`, использовавшийся только в `_WIN32`: переменная удалена из общего scope, Win32 constructor вычисляет index непосредственно из case ID. Исправления опубликованы как `261a92c0ec22d8a02aaf06e9b207a5225d16a524`.
- VS2022 Debug после всех fixes — **78/78**. WSL GCC Debug — **77/77**, Clang Debug — **77/77**, GCC Release — **77/77**, GCC ASan+UBSan с leak detection и non-recovering UBSan — **77/77**. Non-Windows CTest не содержит один Windows-only D3D11 zoom test и явно проверяет non-native window fallback.
- Первый последовательный offline/Release прогон подтвердил VS2013 Win32/x64 × Debug/Release, VS2017/2019/2022/2026 committed solutions и VS2022 Release **78/78**. Финальный exact-tree прогон запущен на `261a92c`, поскольку первая группа пересеклась по времени с portability fixes.
- Manifest/source guards после исправлений подтверждают 61 case, 23 partial feature mappings, 21/21 zero-diff zoom/wrapping references, 5/5 solutions, 42 VS2013 runner tests и отсутствие root build artifacts. Pinned fxc воспроизводит VS 916 bytes и PS 1 268 bytes.
- Clang ASan+UBSan — **77/77**. Финальный exact-tree прогон на `261a92c` подтвердил VS2013 Win32/x64 × Debug/Release, VS2017/2019/2022/2026 committed solutions и VS2022 Release **78/78**. Вся локальная compiler/application/sanitizer matrix завершена успешно.
- Hosted run [`51825701553`](https://github.com/wh1t3lord/athena/actions/runs/51825701553) для `261a92c`: manifests, MSVC/GCC/Clang Debug/Release, AppleClang Debug и оба hosted sanitizer jobs успешны, **10/11 jobs**. AppleClang Release не дошёл до checkout/CMake: public job page содержит **Internal server error, correlation ID `c90d5015-9ffa-4125-b4ce-eed197da85b9`**, и **This job was cancelled**. Это infrastructure failure, compiler/test failure отсутствует. Anonymous GitHub API rate limit был исчерпан до 18:54 UTC; статус получен из public HTML run/job pages без credentials. Для свежего полного hosted run публикуется verification-progress commit; acceptance по-прежнему не отмечается.


## 2026-12-25 — Этап 3.6 hosted verification и acceptance

- Functional zoom опубликован как `bc51555`, portability fixes — `5a937c2` и `261a92c0ec22d8a02aaf06e9b207a5225d16a524`, verification progress — `fa89ba94049e23b4943b23fe9438c98c49973625`.
- GitHub Actions run [`51827811993`](https://github.com/wh1t3lord/athena/actions/runs/51827811993) для точного SHA `fa89ba94049e23b4943b23fe9438c98c49973625` завершился **completed successfully**. Все **11/11 jobs успешны**: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC и Clang ASan+UBSan. Публичные run/checks/graph pages подтвердили статус каждого job, включая оба AppleClang jobs.
- Предыдущий run `51825701553` имел 10/11 success и один infrastructure cancellation до checkout: correlation ID `c90d5015-9ffa-4125-b4ce-eed197da85b9`. Он не засчитан как PASS и не является compiler/test regression. Свежий полный run подтвердил успешную работу всех configurations.
- Локальная финальная матрица на `261a92c`: VS2013 Win32/x64 × Debug/Release — все four-configuration runners; VS2017/2019/2022/2026 committed solutions — success; VS2022 CMake Debug и Release — **78/78** каждый; WSL GCC Debug, Clang Debug, GCC Release, GCC ASan+UBSan и Clang ASan+UBSan — **77/77** каждый.
- Все приложения корректно запускаются и завершаются. Native HWND smoke проверяет case navigation, view changes, Ctrl zoom/wheel/reset и held repeat; independent sessions выполняют 19 steps, 2 048 lookups и 96 alternating renders в bounded storage. D3D11 WARP/reference совпадает для 25%, 133% и 500%.
- Все **19/19 zoom levels** имеют настоящие Brave 159.1.101.67 captures и zero pixel/channel/total diff. Wrapping fixture даёт 3 lines при 100% и 6 lines при 125%, оба zero-diff; всего validator проверяет **21/21 browser comparisons**. 100% RGBA FNV остаётся `0x1840DDC5`.
- Manifest/source guards: 61 case, 23 partial feature mappings, 5/5 solutions, 42 VS2013 unique test targets. Shader source и VS 916/PS 1 268 bytes воспроизводятся pinned fxc. `git diff --check` проходит, root `.obj`/build artifacts отсутствуют.
- **Этап 3.6 завершён.** Реализованы per-session `uint16_t` zoom, independent compile/runtime switches, effective CSS viewport, versioned precomputed variants, 100% identity, controls и bounded lookup без bitmap-stretch substitution. Следующий пункт — 3.7: полный per-feature conformance registry с отдельными numbered cases и English README.


### Hosted runner scheduling после acceptance

- Итоговый acceptance commit `64c23c2c813f64236df3c89828f8dbfa47069a5e` получил 10/11 success в run [`51829486425`](https://github.com/wh1t3lord/athena/actions/runs/51829486425), включая AppleClang Release. AppleClang Debug был отменён до checkout с **Internal server error, correlation ID `9235799d-ce5b-4623-af6c-1503267853eb`**. Compiler/test output отсутствует. Это второй infrastructure cancellation после аналогичного AppleClang Release в `51825701553`; полный run `51827811993` между ними прошёл 11/11.
- Для устранения одновременных длительных запросов двух macOS runners `.github/workflows/ci.yml` получил per-OS, run-scoped `concurrency` для build matrix: `athena-build-${{ github.run_id }}-${{ matrix.os }}`, `queue: max`, `cancel-in-progress: false`. Jobs одной OS выполняются последовательно, разные OS остаются параллельными. Все восемь build configurations, manifests и два sanitizer jobs сохранены; общее число jobs остаётся 11.
- `queue: max` допускает все ожидающие matrix jobs без вытеснения pending job, а run ID исключает взаимодную отмену разных commits. Это соответствует официальному GitHub Actions contract для `jobs.<job_id>.concurrency` с `matrix` context.
- Root README документирует scheduling. `tools/check_manifests.py` теперь отклоняет удаление run-scoped group, multi-entry queue или запрет cancellation. Локальный C++ код и goldens этой CI-only правкой не затронуты.
- Acceptance остаётся опубликованным, но новый CI scheduling обязан пройти полный hosted run **11/11**, прежде чем цель 3.6 будет закрыта окончательно.


## 2026-12-25 — Этап 3.7: полный per-feature conformance registry

### Нормативный inventory и генератор

1. **Pinned source extraction.**
   - Добавлен `tools/spec_inventory.py`: CSS propdef pre/tables, CSS1 anchors, CSS2 property indexes, DTD grouped elements, HTML5 single-page definitions и RML/RCSS Markdown indexes извлекаются stdlib-only без external packages.
   - Исправлены прежние publication URLs: CSS1 — `REC-CSS1-20080411`, CSS2.1 — `REC-CSS2-20110607`. Добавлен отдельный pinned `RMLUI_DOC=c5910cceeeacd008cae70ff9290dc8cc38b13f28`.
   - `tests/standards/inventory.json` содержит **745 CSS property records / 440 unique properties**, **950 HTML element records / 144 unique elements**, **112 RCSS properties** и **23 RML elements**.
   - Reviewed per-profile counts: HTML1=44, HTML2=49, HTML3.2=70, HTML4/XHTML1=77, XHTML1.1=83, HTML5.0–5.3=101/107/105/104, WHATWG=133. Они являются regression guards вместе с behavior-only module whitelist.
   - Source cache находится только в `build/spec-sources`. Каждый файл получил `.url` sidecar, чтобы offline regeneration не присваивала содержимое неправильному candidate URL. Placeholder/superseded modules получают явный status, а не вымышленные properties.

2. **Behavior-only coverage и stable cases.**
   - `tools/behavior_inventory.py` добавляет tokens, selectors, units, media features, counter-style descriptors и 57 predefined counter styles, namespaces, font-loading API, easing, historical CSS behavior, profile parsing и RML events/decorators. Behavior-only review исключил более поздние `selector()`, `linear()`, `lh/rlh`; removed `attr/toggle` получили явные N/A reasons.
   - `tools/generate_feature_registry.py` создал **1 094 feature cases `000062–001155`**: 440 CSS properties, 144 HTML elements, 112 RCSS properties, 23 RML elements и 375 behavior/module cases. IDs append-only; исчезновение feature без retirement policy является ошибкой.
   - Каждый case содержит English README, `case.txt`, `input/index.html` и `input/site.css`. Manifest хранит schema/identity/family/feature/status/reason/behavior/reference/profiles/input paths/FNV-1a hashes. Grammar, initial/inherited/computed values и RCSS notes документируются по каждому linked profile.
   - `coverage.txt` содержит **2 205 baseline mappings** плюс 23 существующих focused evidence mappings. Статусы generated cases: **1 069 IMPLEMENTING, 25 N/A, zero unsupported PASS claims**. Registry metadata не выдаётся за полную feature conformance.

3. **Standalone C99 runner и validators.**
   - Добавлен `001156_feature_registry`: standalone C99 executable без STL strings, dynamic containers, Athena allocations или mutable globals. Он использует bounded stack buffers, C99 file I/O и последовательный traversal всех cases.
   - Runner проверяет identities, required fields, statuses, HTTPS references, profiles, relative paths, FNV-1a inputs, required README sections и evidence для PASS. Limits: 4 095 bytes/line, 65 535 bytes/input, path 2 047 bytes. Duplicate/unknown/malformed/oversized/traversal/FAIL/PASS-without-evidence отклоняются.
   - `--self-test` проверяет duplicate/unknown fields, hex parsing, traversal/capacity и known FNV vector. Aggregate `--all tests standards/feature-cases.txt` подтвердил **1 094/1 094 metadata cases**.
   - `tools/check_manifests.py` теперь перечитывает `inventory.json`, registry и `case.txt`, сверяет hashes и каждую baseline mapping с source group, проверяет IDs/statuses/references и вызывает generator `--check`. Текущий результат: **1 156 cases, 2 228 total coverage mappings, 1 094 registry cases / 2 205 baseline mappings**.

4. **Applications и offline integration.**
   - `athena_conformance` теперь показывает весь ordered manifest из 1 156 cases. Visual `000047–000058` сохраняют Athena/Brave/diff/zoom; остальные cases получают явно обозначенный bounded registry metadata/input view, который не выдаётся за rendering evidence.
   - Полный Left/Right и 350/90 ms held-key navigation работает по всему manifest. Конструктор загружает текущий case, navigation не индексирует 12-element visual array по полному case index.
   - Native smoke прошёл real HWND для `000047`, `000051` и registry `000062`, включая переходы Right/Left, views и корректное закрытие. Non-Windows registry output явно указывает отсутствие native window coverage.
   - CMake регистрирует отдельный test для каждого feature case плюс aggregate/self tests. Offline solutions получили standalone `athena_feature_registry_smoke`: **49 projects VS2013/2017 и 76 VS2019/2022/2026**. Native runners вызывают self-test и aggregate traversal.
   - Полный VS2022 Debug build и CTest: **1 174/1 174 успешно**, включая 1 094 per-feature invocations и все прежние renderer/zoom/application tests. `feature_registry` label: 1 094 tests.
   - Добавлены `docs/feature-registry.md`, обновления root/IDE/standards/conformance docs и правила `AGENTS.md`. Полная compiler/sanitizer matrix, Release, offline runners и hosted CI выполняются перед отметкой 3.7 `[done]`.


### Этап 3.7: локальная матрица и hosted EOL regression

- Полная локальная матрица завершена успешно на `50af302`: VS2013 Win32/x64 × Debug/Release, VS2017/2019/2022/2026 committed solutions и VS2022 CMake Release — success. VS2022 Debug и Release CTest — **1 174/1 174** каждый. WSL GCC Debug, Clang Debug, GCC Release, GCC ASan+UBSan и Clang ASan+UBSan — **1 173/1 173** каждый. Все applications, native metadata HWND и aggregate registry traversal завершаются корректно.
- Hosted run `51845714692` для `50af302`: manifests, GCC/Clang Debug/Release и оба sanitizer jobs успешны; MSVC Debug/Release завершились с `Validate manifests` exit code 1. Public job annotations не содержат конкретной строки mismatch, поэтому причина воспроизведена локально, а не приписана логу без доказательства.
- `git check-attr` показал `text: unspecified`, `eol: unspecified` для generated `case.txt` и HTML/CSS. CRLF-копия `000062_behavior_css_1_anchor_pseudo/input` вызвала `registry HTML input mismatch` с exit code 2, подтвердив failure mode при checkout EOL conversion.
- `.gitattributes` теперь закрепляет `/tests/cases/*/case.txt text eol=lf`, `/tests/cases/**/input/*.html text eol=lf` и `/tests/cases/**/input/*.css text eol=lf`. Binary resources и существующие golden contracts не изменены.
- `tools/check_manifests.py` отклоняет удаление этих EOL rules. `AGENTS.md` содержит обязательный LF contract. Повторный validator и generator `--check` обязаны пройти перед новым hosted run; acceptance не отмечается до **11/11 jobs success**.


### Этап 3.7: hosted EOL confirmation и infrastructure retry

- EOL fix `eccdf33e930293c70d21d505faf45e32c92ee123` подтверждён hosted run `51846974664`: **MSVC Debug и Release успешны**, как manifests, GCC/Clang Debug/Release и оба sanitizer jobs. Всего 9/11 jobs успешны.
- AppleClang Debug после длительного ожидания runner был отменён до checkout: **Internal server error, correlation ID `d6e5be22-7502-4d91-a6cc-c11673702800`**, **This job was cancelled**. AppleClang Release ожидал per-OS очередь. Compiler/test failure в public annotations отсутствует, поэтому run не засчитан как PASS.
- Для повторной полной проверки публикуется verification-progress commit. Локальная матрица и исходная реализация не изменяются; 3.7 остаётся `[in progress]` до получения 11/11 success.


## 2026-12-26 — Этап 3.7 hosted verification и acceptance

- Functional registry commit — `50af30294955352e0344e780ac4ba0b240622061`; EOL contract — `eccdf33e930293c70d21d505faf45e32c92ee123`; verification progress — `fb830d0063ccf5f30cc26102c4826a5c98276d25`.
- GitHub Actions run [`51850798554`](https://github.com/wh1t3lord/athena/actions/runs/51850798554) для точного SHA `fb830d0063ccf5f30cc26102c4826a5c98276d25` завершился **completed successfully**. Все **11/11 jobs успешны**: manifests, MSVC/GCC/Clang/AppleClang × Debug/Release, GCC и Clang ASan+UBSan.
- Hosted MSVC failure исправлен обязательными LF attributes для `case.txt` и generated HTML/CSS. Свежий hosted checkout подтвердил оба MSVC jobs. AppleClang Debug cancellation `d6e5be22-7502-4d91-a6cc-c11673702800` был infrastructure error до checkout и не засчитан как regression; retry выполнил все tests успешно.
- Локальная финальная матрица: VS2013 Win32/x64 × Debug/Release, VS2017/2019/2022/2026 committed solutions и VS2022 Release — success; VS2022 Debug и Release CTest — **1 174/1 174** каждый. WSL GCC Debug, Clang Debug, GCC Release, GCC ASan+UBSan и Clang ASan+UBSan — **1 173/1 173** каждый.
- Реестр содержит **1 094 feature cases** и **2 205 baseline mappings**, всего **1 156 numbered cases** и **2 228 coverage mappings**. C99 aggregate подтверждает все metadata: **1 069 IMPLEMENTING, 25 N/A, zero unsupported PASS claims**. Generator `--check` возвращает zero changed files.
- Conformance application показывает весь ordered manifest и проходит real HWND smoke `000047`, `000051`, `000062`. Committed solutions содержат 49 projects VS2013/2017 и 76 VS2019/2022/2026. Manifests и fxc shader checks успешны, root artifacts отсутствуют.
- **Этап 3.7 завершён.** Полный per-feature inventory, stable append-only IDs, executable metadata validation и evidence policy опубликованы. Полная behavioral conformance по профилям продолжается последовательно с этапа 4.1 (HTML 1.0 draft), а не объявляется завершённой этим реестром.


### Этап 3.7: повторный acceptance infrastructure retry

- Acceptance commit `886e4e7ed752102d24aa58dcbdcc33d40e47f6a9` в run `51853704501` получил 9/11 success, включая оба MSVC jobs. AppleClang Debug был отменён до checkout: **Internal server error, correlation ID `ec6ff86f-55dd-429c-8596-6bd93c6096e0`**, **This job was cancelled**. Compiler/test failure отсутствует; AppleClang Release ожидал per-OS очередь.
- Полный run `51850798554` уже подтвердил все 11 configurations и MSVC EOL fix. Публикуется ещё один verification commit для получения полного hosted результата на итоговом acceptance tree. Дополнительных functional changes нет.


### Правило верификации: локальный приоритет и периодический hosted CI

- По запросу пользователя приоритет изменён: сначала выполняются доступные локальные compilers, applications, sanitizers и goldens. Hosted CI проверяется после **каждых 5 завершённых задач/этапов** и обязательно перед release по точному SHA.
- Очередь hosted runner больше не приостанавливает последовательную локальную работу при зелёной локальной матрице и отсутствии известных CI failures. Найденные CI errors исправляются и перезапускаются; infrastructure cancellation явно отделяется от compiler/test failure.
- Этап 3.7 имеет полную локальную матрицу и успешный hosted run `51850798554` со **11/11 jobs** после EOL fix. Текущий acceptance run `51857334342` отслеживается в фоне и будет разобран на следующей периодической проверке; дополнительных functional changes нет.


### CI retry note перед этапом 4.1

- Acceptance run `51857334342` для `6984dff`: **10/11 jobs успешны**, включая AppleClang Release. AppleClang Debug отменён до checkout с **Internal server error, correlation ID `e052cae1-2cb2-4246-9330-40ae2b84ee80`**, **This job was cancelled**. Compiler/test failure отсутствует. Retry отложен до периодической hosted проверки по новой cadence; локальная работа продолжается с этапа 4.1.


### CI cadence: 15 локальных задач

- Пользователь скорректировал cadence из-за GitHub capacity warning для macOS arm64 runners. Hosted CI теперь проверяется после **15 завершённых задач/этапов** и обязательно перед release по точному SHA.
- Локальная матрица использует те же MSVC/GCC/Clang language modes, warnings-as-errors, applications, goldens и sanitizer hooks, что hosted matrix, и остаётся основным регулярным gate. Известные CI failures по-прежнему анализируются и исправляются, а infrastructure queue/cancellation не считается compiler/test failure.


## 2027-01-01 — Этап 5.10.3.3.1: CSS Logical border width/style/color

1. **Binary IR и C99 API.**
   - Добавлена append-only optional section 114 `ATHENA_PACKAGE_SECTION_LOGICAL_BORDERS_1` для feature 109. `athena_css3_logical_border_t` занимает 16 bytes: RGBA, preorder node, declaration index, unsigned Q4 width/style ID, property, kind, writing mode, direction, source и current-color flag. Неприменимый к border-width percentage не хранится; естественное выравнивание проверено `ATHENA_STATIC_ASSERT`.
   - Реализованы `athena_css3_logical_border_at` и `athena_css3_logical_border`: indexed и sorted node/property lookup, compile-off `NOT_COMPILED`, runtime-off `UNSUPPORTED_FEATURE`, malformed records `UNSUPPORTED_FORMAT`. Проверяются sorted order, property/kind/source/direction/flags, declaration ranges и инварианты width/style/color.
   - Baker хранит records в bounded linear vector с reserve/reset/enable-growth. Матched binary load получает готовые records без parser/DOM/layout work и сохраняет two-read self-contained package model.

2. **Все 24 properties и cascade.**
   - Добавлены property IDs 208–231 для четырёх width longhands, block/inline width, четырёх style longhands, block/inline style, четырёх color longhands, block/inline color, четырёх full side shorthands и block/inline full shorthands. Один bounded lookup покрывает их вместе с прежними Logical declarations; priority arrays увеличены до 232.
   - Width/style/color component shorthands принимают один или два значения. Full `border-block`/`border-inline` назначают одинаковый border обеим сторонам согласно спецификации; ошибочный первый fixture с двумя full values заменён на валидные longhands, а не принят как supported grammar.
   - Поддержаны Q4 lengths и `calc()`, десять CSS border style IDs, RGBA/currentColor, inherit, initial/unset, invalid value rejection. Physical `border-*-width/style/color` и shorthands получили per-side declaration indices. Logical/physical resolution сравнивает origin/importance/specificity/order и declaration order, поэтому поздний physical longhand, поздний logical longhand и `!important` ведут себя корректно независимо от группировки shorthand.
   - Vertical border widths/colors/styles/flags проходят тот же axis swap, что margins/padding. Border3 records получают финальные физические стороны перед paint. Последующие horizontal boxes/text после block vertical root сдвигаются на фактическую block-size, без двойной коррекции vertical siblings.

3. **D3D11 zero-radius rendering.**
   - Команды `ATHENA_PAINT_ROUNDED_RECT` и `ATHENA_PAINT_ROUNDED_BORDER` с нулевым radius получили native D3D11 path вместо прежнего `UNSUPPORTED_FEATURE`. Ненулевые radii явно остаются unsupported в этом backend profile.
   - Border tessellation повторяет reference distance rules: clip внешнего rectangle по полуплоскостям сторон, bounded 8-vertex arrays, исключение inner rectangle через 3×3 grid, deterministic side tie-breaking и 1/64 coverage epsilon для native raster seams. Дополнительные triangles остаются в существующих batches; отдельный cache/heap не создаётся.
   - Border3-specific helpers закрыты `#if ATHENA_BORDER3_ENABLED`; disabled variants возвращают `NOT_COMPILED` из guarded entry point и собираются с `/W4 /WX` без unreferenced-function warnings.

4. **Executable case и Brave evidence.**
   - Создан `tests/cases/001263_css3_logical_borders` с core и отдельным solid pixel fixture, C99 smoke, compile-disabled smoke, reference RGBA writer и D3D11 parity test. Core содержит **101 sorted record**, pixel — **36 records**; invalid profile и duplicate manifest отклоняются.
   - Core package: **10 944 bytes / 32 sections / 10 paint commands**, FNV-1a `0x5D3B7648`. Pixel package: **4 480 bytes / 32 sections / 3 commands**, FNV-1a `0x7077619C`; reference RGBA — `0x07661D2B`. Оба загружаются двумя sequential reads.
   - Brave **159.1.101.68** подтверждает все **15 core rectangles** и **120 physical width/style values**, три pixel rectangles, все solid styles и side colors. Pixel comparison: **90 / 307 200 = 0.029297%**, допуск 0.1% соблюдён. Все 90 differences относятся к antialias coverage диагональных joins разноцветных сторон; filled regions и geometry совпадают. D3D11 WARP/reference RGBA совпадает побайтово. Общий browser-identical и general border-pattern raster PASS не заявляются.
   - `tools/logical1_borders_evidence.py` проверяет repeated/reversed/CRLF determinism, malformed manifests, C99/runtime switches, browser metadata/PNG identity и фактический per-pixel threshold. `tools/check_manifests.py` включает отдельный полный border validator.

5. **Предыдущие Logical packages и registry.**
   - Пустая optional section 114 добавлена в прежние Logical packages и их evidence обновлён по факту: dimensions — **6 080 bytes / 31 sections**, FNV-1a `0x6588FACD`, RGBA `0xBF9617C5`; edges — **33 sections**, core `0xE68D468D`, pixel `0x4735DBBD`, RGBA `0xD6599D61`. Прежние geometry/RGBA assertions проходят; edges browser capture обновлён через реальный Brave.
   - Все 24 properties связаны с `golden/borders-v1.json` в append-only feature registry. Итог: **1 263 numbered cases**, **2 370 partial coverage mappings**, **1 099 registry cases / 204 PASS**. Generator `--check` возвращает zero changed files.
   - Committed solutions перегенерированы: **344 projects VS2013/2017** и **411 projects VS2019/2022/2026**. VS2013 batch runner и общий PowerShell runner вызывают четыре новых executables; native registration — **276 unique tests** плюс два shared-package disabled invocations. Обновлены `AGENTS.md`, root README, IDE README, `docs/css-logical-1.md`, case README и `TASKS.md`.

6. **Финальная верификация и публикация.**
   - Сначала полный build выявил отсутствие Border3 guard и последующий `/WX` unreferenced-helper error; оба исправлены, после чего сборка повторена целиком. Финальный VS2026 CTest: **1 538/1 538 успешно за 52.05 s**, включая disabled variants, applications и все три Logical corpus suites.
   - Committed VS2026 native verifier завершился `Native solution verification passed: vs26`; applications и native runners успешны. `tools/check_manifests.py`, feature generator, три Logical evidence `--check` и `git diff --check` проходят.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась. После этого завершённого пункта до полной матрицы — **91 пункт**. Следующий этап — **5.10.3.3.2: logical radius, float/clear, text-align и caption-side**.


## 2027-01-01 — Этап 5.10.3.3.2.1: CSS Logical corner radii

1. **Versioned binary records и C99 API.**
   - Добавлена append-only optional section 115 `ATHENA_PACKAGE_SECTION_LOGICAL_RADII_1` для feature 109. `athena_css3_logical_radius_t` имеет стабильные 16 bytes: preorder node, declaration index, nonnegative Q4 horizontal/vertical lengths и percentages, property, percentage/elliptical flags, writing mode и direction. Shorthand source не хранится, поскольку у четырёх properties его нет.
   - Реализованы `athena_css3_logical_radius_at` и `athena_css3_logical_radius`: indexed и sorted node/property lookup, compile-off `NOT_COMPILED`, runtime-off `UNSUPPORTED_FEATURE`, malformed records `UNSUPPORTED_FORMAT`. Проверяются flags, axes, directions, declaration ranges, nonnegative values и sorted order.
   - Baker получил bounded vector с reserve/reset/enable-growth и per-corner records. Physical declaration indices хранятся отдельно для каждого угла, чтобы cascade одного угла не менял остальные.

2. **Logical properties и physical mapping.**
   - В общий Logical lookup добавлены property IDs 232–235 для `border-start-start-radius`, `border-start-end-radius`, `border-end-start-radius`, `border-end-end-radius`; priority arrays увеличены до 236.
   - Реализованы lengths, percentages, circular/elliptical values, pure-length `calc()`, inheritance, initial/unset и invalid value rejection. Mixed length+percentage `calc()` в одной компоненте явно остаётся за пределами bounded physical Border3 profile и не выдаётся за supported behavior.
   - Mapping использует block side для первого start/end и inline side для второго. Исправлена первоначальная ошибка, когда vertical block side ошибочно интерпретировался как top/bottom: теперь vertical top выбирается по inline side, vertical left — по block side. Все четыре physical corners проверены для horizontal, vertical-lr и vertical-rl RTL.
   - Percentage values вычисляются по фактическим physical width/height после Writing Modes transform. Например, 10%×20% в physical box 36×52 даёт 3.6×10.4px. Матched package loading не выполняет remapping.
   - Cascade использует normal origin/importance/specificity/source order и per-corner declaration indices. Brave JSON подтверждает physical-after **4px**, logical-after **12px**, logical `!important` **4px**. Промежуточные ошибочные интерпретации physical tie priority были отклонены фактическим browser evidence.

3. **Executable case и renderer behavior.**
   - Создан `tests/cases/001264_css3_logical_radius`: C99 smoke, compile-disabled smoke, reference RGBA writer и D3D11 rejection smoke. Core содержит **16 sorted records**, pixel — **12 records**; invalid profile и duplicate manifest отклоняются.
   - Core package: **6 208 bytes / 33 sections / 8 commands**, FNV-1a `0x046E209B`. Pixel package: **3 904 bytes / 33 sections / 3 commands**, FNV-1a `0x378B3B0D`; reference RGBA — `0xA8C753DD`. Оба загружаются двумя sequential reads.
   - Brave **159.1.101.68** подтверждает все **7 core rectangles**, **3 pixel rectangles** и **12 corner values**. Pixel fixture содержит четыре nonzero corners на каждом элементе: 2px, 4×2px, 6px и 12.5%×25%.
   - Первоначальный hard-edge diff для больших radii был 340/307 200; линейный signed-distance coverage увеличил diff до 388 и был откачен. Компактный nonzero fixture сохранил все углы и modes и дал **141 / 307 200 = 0.045898%**, проходящий обязательный 0.1% gate. Различия относятся к browser antialias contours; общий browser-identical/antialias PASS не заявляется.
   - Nonzero-radius D3D явно возвращает `UNSUPPORTED_FEATURE`. Failed draw освобождает native target; smoke проверяет нулевой native handle и ожидаемый `INVALID_STATE` при повторном target release, после чего context корректно освобождается.

4. **Evidence, registry и совместимость.**
   - `tools/logical1_radius_evidence.py` проверяет repeated/reversed/CRLF determinism, record/physical values, cascade, browser metadata/PNG identity и per-pixel threshold. `tools/check_manifests.py` содержит отдельный radius validator.
   - Четыре properties связаны с executable golden в append-only registry. Итог: **1 264 numbered cases**, **1 099 registry cases / 208 PASS**, **2 370 partial mappings**; generator `--check` возвращает zero changed files.
   - Предыдущие Logical packages получили пустую optional section 115 и новые directory identities: dimensions **6 080 bytes / 32 sections**, `0xC6D97825`; edges **34 sections**, core `0x46015686`, pixel **4 352 bytes**, `0x981DC058`; borders **33 sections**, core `0x74153216`, pixel `0x8ABC2943`. Их RGBA и behavior assertions проходят.
   - Committed solutions перегенерированы: **348 projects VS2013/2017**, **415 projects VS2019/2022/2026**. Batch/PowerShell native runners вызывают четыре новых executables; native registration — **280 unique tests** плюс два shared disabled invocations. Обновлены `AGENTS.md`, root/IDE/case docs и `TASKS.md`.

5. **Финальная верификация и следующий этап.**
   - Manifest gate: **1 264 cases**, **2 370 partial mappings**, solutions **5/5**, native registration **280** — все PASS.
   - Полный VS2026 CTest: **1 543/1 543 за 50.15 s**, включая disabled variants, applications и четыре Logical corpus suites. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась. До неё — **90 пунктов**. Следующий этап — **5.10.3.3.2.2: logical float/clear, text-align и caption-side**.


## 2027-01-01 — Этап 5.10.3.3.2.2: Logical keywords и завершение Logical Level 1

1. **Binary records и C99 API.**
   - Добавлена append-only optional section 116 `ATHENA_PACKAGE_SECTION_LOGICAL_KEYWORDS_1` для feature 109. `athena_css3_logical_keyword_t` имеет стабильные 12 bytes: preorder node, declaration index, property, kind, specified value, containing-block writing mode/direction, physical value, CSS-wide flags и reserved byte.
   - Реализованы `athena_css3_logical_keyword_at` и `athena_css3_logical_keyword`: indexed и sorted node/property lookup, compile-off `NOT_COMPILED`, runtime-off `UNSUPPORTED_FEATURE`, malformed records `UNSUPPORTED_FORMAT`. Проверяются property/kind/specified value, physical range, direction, flags и declaration ranges.
   - Baker получил bounded vector с reserve/reset/enable-growth и records для восьми logical values. Старые section IDs и strides не менялись; предыдущие packages получили новую пустую optional section.

2. **Float, clear, text-align и caption-side.**
   - Реализованы `float: inline-start/end`, `clear: inline-start/end`, `text-align: start/end` и `caption-side: inline-start/end`. Property IDs 236–243 используют bounded lookup, priority arrays увеличены до 244.
   - Float/clear/caption mapping использует containing block; text-align — writing mode самого элемента. Alias priorities синхронизированы с physical `float`, `clear`, `text-align` и `caption-side`, поэтому source order, specificity и `!important` работают при смешивании logical и physical declarations.
   - Для vertical floats normal-flow advance отключён. `close_box` использует фактические physical width/height после Writing Modes transform, а не proxy-размеры. Horizontal siblings после floating root не получают лишний flow correction; clear получает правильный transformed bottom.
   - Empty inline-block boxes получают font-derived baseline и участвуют в start/end alignment даже при отсутствии glyphs. Реализовано bounded box alignment без выделения памяти и без нового parallel layout engine.

3. **Executable evidence и Brave.**
   - Создан `tests/cases/001265_css3_logical_keywords`: C99 smoke, compile-disabled smoke, reference RGBA writer и D3D11 parity smoke. Core содержит **28 sorted records**, pixel — **8 records**; invalid profile и duplicate manifest отклоняются.
   - Core package: **14 912 bytes / 36 sections / 64 commands**, FNV-1a `0x0649151C`. Pixel package: **7 552 bytes / 35 sections / 8 commands**, FNV-1a `0xDA604033`; reference RGBA — `0x253474C5`. Оба загружаются двумя sequential reads.
   - Brave **159.1.101.68** подтверждает **24 computed values** и **5 float positions**. Logical floats, clear и три empty inline-block cases дают **0 / 307 200 pixels**. D3D11 WARP/reference RGBA совпадает побайтово.
   - Четыре caption values имеют отдельный documented Chromium delta: Brave возвращает `top` для `caption-side:inline-start/end` и physical `left/right`. Спецификация разрешает logical values при поддержке left/right; Athena поддерживает их и выполняет mapping. Delta не выдаётся за browser equality.
   - `tools/logical1_keywords_evidence.py` проверяет repeated/reversed/CRLF determinism, records, caption values, inline-block baseline, browser metadata/PNG identity и per-pixel threshold. `tools/check_manifests.py` включает отдельный keyword validator и duplicate-key guard.

4. **Registry, previous packages и offline integration.**
   - `float`, `clear`, `text-align` и `caption-side` связаны с новым executable golden. Итог: **1 265 numbered cases**, **2 370 partial mappings**, **1 099 registry cases / 208 PASS**. Эти четыре свойства уже имели PASS evidence, поэтому общий PASS count не изменился.
   - Предыдущие Logical packages обновлены с пустой section 116: dimensions **6 080 bytes / 33 sections**, `0xFC49A385`; edges **9 664 bytes / 35 sections**, `0x449DD33F`, pixel `0xFBC3F551`; borders **11 008 bytes / 34 sections**, `0x0674F88A`, pixel **4 544 bytes**, `0x36F7C145`; radius **34 sections**, core `0xA812AE3E`, pixel `0xF0576B31`. Их behavior/RGBA assertions проходят.
   - Committed solutions перегенерированы: **352 projects VS2013/2017**, **419 projects VS2019/2022/2026**. Batch/PowerShell native runners вызывают четыре новых executables; native registration — **284 unique tests** плюс два shared disabled invocations. Обновлены `AGENTS.md`, root/IDE/case docs, `TASKS.md` и `HISTORY.md`.

5. **Финальная верификация и завершение этапа 5.10.**
   - Manifest gate: **1 265 cases**, **2 370 partial mappings**, solutions **5/5**, native registration **284** — все PASS; generator `--check` возвращает zero changed files.
   - Полный VS2026 CTest: **1 548/1 548 за 66.80 s**, включая disabled variants, applications и пять Logical corpus suites. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`.
   - Общий этап **5.10 Writing Modes/Ruby/Logical properties** завершён: dimensions, margins/padding/insets, borders, radii, float/clear, text-align и caption-side имеют executable evidence. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась. До неё — **89 пунктов**. Следующий этап — **5.11 Flexbox**.


## 2027-01-01 — Этап 5.11.1: Flexbox containers, direction/wrap и alignment

1. **Feature, binary records и C99 API.**
   - Добавлены default-on `ATHENA_FLEXBOX1_ENABLED`, feature 110 и append-only optional section 117. `athena_css3_flex_container_t` занимает стабильные 12 bytes: preorder node, display declaration, block/inline display, direction, wrap, justify-content, align-items, align-content, bit flags и reserved byte.
   - Реализованы `athena_css3_flex_container_at` и `athena_css3_flex_container`: indexed и binary node lookup, validation диапазонов/inline agreement/взаимоисключающих CSS-wide flags/sorted unique nodes/declarations/stride/version. Compile-off возвращает `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`, malformed records — `UNSUPPORTED_FORMAT`.
   - Добавлены internal property IDs 244–248 для `flex-direction`, `flex-wrap`, `justify-content`, `align-items` и `align-content`; priority arrays увеличены до 249 без изменения прежних IDs, section layouts или strides.

2. **Cascade и итеративный layout.**
   - Baker получил bounded vector с reserve/reset/enable-growth и independent `flexbox1` directive. Поддерживаются `display:flex/inline-flex`, четыре directions, три wrap values, шесть justify values, пять align-items, семь align-content, `normal`, `inherit`, `initial`, `unset`, source order, `!important` и invalid-value rejection.
   - Layout выполняется двумя линейными проходами по direct children: line formation/free-space computation и placement. Поддержаны row/column reverse, wrapping/wrap-reverse, main/cross distribution, automatic cross stretch, empty-block/first-run baseline inputs и nested containers в reverse preorder.
   - Перемещение использует существующие contiguous subtree ranges для boxes/texts/glyphs/list images без рекурсии, parallel DOM или hidden cache. Item counters используют `uint16_t`, поэтому 8-bit overflow при >255 children устранён. Пакет хранит готовую геометрию; matched loading не повторяет layout.
   - Для direct flex-item solid rectangles reference и D3D11 после zoom округляют обе render edges к ближайшему device pixel через section-117 binary lookup. Serialized CSS float geometry и paint validation сохраняются; общий raster path других документов не меняется.

3. **Executable case и Brave evidence.**
   - Создан `tests/cases/001266_css3_flexbox` с C99 API/cascade smoke, compile-disabled smoke, reference geometry/RGBA writer и D3D11 parity smoke. Core содержит **34 records**, pixel — **15 records / 45 item rectangles**; invalid profile и duplicate manifest отклоняются.
   - Core package: **35 520 bytes / 32 sections**, FNV-1a `0xF34689DD`. Pixel package: **24 192 bytes / 32 sections / 45 commands/batches/draw calls**, `0xBAB95CAA`; reference RGBA — `0x272DD595`. Оба загружаются двумя sequential reads.
   - Brave **159.1.101.68** подтверждает **34 core computed profiles** и **15 pixel computed profiles**. Chromium `normal`, `flow-start` и `flow-end` нормализуются к эффективным Flexbox values только при сравнении. До snapping было 140 fractional-edge differences; после scoped исправления результат — **0 / 307 200 pixels**. D3D11 WARP/reference RGBA и render stats совпадают побайтово.
   - `tools/flexbox1_evidence.py` проверяет repeated/reversed/CRLF determinism, records, browser metadata/PNG identity, точную нулевую pixel difference и backend parity. `tools/check_manifests.py` содержит отдельный Flexbox validator. `tools/capture_brave.py` дополнен Flexbox computed fields.

4. **Logical compatibility и registry.**
   - Logical packages получили пустую optional section 117 и новые directory identities: dimensions **6 144 bytes / 34 sections**, `0x89BE507D`; edges **9 664/36** `0x9FC98FA0`, pixel **4 416/36** `0x2A532905`; borders **11 008/35** `0x87AAFCF9`, pixel **4 544/35** `0x7BB921FD`; radius **6 272/35** `0xD0BFFC82`, pixel **3 968/35** `0x5D7F502E`; keywords **14 976/37** `0x5B328215`, pixel **7 552/36** `0x8AE1AFBD`. Все пять suites повторно прошли geometry/RGBA/Brave/D3D11 assertions.
   - Registry связывает `display`, `flex-direction`, `flex-wrap`, `justify-content`, `align-items` и `align-content` с executable golden. Итог: **1 266 numbered cases**, **2 370 partial mappings**, **1 099 registry cases / 210 PASS**. Более широкие CSS Align cases остаются `IMPLEMENTING`.
   - Committed solutions перегенерированы: **357 projects VS2013/2017**, **424 projects VS2019/2022/2026**. Native runners вызывают четыре новых executables; registration — **288 unique tests** плюс два shared disabled invocations. Обновлены `AGENTS.md`, root/IDE/case docs, `docs/css-flexbox-1.md`, `TASKS.md` и `HISTORY.md`.

5. **Финальная верификация и границы этапа.**
   - Manifest gate: **1 266 cases**, **2 370 partial mappings**, solutions **5/5**, native registration **288** — все PASS; registry generator `--check` возвращает zero changed files. Flexbox и все Logical evidence `--check` воспроизводимы.
   - Полный VS2026 CTest на финальном дереве: **1 553/1 553 за 57.14 s**, включая disabled variants, applications и Flexbox corpus. Повторный committed VS2026 native verifier после counter/flag fixes завершился `Native solution verification passed: vs26` с exit code 0.
   - Flex grow/shrink/basis, `order`, `align-self`, flex shorthands, intrinsic automatic sizing, min/max flex resolution, general writing-mode/RTL flex layout, complete Flexbox Level 1, full WPT и общий browser-identical raster PASS не объявляются. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась. До неё — **88 пунктов**. Следующий пункт — **5.11.2 Flex items и main-axis sizing**.


## 2027-01-01 — Этап 5.11.2: Flex items и main-axis sizing

1. **Item records и C99 API.**
   - Добавлена append-only optional section 118 для feature 110. `athena_css3_flex_item_t` занимает стабильные 18 bytes: preorder node, declaration index, signed order, Q8 grow/shrink, Q4 basis length/percentage, align-self, basis kind, shorthand/CSS-wide flags и reserved byte.
   - Реализованы `athena_css3_flex_item_at` и `athena_css3_flex_item`: indexed и binary node lookup, sorted unique validation, basis kind/ranges, declaration provenance и взаимоисключающие flags. Compile-off — `NOT_COMPILED`, runtime-off — `UNSUPPORTED_FEATURE`, malformed records — `UNSUPPORTED_FORMAT`.
   - Item records создаются для каждого direct flex item, включая defaults. Старые section IDs, strides и Display3 order ID 149 сохранены; новые internal IDs 249–254 добавлены только append-only.

2. **Shorthands, order и layout algorithm.**
   - Реализованы `order`, все `align-self` values, grow/shrink/basis, `flex`, `flex-flow`, `normal`, inherit/initial/unset, cascade и invalid rejection. Numeric-only shorthand canonical basis — `0%`; explicit unitless zero basis — `0px`. Basis поддерживает auto/content/length/percentage/mixed calc.
   - Переиспользуемый bounded vector стабильно сортирует item indices по order. Line formation использует clamped hypothetical sizes. Flexible resolution выбирает grow/shrink один раз по initial hypothetical sum, замораживает inflexible items, считает remaining free space от frozen target и unfrozen flex base sizes, распределяет grow/scaled shrink и замораживает min/max по знаку total violation.
   - `align-self:auto` использует container `align-items`; остальные values переопределяют его. Paint использует существующий stable z-order sort с item order и positioned z-index priority. Overlap fixture подтверждает order-modified top color.

3. **Executable evidence и исправления по Brave.**
   - Создан `tests/cases/001267_css3_flex_items` с C99 API/cascade smoke, compile-disabled smoke, reference geometry/RGBA writer и D3D11 parity smoke. Core содержит **37 item records / 9 flex-flow containers**, pixel — **40 item records / 39 visible commands**; один shrink3 item имеет нулевую ширину и не создаёт paint command.
   - Core package: **17 728 bytes / 33 sections**, FNV-1a `0x3452A549`. Pixel package: **25 728 bytes / 33 sections / 39 commands/batches/draw calls**, `0x76C16717`; reference RGBA — `0xA39F41A5`. Оба загружаются двумя sequential reads.
   - Brave **159.1.101.68** подтверждает **37 item computed profiles**, **5 flex-flow profiles** и freeze rectangles **60/120/120**. Max case — **80/220**, equal shrink — thirds, weighted shrink — `66.6667/33.3333/0`. Итоговое сравнение — **0 / 307 200 pixels**, D3D11/reference RGBA и stats совпадают побайтово.
   - Во время разработки исправлены clamp-before-basis, односторонний violation check и remaining free space от target sizes. Финальный алгоритм соответствует pinned specification: remaining free space от unfrozen flex base sizes, min freezing при positive total violation, max freezing при negative total violation.
   - Clip validation теперь принимает либо stored `right - x`, либо exact right/bottom edge. Это устраняет float cancellation при больших fractional x и сохраняет обе binary representations; 11 временных regressions в старых paint/position/reference suites устранены без tolerance.

4. **Compatibility, registry и offline integration.**
   - Прежний Flexbox core/pixel обновлён: **37 056 / 25 024 bytes / 33 sections**, `0x1C103B55` / `0x9B0D346C`, включая **84 / 45 default item records**. Его 34 container и 15 pixel container assertions, exact Brave pixels и D3D11 parity сохранены.
   - Logical packages получили пустую section 118: dimensions **6 144 bytes / 35 sections**, `0x68413255`; edges **9 664/37** `0x101E08E0`, pixel **4 416/37** `0x7E63C9A5`; borders **11 008/36** `0xBB365DE0`, pixel **4 544/36** `0xFAC592C3`; radius **6 272/36** `0x78547988`, pixel **3 968/36** `0x54870349`; keywords **14 976/38** `0xBA895A96`, pixel **7 552/37** `0x5C716418`. Все suites повторно прошли behavior/RGBA/Brave assertions.
   - Registry связывает `flex`, `flex-flow`, grow/shrink/basis и `align-self` с новым golden. Итог: **1 267 numbered cases**, **2 370 partial mappings**, **1 099 registry cases / 215 PASS**. Solutions — **361 projects VS2013/2017**, **428 projects VS2019/2022/2026**; native registration — **292 unique tests** плюс два shared disabled invocations. Обновлены `AGENTS.md`, root/IDE/case docs, `docs/css-flexbox-1.md`, `TASKS.md` и `HISTORY.md`.

5. **Финальная верификация и границы этапа.**
   - Manifest gate: **1 267 cases**, **2 370 partial mappings**, solutions **5/5**, native registration **292** — все PASS; registry generator `--check` возвращает zero changed files. Flexbox item/container и все Logical evidence `--check` воспроизводимы.
   - Полный VS2026 CTest: **1 558/1 558 за 59.61 s**, включая disabled variants, applications и обе Flexbox corpus suites. Committed VS2026 native verifier завершился `Native solution verification passed: vs26` с exit code 0.
   - Intrinsic automatic container sizing, общие margin/border/padding interactions, general writing-mode/RTL flex layout, complete Flexbox Level 1, full WPT и общий browser-identical raster PASS не объявляются. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась. До неё — **87 пунктов**. Следующий пункт — **5.11.3 Intrinsic sizing и полный Flexbox1 profile**.


## 2027-01-01 — Этап 5.11.3.1: Text-free intrinsic Flexbox sizing

1. **Intrinsic container/item dimensions без нового ABI.**
   - Реализованы empty и nested auto dimensions, inline/absolute shrink-to-fit, row/column auto containers, wrapping и content-based cross sizes. Используются существующие feature 110 и sections 117/118 со стабильными 12/18-byte records; новый ID, stride или parallel layout engine не потребовался.
   - `bases_` хранит content basis, `sizes_` — outer target. Line formation использует clamped hypothetical sizes. Grow/shrink выбирается один раз; remaining free space считается от frozen target и unfrozen flex base sizes с outer adjustment. Min/max freezing выполняется по знаку total violation.
   - Content-box добавляет padding/border один раз; border-box сохраняет specified outer size. Container content origin использует одну border-сторону, inner/outer dimensions — обе. Whitespace-only records без фактических glyphs не вызывают text fallback; существующий fallback сохраняется при glyphs.

2. **Numbered executable case и Brave.**
   - Создан `tests/cases/001268_css3_flex_intrinsic` с C99 API/geometry smoke, compile-disabled smoke, reference RGBA writer и D3D11 parity smoke. Fixture содержит **11 flex containers**, **24 item records** и **23 named DOMRects**, включая nested auto height **45px**, min/max, basis и margin/border cases.
   - Package: **22 400 bytes / 34 sections**, FNV-1a `0x1DE087FE`; reference RGBA `0x9139CE75`. Brave **159.1.101.68** подтверждает все DOMRects и **0 / 307 200 pixels**. D3D11 WARP/reference RGBA и статистика совпадают побайтово.
   - `tools/flexbox1_intrinsic_evidence.py` проверяет inventory/geometry, real browser metadata/PNG, repeated/reversed/CRLF determinism, exact raster comparison и два negative manifests. `tools/check_manifests.py` содержит отдельный intrinsic validator; CMake/CTest и committed VS projects зарегистрированы.
   - Clip validation принимает stored `right - x` и exact right/bottom edge, сохраняя обе float representations без ослабления malformed-input проверок.

3. **Совместимость предыдущих goldens и offline solutions.**
   - `001266`: core **37 056 bytes / 33 sections**, `0x95BEBB32`; pixel **25 024 bytes**, `0x9B0D346C`, RGBA `0x272DD595`. `001267`: core **17 728 bytes / 33 sections**, `0x599D0AFA`; pixel **25 728 bytes**, `0x76C16717`, RGBA `0xA39F41A5`. Freeze остаётся **60/120/120**, max — **80/220**; browser/raster/backend assertions проходят.
   - Logical packages содержат пустую section 118: dimensions `0x68413255`; edges `0x101E08E0`/`0x7E63C9A5`; borders `0xBB365DE0`/`0xFAC592C3`; radius `0x78547988`/`0x54870349`; keywords `0xBA895A96`/`0x5C716418`. Все прежние behavior/RGBA assertions сохранены.
   - Итог: **1 268 numbered cases**, **2 370 partial mappings**, registry **1 099 cases / 215 PASS**, generator `--check` — zero changed files. Solutions — **363/363/430/430/430**, native registration — **294** плюс два shared disabled invocations. Обновлены `AGENTS.md`, root/IDE/case docs, `docs/css-flexbox-1.md` и `TASKS.md`.

4. **Финальная верификация и следующий подэтап.**
   - Manifest gate — **1 268 cases**, solutions **5/5**, native registration **294** — PASS. Полный VS2026 CTest: **1 561/1 561 за 51.86 s**, включая applications и disabled variants. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`, exit code 0. Flexbox/Logical evidence checks воспроизводимы.
   - Общий **5.11.3** остаётся открытым: intrinsic text shaping, general writing-mode/RTL flex layout, baseline details, complete Flexbox Level 1 и full WPT не объявляются. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **86 пунктов**. Следующий подэтап — **5.11.3.2 Writing-mode/RTL и intrinsic text sizing**.


## 2027-01-01 — Этап 5.11.3.2: Flexbox writing modes, RTL и intrinsic Ahem text

1. **Writing-mode/RTL layout и auto dimensions.**
   - Flexbox main-start теперь учитывает `direction: rtl`: row меняет физическое направление, row-reverse сохраняет обратный порядок, column следует block axis. `flexbox1_rtl` использует существующие writing3 records либо bounded inherited CSS direction lookup без новых runtime tables.
   - Horizontal/vertical geometry проходит существующий линейный Writing Modes transform. Проверены vertical-lr/vertical-rl, row/column reverse и физические root dimensions.
   - `flexbox1_auto_dimension` отображает logical main/cross part на физическое CSS `width`/`height` после writing-mode transform. Cross stretch использует тот же helper, поэтому vertical item с definite inline size и auto block size получает корректный physical cross size.

2. **Intrinsic text advances и baseline.**
   - Убран прежний text fallback в intrinsic measurement: text extent вычисляется из линейных text/glyph records и Q4 run advances. Ahem full-em advance применяется при Flexbox1 к word shaping, glyph placement и vertical writing advance, включая existing bitmap-font lookup.
   - `athena_layout_text_t::reserved` сохраняет bounded Q4 text advance; vertical two-glyph fixture имеет две inline lines по **16px**, vertical/sideways flags и soft-break на втором glyph. Ahem row items — **32/48px**, intrinsic container — **80×16px**, baseline items 10px/20px располагаются на **Y=8/0**.
   - Loader разрешает stored advances только при feature 110 в required или optional versioned bitmap. C99 negative test временно очищает оба feature bits и получает `UNSUPPORTED_FORMAT`; восстановление bit возвращает корректный layout. ABI и strides не менялись.

3. **Numbered executable evidence и Brave.**
   - Создан `tests/cases/001269_css3_flex_writing` с C99 geometry/API smoke, reference RGBA writer и D3D11 parity smoke. Compile-off покрывается существующим feature-110 test; runtime-off и sorted item lookup проверяются новым case.
   - Package: **45 696 bytes / 35 sections / 13 containers / 33 items / 9 text runs / 20 glyphs / 42 commands/batches/draw calls**, FNV-1a `0xC7CD2B8A`; reference RGBA — `0x6C285765`. Package загружается двумя sequential reads.
   - Brave **159.1.101.68** подтверждает **46/46 named DOMRects** и **0 / 307 200 pixels** при 640×480, DPR 1, `Page.captureScreenshot(fromSurface=true)`. Transparent glyphs отделяют font rasterization от geometry evidence; general shaping/font raster parity не объявляются. D3D11 WARP/reference RGBA и statistics совпадают побайтово.
   - `tools/flexbox1_writing_evidence.py` проверяет inventory, geometry, writing records, Ahem advances, glyph flags, real browser metadata/PNG, repeated/reversed/CRLF determinism и два negative manifests. Embedded `ahem.css` сохраняет byte-identical resource при CRLF variation остальных sources. `tools/capture_brave.py` добавлены computed `writingMode`/`textOrientation` fields.

4. **Integration и предыдущие suites.**
   - `tools/check_manifests.py` содержит `validate_flexbox1_writing`: identities, **46 rectangles**, exact pixels, D3D/non-Windows status, feature scope, package/raster hashes и CMake registration. `tests/manifest.txt`, CMake/CTest и committed VS projects содержат новые targets.
   - Прежние binary goldens не изменились. Focused Flexbox/Writing/Logical run — **45/45**; после CMake registration полный VS2026 CTest — **1 564/1 564 за 203.45 s**, включая applications и новый corpus.
   - Registry generator: **1 099 cases / 215 PASS / 2 370 partial mappings**, zero changed files. Solutions — **365/365/432/432/432**, native registration — **296** плюс два shared disabled invocations. Обновлены `AGENTS.md`, root/IDE/case docs и `docs/css-flexbox-1.md`.

5. **Финальная верификация и границы этапа.**
   - Manifest gate: **1 269 cases**, **2 370 mappings**, solutions **5/5**, native registration **296** — PASS. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`, включая финальную форму C99 assertions.
   - Во время разработки исправлены const-correctness helpers, optional-feature bitmap validation и проверка per-line vertical advance; временный validation trace удалён до gate. Full compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **85 пунктов**.
   - Общий **5.11.3** остаётся открытым. Следующий подэтап — **5.11.3.3**: automatic minimum size, indefinite percentage basis, anonymous text items, auto margins, baseline sets, static positioned children, remaining min/max-content contributions и executable Brave inventory.


## 2027-01-01 — Этап 5.11.3.3.1: Automatic minimum main size и word reflow

1. **Automatic minimum без новых serialized records.**
   - Добавлены `flexbox1_minimums_` и `flexbox1_minimum_clamp`: reusable bounded vector на **256 float slots** с теми же memory resource, growth/reset/reserve правилами и 16-bit item indices, что у существующих Flexbox scratch vectors. Binary ABI/section IDs и двухпроходная загрузка сохранены.
   - Default `min-width:auto`/`min-height:auto` работает даже при отсутствии Sizing3 record. Explicit min length отключает automatic mode. Content-based minimum учитывает specified size suggestion, padding/border adjustment и существующий max clamp.
   - Все пять точек line formation/hypothetical/flexible resolution используют общий minimum clamp. Grow/shrink freezing по знаку total violation сохранён; min не может превысить соответствующий max.

2. **Ahem min/max-content и final-size reflow.**
   - Text extent учитывает full-em advances всех runs одного item, включая run после whitespace. Min-content собирает самое длинное непрерывное слово по glyph whitespace flags; soft line breaks больше не разрывают unbreakable word.
   - Добавлен линейный `flexbox1_reflow_text` без выделения памяти и рекурсии. После окончательного main/cross sizing и baseline placement текст заново располагается в фактическом content box: unbreakable word остаётся на одной строке, breakable `AB CD` переносится перед `CD`.
   - Vertical `AB` в `001269` теперь остаётся одним inline word: glyphs `(540,80)` и `(540,96)` совпадают с Brave, soft break отсутствует. Q4 run advances обновляются по фактической последней строке.

3. **Executable case и Brave evidence.**
   - Создан `tests/cases/001270_css3_flex_min_size`: **9 containers / 10 items / 19 named DOMRects / 10 text runs / 40 glyphs / 20 commands / 18 batches/draw calls**. Package — **34 880 bytes / 34 sections**, FNV-1a `0xB91D61CD`; reference RGBA — `0xE0B16FB5`; два sequential reads.
   - Проверены unbreakable **80px**, specified **20px**, max **48px**, breakable **40px**, zero-basis **80px**, explicit 0/10/70px minima и два nested column items по **20px** в container 30px.
   - Brave **159.1.101.68** подтверждает **19/19 DOMRects**, **40/40 per-character glyph positions** и **0 / 307 200 pixels**. D3D11 WARP/reference RGBA и statistics побайтово совпадают. Repeated/reversed/CRLF bakes детерминированы, два invalid manifests отклоняются.
   - `tools/flexbox1_min_size_evidence.py` проверяет records, advances, glyphs, browser metadata/PNG и pixel identity; `tools/check_manifests.py` содержит отдельный validator. CMake/CTest и committed VS solutions зарегистрированы.

4. **Regression предыдущих fixtures и integration.**
   - Первый полный прогон дал **1 566/1 567**: изменился `001267` core из-за корректного automatic minimum у nested 10px items. Новый core FNV-1a — `0x241554B2`; `order-inherit-parent/child` теперь имеют 10px вместо чрезмерного shrink. Browser-backed pixel package `0x76C16717` и RGBA `0xA39F41A5` сохранены, freeze 60/120/120 и D3D parity проходят.
   - `001269` получил package FNV-1a `0x406FE355` после исправления unbroken-word reflow; RGBA `0x6C285765`, все **46 DOMRects**, exact Brave pixels и D3D parity сохранены.
   - Обновлены CMake/CTest, `tests/manifest.txt`, `tools/check_manifests.py`, committed solutions и документация. Итог: **1 270 numbered cases**, **2 370 mappings**, registry **1 099 / 215 PASS**, solutions **367/367/434/434/434**, native registration **298**.

5. **Финальная верификация и следующий подэтап.**
   - После обновления core golden полный VS2026 CTest: **1 567/1 567 за 163.34 s**, включая applications и все Flexbox corpora. Manifest gate: **1 270 cases**, solutions **5/5**, native registration **298** — PASS; registry generator — zero changed files.
   - Committed VS2026 native verifier завершился `Native solution verification passed: vs26` с exit code 0. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **84 пункта**.
   - Общий **5.11.3.3** остаётся открытым. Следующий подэтап — **5.11.3.3.2**: indefinite percentage basis, anonymous text items, auto margins, baseline sets, static positioned children, scroll-container automatic minimum и remaining min/max-content contributions.


## 2027-01-01 — Этап 5.11.3.3.2.1: Auto margins и intrinsic percentage/calc basis

1. **Auto margins через существующие compact records.**
   - Добавлены `flexbox1_auto_sides` и `flexbox1_margin`: binary lookup section 97 возвращает auto mask, fixed margin берётся из linear box, auto side даёт ноль до free-space distribution. Новые serialized types, IDs и runtime caches не потребовались.
   - Исправлено повторное использование resolved normal-flow margins: раньше auto margin участвовал как fixed в flex base и снова при placement, из-за чего два items получали нулевую ширину. Теперь base, line formation, clamp и remaining free space используют нулевые auto sides.
   - Main-axis auto slots считаются независимо по битам left/right/top/bottom. Каждый получает равную долю positive free space до `justify-content`; negative free space даёт ноль. Cross-axis auto margins используют line cross space вместо обычного alignment. Reverse учитывает physical start/end.

2. **Intrinsic percentage/calc basis и text ownership.**
   - Inline intrinsic container сохраняет max-content main size до flex resolution. Percentage item **25%** получает **10px**, `calc(20px + 25%)` — **30px** при container **40px**, что подтверждено Brave.
   - `flexbox1_text_extent` и `flexbox1_text_minimum` получили semantic parent lookup: text records учитываются только когда их parent совпадает с owner node. Это устранило двойной подсчёт descendants и regression `text-row` **160px** вместо **80px**.
   - Default auto margin lookup и `shrink_main_size` работают на существующих vectors/linear boxes; binary ABI и двухпроходная загрузка сохранены.

3. **Numbered case и Brave evidence.**
   - Создан `tests/cases/001271_css3_flex_margins`: **11 containers / 12 items / 23 named DOMRects / 12 commands/batches/draw calls**. Package — **12 544 bytes / 33 sections**, FNV-1a `0x441AFCDF`; RGBA — `0x2A7F77C5`; два sequential reads.
   - Проверены both/start/end margins **80/160/0**, три auto slots по **40px** для двух items **40/120**, cross **40/80/0**, negative free space, row-reverse **280**, percentage **10** и calc **30** при container **40**.
   - Brave **159.1.101.68** подтверждает **23/23 DOMRects** и **0 / 307 200 pixels**. D3D11/reference RGBA и statistics побайтово совпадают. Repeated/reversed/CRLF bakes детерминированы, два invalid manifests отклоняются.
   - `tools/flexbox1_margins_evidence.py` проверяет geometry, auto masks, basis records, real browser metadata/PNG и exact pixels. `tools/check_manifests.py` содержит отдельный validator; CMake/CTest и committed solutions обновлены.

4. **Финальная верификация и границы этапа.**
   - Полный VS2026 CTest: **1 570/1 570 за 261.78 s**, включая applications и все Flexbox suites. Manifest gate: **1 271 cases**, **2 370 mappings**, solutions **5/5**, native registration **300** — PASS. Registry: **1 099 / 215 PASS**, generator — zero changed files. Solutions: **369/369/436/436/436**. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`, exit code 0.
   - Во время разработки исправлены auto-slot masks, повторное сложение resolved margins, intrinsic container size и descendant text ownership. Temporary trace удалён до финального gate.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **83 пункта**. Vertical auto margins, anonymous items, baseline sets, static positioned children, scroll-container automatic minimum и complete Flexbox не объявляются.


## 2027-01-01 — Этап 5.11.3.3.2.2.1: Vertical auto margins

1. **Logical mapping auto sides.**
   - Physical CSS margin bits отображаются в logical main/cross axes перед free-space distribution. Vertical-lr/vertical-rl выбирают block start, `direction` — inline start, flex reverse и wrap-reverse — соответствующий end.
   - Main slots по-прежнему используют section 97 masks и равные доли positive free space; cross auto margins используют line cross space. Существующий Writing Modes transform выдаёт финальные physical boxes без нового layout tree или serialized records.
   - Horizontal auto-margin algorithm и binary ABI сохранены; vertical slot count отделяет inline axis от block axis.

2. **Numbered case и Brave evidence.**
   - Создан `tests/cases/001272_css3_flex_vertical_margins`: **8 containers / 8 items / 16 named DOMRects / 8 commands/batches/draw calls**. Package — **10 112 bytes / 34 sections**, FNV-1a `0xEB3C9D7F`; reference RGBA — `0xD41B8BC5`; два sequential reads.
   - Vertical rows с двумя auto main margins размещают item **20px** на **Y=90** в container 200px. Vertical columns размещают item **40px** на **X=80**. Cross auto margins центрируют на **X=30/Y=40**. RTL и row-reverse с `margin-top:auto` размещают item на **Y=440** в container Y=400.
   - Brave **159.1.101.68** подтверждает **16/16 DOMRects** и **0 / 307 200 pixels**, включая vertical-rl cross-start **X=200**. D3D11/reference RGBA и statistics побайтово совпадают. Repeated/reversed/CRLF bakes детерминированы, два invalid manifests отклоняются.
   - `tools/flexbox1_vertical_margins_evidence.py` проверяет geometry, masks, writing/direction records, real browser metadata/PNG и exact pixels. `tools/check_manifests.py` содержит отдельный validator; CMake/CTest и committed solutions обновлены.

3. **Финальная верификация и следующий этап.**
   - Полный VS2026 CTest: **1 573/1 573 за 289.47 s**, включая applications и все Flexbox suites. Manifest gate: **1 272 cases**, **2 370 mappings**, solutions **5/5**, native registration **302** — PASS. Registry: **1 099 / 215 PASS**, generator — zero changed files. Solutions: **371/371/438/438/438**. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`, exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **82 пункта**. Следующий этап — **5.11.3.3.2.2.2**: anonymous text flex items без serialized DOM nodes, baseline sets, static positioned children и remaining min/max-content contributions.


## 2027-01-01 — Этап 5.11.3.3.2.2.2: Anonymous direct-text flex items

1. **Bounded anonymous scratch representation.**
   - Добавлен `flexbox1_anonymous_`: reusable vector `athena_layout_box_t` с reserve/growth/reset и binary node lookup. Каждый nonempty direct text node становится scratch flex item; whitespace-only nodes пропускаются. Anonymous items получают default flex properties через существующий `flexbox1_item` fallback.
   - Serialized DOM nodes, layout boxes и section 118 не содержат anonymous records: fixture хранит только четыре element records. Новые ABI IDs и runtime caches не используются.
   - Unified `flexbox1_box` выбирает serialized element box или sorted scratch record. Intrinsic basis, automatic minimum, line formation, baseline и final placement используют один lookup.

2. **Placement и text reflow.**
   - Final target записывается в anonymous scratch перед linear text reflow. Это устранило сохранение исходных block-flow координат: second inline run теперь начинается на **X=72**, baseline run — на **Y=108**.
   - Initial anonymous cross size использует одну max-content line; wrap с `align-content:stretch` даёт браузерную line cross size **18px**. Text advances и soft-break flags обновляются по фактическому final size.
   - Binary ownership остаётся ясным: text metrics фильтруются по owner node, descendants не учитываются повторно.

3. **Numbered case и Brave evidence.**
   - Создан `tests/cases/001273_css3_flex_anonymous`: **4 containers / 4 element records / 6 anonymous items / 7 text runs / 15 glyphs / 11 commands / 10 batches/draw calls**. Package — **29 120 bytes / 34 sections**, FNV-1a `0x57B08503`; RGBA — `0xB65008C5`; два sequential reads.
   - Проверены direct text до/после элемента, 64px anonymous word и wrap, 10px/20px baseline и column. Brave **159.1.101.68** подтверждает **8/8 DOMRects**, **15/15 glyph positions** и **0 / 307 200 pixels**. D3D11/reference RGBA и statistics побайтово совпадают.
   - Repeated/reversed/CRLF bakes детерминированы, два invalid manifests отклоняются. `tools/flexbox1_anonymous_evidence.py` и отдельный manifest validator проверяют geometry, advances, glyph metrics, browser PNG и exact pixels. CMake/CTest и committed solutions обновлены.

4. **Финальная верификация и следующий этап.**
   - Полный VS2026 CTest: **1 576/1 576 за 189.88 s**, включая applications и все Flexbox suites. Manifest gate: **1 273 cases**, **2 370 mappings**, solutions **5/5**, native registration **304** — PASS. Registry: **1 099 / 215 PASS**, generator — zero changed files. Solutions: **373/373/440/440/440**. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`, exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **81 пункт**. General inline-sequence wrapping, baseline sets, static positioned children и complete Flexbox не объявляются. Следующий этап — **5.11.3.3.3**.


## 2027-01-01 — Этап 5.11.3.3.3: First/last baseline sets

1. **Baseline flags и independent groups.**
   - Добавлены `ATHENA_CSS3_FLEX_CONTAINER_LAST_BASELINE` и `ATHENA_CSS3_FLEX_ITEM_LAST_BASELINE` со значением `0x10` и masks `31`. Существующие 12/18-byte strides и значения `baseline` сохранены, поэтому новые serialized records не потребовались.
   - `first baseline` использует первый text run; `last baseline` — последний nonempty run, нижний край line и максимальный descent. Independent groups поддерживают `align-self:first baseline` при container last baseline и inherited automatic alignment.
   - Auto cross height вычисляется из line records: две строки по 10px занимают 20px. Unbreakable soft-wrapped glyphs не увеличивают height искусственно.

2. **Correct relocation после trailing empty elements.**
   - Исправлен `css2_page_shift`: trailing `<br>` с нулевым `text_count` больше не обрывает последующий text run. Диапазон расширяется только для direct text children того же DOM parent, поэтому pagination не затрагивает следующие документы/страницы.
   - Исправлено различие `layout_box.parent` (box index) и DOM parent node index через `boxes_[parent].node_index`. CSS2 pages, Fragmentation и прежний anonymous suite подтверждены отдельным четырёхкратным targeted run.

3. **Numbered case и Brave evidence.**
   - Создан `tests/cases/001274_css3_flex_baselines`: **5 containers / 10 items / 15 named DOMRects / 13 glyphs / 22 commands / 18 batches/draw calls**. Package — **32 896 bytes / 36 sections**, FNV-1a `0xA0178CC7`; reference RGBA — `0x470D24C5`; два sequential reads.
   - First baseline — **8/0**, last baseline — **38/40**, independent override — **100/140**, inherited group — **238/240**, empty fallback — **346/340**. Brave **159.1.101.68** подтверждает **15/15 DOMRects**, **13/13 glyph positions** и **0 / 307 200 pixels**. D3D11/reference RGBA и statistics побайтово совпадают.
   - Repeated/reversed/CRLF bakes детерминированы, два invalid manifests отклоняются. `tools/flexbox1_baselines_evidence.py` и отдельный validator проверяют flags, geometry, advances, browser metadata/PNG и exact pixels. CMake/CTest и committed solutions обновлены.

4. **Финальная верификация и следующий этап.**
   - Первый полный прогон выявил три regressions: CSS2 pages, Fragmentation и anonymous wrap. После ограничения text range и line-height calculation targeted corpus **4/4** проходит. Повторный полный VS2026 CTest: **1 579/1 579 за 181.43 s**, включая applications и все Flexbox suites.
   - Manifest gate: **1 274 cases**, **2 370 mappings**, solutions **5/5**, native registration **306** — PASS. Registry: **1 099 / 215 PASS**, generator — zero changed files. Solutions: **375/375/442/442/442**. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`, exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **80 пунктов**. General inline-sequence wrapping и complete Flexbox не объявляются. Следующий этап — **5.11.3.4**: static positioned children, scroll-container automatic minimum и remaining min/max-content contributions.


## 2027-01-01 — Этап 5.11.3.4: Static positioned flex children

1. **Out-of-flow и static-position alignment.**
   - Absolute/fixed children исключены из `flexbox1_order_` и section 118. `flexbox1_out_of_flow` использует существующий Position3 record либо CSS declaration fallback, без нового ABI.
   - `flexbox1_static_position` вычисляет auto main offsets из `justify-content`, cross offsets из `align-items`. Single-item space-around центрирует, reverse использует main-start, specified insets сохраняются, fixed не выравнивается по flex container.
   - Empty flex line тоже вызывает static-position pass, поэтому absolute-only containers обрабатываются. Vertical static positioning остаётся отдельным этапом.

2. **Numbered case и Brave evidence.**
   - Создан `tests/cases/001275_css3_flex_static_position`: **7 containers / 1 actual flex item / 14 out-of-flow boxes / 15 named DOMRects / 8 commands/batches/draw calls**. Package — **8 448 bytes / 33 sections**, FNV-1a `0x58B0A501`; RGBA — `0x586A24E5`; два sequential reads.
   - Center — **80,40**, end — **160,80**, start — **0,0**, single-item around — **80,40**, insets — **10,15**, reverse — **160,0**, fixed — **0,0**, normal sibling — **240,450**.
   - Brave **159.1.101.68** подтверждает **15/15 DOMRects** и **0 / 307 200 pixels**. D3D11/reference RGBA и statistics побайтово совпадают. Repeated/reversed/CRLF bakes детерминированы, два invalid manifests отклоняются.
   - `tools/flexbox1_static_position_evidence.py` и отдельный manifest validator проверяют geometry, container values, out-of-flow inventory, browser metadata/PNG и exact pixels. CMake/CTest и committed solutions обновлены.

3. **Финальная верификация и следующий этап.**
   - Полный VS2026 CTest: **1 582/1 582 за 276.04 s**, включая applications и все Flexbox suites. Manifest gate: **1 275 cases**, **2 370 mappings**, solutions **5/5**, native registration **308** — PASS. Registry: **1 099 / 215 PASS**, generator — zero changed files. Solutions: **377/377/444/444/444**. Committed VS2026 native verifier завершился `Native solution verification passed: vs26`, exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **79 пунктов**. Vertical static positioning и complete Flexbox не объявляются. Следующий этап — **5.11.3.5**: scroll-container automatic minimum и remaining min/max-content contributions.



## 2027-01-01 — Этап 5.11.3.5: Scroll-container automatic minimum

1. **Automatic minimum по physical overflow axes.**
   - Добавлен `layout_builder::flexbox1_scroll_container`: существующие Overflow3 records либо CSS declaration lookup определяют hidden/scroll/auto на любой из двух axes. При scroll container `flexbox1_automatic_minimum` возвращает ноль до specified/max clamps; visible и clip сохраняют content minimum.
   - Single-axis hidden учитывает computed auto на другой axis. Row fixtures проверяют нулевую width для hidden/scroll/auto/x-hidden/y-hidden; column fixtures — нулевую height. Visible и clip сохраняют Ahem max-content **80px**.
   - Реализация использует linear records и не добавляет serialized IDs, ABI changes, runtime caches или allocations при matched load.

2. **Исправление ordered clip lookup.**
   - Новый loader smoke первоначально отклонил package: solid background после precomputed overflow clips создавал duplicate clip для `overflow:clip` и out-of-order clip для visible item.
   - `append_background_layers` теперь определяет закрытый порядок clips и повторно использует существующий `clip_for_box_` вместо duplicate/out-of-order append. Clip section строго отсортирована по `box_index`; package загружается за два sequential reads.
   - Исправление проверено reference и D3D11 WARP: RGBA и command/batch/draw statistics совпадают побайтово.

3. **Numbered case и Brave evidence.**
   - Создан `tests/cases/001276_css3_flex_scroll_min`: **9 containers / 9 items / 26 overflow records / 8 ordered clips / 18 named DOMRects / 11 text runs / 39 glyphs / 13 commands / 11 batches / 4 draw calls**. Package — **34 432 bytes / 37 sections**, FNV-1a `0x3FB16F4D`; RGBA — `0xBB21DBC5`.
   - Все items имеют `flex-basis:0px`, поэтому результат изолирует automatic minimum. Семь scroll-container items получают zero main size; visible и clip — **80px**.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **18/18 DOMRects**, **39/39 per-character glyph positions**, **0 / 307 200 pixels**. Повторный real capture добавил text metrics; PNG SHA-256 проверяется manifest gate.
   - `tools/flexbox1_scroll_evidence.py` выполняет real repeated bake, reversed/CRLF bake с неизменными embedded Ahem resources, два negative manifests, geometry/glyph/overflow/clip checks, exact Brave pixel comparison и D3D11 parity. Добавлены C99 smoke, D3D11 smoke, CTest corpus и отдельный `check_manifests.py` validator.

4. **Финальная верификация и следующий этап.**
   - Focused CTest — **3/3**. Полный VS2026 CTest — **1 585/1 585 за 76.18 s**, включая applications и все существующие suites. Manifest gate: **1 276 cases**, **2 370 mappings**, solutions **5/5**, native registration **310** — PASS; registry generator — **1 099 cases / 215 PASS**, zero changed files. Solutions: **379/379/446/446/446**.
   - Committed VS2026 PowerShell verifier завершился `Native solution verification passed: vs26` с exit code 0 после сборки solution и **310 native tests**. Первый `.bat` launch через Git Bash не выполнил verifier и не засчитан; прямой committed verifier дал фактический PASS.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **78 пунктов**. Complete intrinsic min/max-content contributions, general inline-sequence wrapping и complete Flexbox не объявляются. Следующий этап — **5.11.3.6**.



## 2027-01-01 — Этап 5.11.3.6: Min/max-content flex basis

1. **Append-only intrinsic basis records.**
   - В существующий 18-byte `athena_css3_flex_item_t` добавлены `ATHENA_CSS3_FLEX_BASIS_MIN_CONTENT=5` и `ATHENA_CSS3_FLEX_BASIS_MAX_CONTENT=6`; strides, section IDs и старые numeric values не изменены.
   - `flexbox1_basis_data` распознаёт оба keyword в longhand и flex shorthand. C99 validation принимает kinds 5/6 только с нулевыми Q4 length/percentage, отклоняя numeric payload и values выше 6.
   - `flexbox1_min_content` вычисляет longest unbreakable word через существующие glyph/whitespace records и linear child contributions. `flexbox1_basis` использует общий intrinsic path без нового runtime cache или allocations при matched load.

2. **Unwrapped max-content и final reflow.**
   - Первый bake выявил ошибку: прежний `flexbox1_text_extent` выбирал самую широкую уже soft-wrapped строку **48px** вместо max-content **80px**.
   - Добавлен `flexbox1_text_maximum`: runs одного DOM text node суммируются до неперенесённой max-content ширины, text-node границы сохраняются, vertical/cross-size paths не изменяются. `flexbox1_intrinsic_main` использует это измерение для max-content contributions.
   - CSS Text3 early guard теперь пропускает bounded final reflow только для min/max-content basis. Остальные basis сохраняют прежний Text3 path. Все **40/40 glyph positions** после исправления совпали с Brave, включая trailing space width 0 на first line и полную однострочную последовательность max-content.

3. **Numbered case и Brave evidence.**
   - Создан `tests/cases/001277_css3_flex_content_basis`: **8 containers / 8 items / 8 ordered clips / 16 named DOMRects / 24 text runs / 40 glyphs / 32 commands / 16 batches/draw calls**. Package — **34 304 bytes / 37 sections**, FNV-1a `0xC69B9368`; RGBA — `0xFDB0AAC5`; два sequential reads.
   - Min-content — **32px**, max-content — **80px**; `width:10px` не заменяет intrinsic basis. Min+shrink остаётся **32px**, max+shrink даёт **40px**, explicit min повышает до **48px**, explicit max ограничивает **24px**.
   - Brave **159.1.101.68**, 640×480, DPR 1, `fromSurface=true`: **16/16 DOMRects**, **40/40 glyph positions**, exact computed keywords и **0 / 307 200 pixels**. D3D11/reference RGBA и statistics совпадают.
   - `tools/flexbox1_content_basis_evidence.py` проверяет repeated/reversed/CRLF determinism, неизменные embedded Ahem resources, два negative manifests, geometry/glyphs/records/clips, browser metadata/PNG и exact pixels. Добавлены C99/D3D11 smoke, CTest corpus и отдельный manifest validator.

4. **Проверенные gates.**
   - Focused CTest — **3/3**. Полный VS2026 CTest — **1 588/1 588 за 67.10 s**, включая applications и все прежние suites; regressions и golden changes в других cases не потребовались.
   - Manifest gate: **1 277 cases**, **2 370 mappings**, solutions **5/5**, native registration **312** — PASS. Registry: **1 099 / 215 PASS**, generator — zero changed files. Solutions: **381/381/448/448/448**.

5. **Committed native verifier и следующий этап.**
   - Committed VS2026 solution собран с **0 warnings / 0 errors**; PowerShell verifier завершил **312 native tests** и вывел `Native solution verification passed: vs26` с exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **77 пунктов**. Column/nested intrinsic contributions, general inline-sequence wrapping и complete Flexbox не объявляются. Следующий этап — **5.11.3.7**.



## 2027-01-01 — Этап 5.11.3.7: Column intrinsic block size

1. **Column min/max-content profile.**
   - Создан `tests/cases/001278_css3_flex_column_content`: шесть column containers/items с `AB CD`, stretched inline size **40px** и embedded Ahem. Проверяются kinds 5/6, specified-height independence и explicit min/max clamps без изменения binary schema.
   - Brave **159.1.101.68** подтверждает **32px** block size для обоих basic intrinsic режимов и **48px/12px** для min/max clamps. `height:10px` не заменяет intrinsic basis; cross-axis width остаётся **40px**.

2. **Исправление block extent между soft-wrapped runs.**
   - Первый bake давал **48px** вместо **32px**: `flexbox1_text_extent` считал standalone whitespace run дополнительной строкой, хотя run находился на той же линии, что и предшествующее слово.
   - Добавлен `flexbox1_text_block_extent`: linear lookup вычисляет расстояние от top первого glyph run до bottom последнего run. Общие cross-size и baseline helpers сохранены; intrinsic min/max helpers используют фактический Y range без recursion или cache.
   - После исправления все **12/12 DOMRects** и **30/30 glyph positions** совпали с Brave. Trailing space на first line имеет browser-compatible zero width.

3. **Executable evidence и регистрация.**
   - Package — **32 064 bytes / 37 sections / 6 containers / 6 items / 6 ordered clips / 18 text runs / 30 glyphs / 24 commands / 12 batches/draw calls**, FNV-1a `0x26349C5B`; RGBA — `0xA1156A85`; два sequential reads.
   - Brave pixels — **0 / 307 200**; D3D11/reference RGBA и statistics совпадают. `tools/flexbox1_column_content_evidence.py` проверяет repeated/reversed/CRLF determinism, embedded resources, два negative manifests, geometry/glyphs/records/clips и exact PNG comparison.
   - Добавлены C99/D3D11 smoke, CTest corpus, отдельный manifest validator и GUID `272/273` во все committed solutions. Focused CTest — **3/3**. Manifest gate: **1 278 cases**, **2 370 mappings**, solutions **5/5**, native registration **314** — PASS. Registry: **1 099 / 215 PASS**, solutions **383/383/450/450/450**.

4. **Полный VS2026 gate.**
   - Полный CTest — **1 591/1 591 за 65.54 s**, включая applications и все существующие suites; другие golden packages не изменились.
   - Финальная документация обновлена: horizontal min/max-content сохраняет свой профиль, column block extent выделен в отдельный case; nested/general vertical intrinsic не объявляются.

5. **Committed verifier и следующий этап.**
   - Committed VS2026 PowerShell verifier завершил **314 native tests** и `Native solution verification passed: vs26` с exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **76 пунктов**. Следующий этап — **5.11.3.8**: nested intrinsic contributions и box model вложенных children.



## 2027-01-01 — Этап 5.11.3.8: Nested intrinsic contributions

1. **Box-model contributions вложенных children.**
   - Создан `tests/cases/001279_css3_flex_nested_content`: шесть containers/items, text children с **4px padding + 2px border**, definite **70px** sibling, nested `max-width:40px` и два column children. Embedded Ahem используется для min/max-content измерений.
   - Text contribution теперь передаётся в существующий `flexbox1_clamp` как content size: clamp сам добавляет padding/border и применяет nested maximum. Это устранило потерю **12px** и последующее двойное добавление **12px** при relayout.
   - Min/max single child — **44/92px**, definite sibling поднимает min-multi до **70px**, nested max clamp формирует **52px**. Column contributions суммируются до **72px**.

2. **Nested relayout и ownership текстового reflow.**
   - Добавлен bounded `flexbox1_nested_layout`: direct children получают auto width через sizing clamp, text reflow, block extent и последовательные Y positions. Следующий definite sibling размещается после фактической height, column second — на `Y=178`.
   - Parent direct-text reflow больше не затирает уже обработанные child glyph coordinates. Все **21/21 DOMRects** и **31/31 glyph positions** совпали с Brave, включая **6px** content origin от padding/border.
   - Loader сначала отклонил package из-за text commands без inherited clip. `append_text` теперь выполняет максимум 256 шагов parent lookup и наследует ближайший clip; batch keys формируются после этого и совпадают с loader expectations. Diagnostic trace удалён, temporary patched binary не используется в evidence.

3. **Executable evidence и регистрация.**
   - Package — **35 520 bytes / 38 sections / 6 containers / 6 items / 8 ordered clips / 19 text runs / 31 glyphs / 34 commands / 22 batches/draw calls**, FNV-1a `0x307A431A`; RGBA — `0x3DB29285`; два sequential reads.
   - Brave **159.1.101.68**, 640×480, DPR 1: **0 / 307 200 pixels**; D3D11/reference RGBA и statistics совпадают. `tools/flexbox1_nested_content_evidence.py` проверяет repeated/reversed/CRLF determinism, embedded resources, два negative manifests, все rects/glyphs/records/clips, text clip inheritance и exact PNG comparison.
   - Добавлены C99/D3D11 smoke, CTest corpus, отдельный manifest validator и GUID `274/275`. Focused CTest — **3/3**. Manifest gate: **1 279 cases**, **2 370 mappings**, solutions **5/5**, native registration **316** — PASS. Registry: **1 099 / 215 PASS**, solutions **385/385/452/452/452**.

4. **Полный VS2026 gate.**
   - Полный CTest — **1 594/1 594 за 51.44 s**, включая applications и все существующие suites. Прежние packages и goldens не потребовали изменений.
   - Документация обновлена: direct nested box-model contributions и inherited text clips подтверждены; deep inline sequences и general vertical writing не объявляются.

5. **Committed verifier и следующий этап.**
   - Committed VS2026 PowerShell verifier завершил **316 native tests** и `Native solution verification passed: vs26` с exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **75 пунктов**. Следующий этап — **5.11.3.9**: deep inline sequences и general vertical intrinsic contributions.



## 2027-01-01 — Этап 5.11.3.9: Mixed inline sequences

1. **Intrinsic measurement и inline flow.**
   - Создан `tests/cases/001280_css3_flex_inline_sequence`: direct text + inline-block + direct text, padded inline-block и два inline-block siblings. Проверяются min/max widths **32/128**, **38/134**, **64/160** с embedded Ahem.
   - `flexbox1_inline_maximum` суммирует max-content по inline sequence; `flexbox1_inline_layout` выполняет shrink-to-fit, bounded wrap и sibling placement через существующий reflow с cursor/line-height параметрами. Anonymous nested text использует scratch records и не попадает в serialized DOM.
   - Trailing collapsed space исключается из shrink-to-fit inline-block, но сохраняется как отдельный inter-element contribution. Baseline offset padded child составляет **3px** и откатывается при переносе следующего sibling.

2. **Background-only clip и pixel gate.**
   - Добавлен append-only `ATHENA_LAYOUT_INLINE_SEQUENCE=0x0100` без изменения binary strides. Background-only clip не создаётся для marked sequence при `overflow:visible` на обеих axes; настоящие overflow/position clips сохраняются.
   - Первый raster gate выявил **512 pixels / 0.1667%** в области 64×8: второй min-blocks inline-block заканчивался на `Y=148`, parent item — на `Y=140`. После отделения background-only clip вся область совпала с Brave. Следующая проверка учла, что visible modes сериализуются как records, поэтому проверяются сами modes.
   - Финал: **0 / 307 200 pixels**, D3D11/reference RGBA и statistics совпадают. Package — **35 904 bytes / 38 sections / 8 ordered clips / 24 text runs / 52 glyphs / 40 commands / 32 batches/draw calls**, FNV-1a `0xF9C11252`; RGBA — `0xBD79BF85`; два sequential reads.

3. **Ownership evidence и регистрация.**
   - Brave подтверждает **20/20 DOMRects** и **40/40 non-whitespace glyph positions** по `(owner, codepoint)`. Глобальный DOM order не подменяется visual run order; **12 whitespace records** разобраны отдельно, включая один zero-area collapsed record.
   - `tools/flexbox1_inline_sequence_evidence.py` проверяет repeated/reversed/CRLF determinism, embedded resources, два negative manifests, rects/glyphs/records/layout flags/clips, real browser metadata и exact PNG. Добавлены C99/D3D11 smoke, CTest corpus и отдельный manifest validator.
   - Manifest gate сначала обнаружил неверный счётчик 18 вместо **20 named rectangles**; счётчик исправлен без изменения fixture. Focused CTest — **3/3**. Итоговый manifest: **1 280 cases**, **2 370 mappings**, solutions **5/5**, native registration **318**, registry **1 099 / 215 PASS**, solutions **387/387/454/454/454**.

4. **Regression guard для прежних packages.**
   - Первый полный прогон дал **1 595/1 597**: `001277` и `001278` изменили clip inventory, потому что inline flag сначала помечал и plain text items. `ATHENA_LAYOUT_INLINE_SEQUENCE` теперь устанавливается только при наличии inline-block, поэтому plain text сохраняет прежний layout и binary identity.
   - Повторный targeted прогон `content_basis + column_content + inline_sequence` — **3/3 PASS**, включая восстановленные прежние hashes и новый inline case.

5. **Committed verifier и следующий этап.**
   - Полный VS2026 CTest после сужения inline flag — **1 597/1 597 за 57.98 s**. Committed PowerShell verifier завершил **318 native tests** и `Native solution verification passed: vs26` с exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **74 пункта**. Следующий этап — **5.11.3.10**: general vertical intrinsic и static positioning.

6. **Дополнение roadmap по памяти и PMR.**
   - В `TASKS.md` добавлены **1.2.2/1.2.3** и **1.7.4/1.7.5**: versioned per-manager limits, zero-reallocation configuration, graceful deterministic streaming с incomplete status и bounded diagnostics через caller callback/in-document debug-view. Strict OOM/debug assert — opt-in.
   - По уточнению требования целевой container — **только один `athena::vector`** с полным C++20-compatible `std::pmr::vector` API и функциональностью. Inline/contiguous/chunked являются внутренними storage policies, а не отдельными vector types или adapters. Эти пункты только запланированы и не объявляются реализованными.



## 2027-01-01 — Этап 5.11.3.10: Vertical intrinsic sizing

1. **Vertical-lr/rl row and column profiles.**
   - Создан `tests/cases/001281_css3_flex_vertical_intrinsic`: шесть containers/items с `AB CD`, vertical-lr/rl row и vertical-lr column, embedded Ahem. Все **12 DOMRects** совпали с Brave уже при первом bake: vertical row min/max height — **32/80px**, column width — **32px** при height **60px**.
   - `flexbox1_vertical_reflow_text` использует существующий bounded reflow; дополнительные сложные line splitting и pre-transform X correction были отклонены после сравнения с browser.

2. **Post-transform glyph correction.**
   - Первый bake показал, что vertical-rl X coordinates отличаются на один em. Pre-transform сдвиг X действительно менял итоговый Y, поэтому был удалён.
   - Scoped correction теперь применяется в конце `writing3_apply`, когда physical positions уже вычислены: для vertical-rl min/max basis X уменьшается на font size. Vertical-lr positions не меняются. Все **30/30 glyph positions** и **0 / 307 200 pixels** подтверждены Brave **159.1.101.68**, D3D11/reference parity побайтовый.

3. **Executable evidence и регистрация.**
   - Package — **32 512 bytes / 38 sections / 6 containers / 6 items / 6 ordered clips / 18 text runs / 30 glyphs / 24 commands / 12 batches/draw calls**, FNV-1a `0x27857940`; RGBA — `0x1D57BDC5`; два sequential reads.
   - `tools/flexbox1_vertical_intrinsic_evidence.py` проверяет repeated/reversed/CRLF determinism, embedded resources, два negative manifests, rects/glyphs/records/clips, real browser metadata и exact PNG. Добавлены C99/D3D11 smoke, CTest corpus и отдельный manifest validator.
   - Focused CTest — **3/3**. Manifest gate: **1 281 cases**, **2 370 mappings**, solutions **5/5**, native registration **320**, registry **1 099 / 215 PASS**, solutions **389/389/456/456/456**. Deep nested inline/general vertical intrinsic и complete Flexbox не объявляются.

4. **Полный VS2026 gate.**
   - Полный CTest — **1 600/1 600 за 61.27 s**, включая applications и все существующие suites. Прежние goldens не потребовали изменений.
   - Deep nested inline/general vertical intrinsic и complete Flexbox не объявляются. Следующий этап — vertical static positioning и оставшиеся intrinsic interactions.

5. **Committed verifier и следующий этап.**
   - Committed VS2026 PowerShell verifier завершил **320 native tests** и `Native solution verification passed: vs26` с exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **73 пункта**. Следующий этап — **5.11.3.11**: vertical static-position children и deep inline interactions.



## 2027-01-01 — Этап 5.11.3.11: Vertical static-position children

1. **Post-transform static-position resolution.**
   - Создан `tests/cases/001282_css3_flex_vertical_static`: пять containers с vertical-lr/rl, center/end, physical insets и fixed child с normal sibling.
   - Добавлен `flexbox1_vertical_static_position` после `writing3_apply`: auto main offsets используют `justify-content`, cross offsets — `align-items`, а `top/left/right/bottom` сохраняют физический CSS смысл. Absolute/fixed children не входят в flex line formation и section 118.
   - Initial X/Y main-cross assignment был проверен отдельно: row main идёт в Y, cross — в X; column main идёт в X, cross — в Y.

2. **Numbered case и Brave evidence.**
   - Vertical-lr center — **10,40**, vertical-rl center — **210,40**, end — **420,80**, inset — **7,205**, fixed — **0,0**, normal sibling — **200,200**. Все **11/11 DOMRects** совпали с Brave **159.1.101.68**, **0 / 307 200 pixels**, D3D11/reference parity побайтовый.
   - Package — **7 808 bytes / 35 sections / 5 containers / 1 actual flex item / 5 out-of-flow children / 6 commands/batches/draw calls**, FNV-1a `0xD0156817`; RGBA — `0xB564B3A5`; два sequential reads.
   - `tools/flexbox1_vertical_static_evidence.py` проверяет repeated/reversed/CRLF determinism, два negative manifests, rects/records, browser metadata/PNG и exact pixels. Добавлены C99/D3D11 smoke, CTest corpus и отдельный manifest validator.

3. **Регистрация и focused gate.**
   - Добавлены GUID `27A/27B` во все committed solutions, C99/D3D11 smoke и CTest corpus. Focused CTest — **3/3**.
   - Manifest gate: **1 282 cases**, **2 370 mappings**, solutions **5/5**, native registration **322**, registry **1 099 / 215 PASS**, solutions **391/391/458/458/458**. Nested vertical/deep inline intrinsic и complete Flexbox не объявляются.

4. **Полный VS2026 gate.**
   - Полный CTest — **1 603/1 603 за 60.51 s**, включая applications и все существующие suites. Прежние goldens не потребовали изменений.
   - Nested vertical/deep inline intrinsic и complete Flexbox не объявляются.

5. **Committed verifier и следующий этап.**
   - Committed VS2026 PowerShell verifier завершил **322 native tests** и `Native solution verification passed: vs26` с exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **72 пункта**. Следующий этап — **5.11.3.12**: deep inline interactions и acceptance оставшегося bounded Flexbox profile.



## 2027-01-01 — Этап 5.11.3.12: Deep inline interactions и bounded Flexbox acceptance

1. **Исследование nested inline и vertical profiles.**
   - Создан `tests/cases/001283_css3_flex_deep_inline`: два horizontal flex items с direct text, nested inline-block, padding/border и siblings, а также два vertical-lr items с nested block text и min/max-content basis.
   - Real Brave **159.1.101.68** capture зафиксировал **16 DOMRects**, computed basis и per-character metrics при **640×480 / DPR 1**.
   - Исходный baker уже давал точные nested vertical heights **86/38px** и physical glyph positions. Горизонтальный max-content был **118px вместо 150px**: direct-text measurement не учитывал вклад текста вложенного inline-block.

2. **Iterative measurement и layout.**
   - Добавлены `flexbox1_inline_measure`, `flexbox1_inline_size`, `flexbox1_inline_flow_height`, `flexbox1_inline_prepare` и `flexbox1_deep_inline_layout` в `tools/athena_bake.cpp`.
   - Bottom-up reverse-preorder проход вычисляет nested intrinsic widths; последующий preorder проход разрешает shrink-to-fit по доступному пространству с min-content floor. Reverse-preorder height pass учитывает wrapped text и уже вычисленные child boxes.
   - Preorder placement использует существующие linear boxes/text runs, курсоры и baselines. Рекурсия, второй layout tree, новые heap containers, persistent cache и binary record extensions не потребовались.
   - Диагностический прогон выявил trailing whitespace, связанный text builder с предыдущим inline-block. Terminal direct-text run теперь trim'ится для intrinsic contribution, а существующий `flexbox1_inline_trailing` учитывает межэлементный пробел один раз. Повторное добавление padding/border к auto height устранено вычитанием outer adjustment перед sizing clamp.

3. **Numbered executable evidence и браузерная точность.**
   - Max item — **150px**, outer — **70×22px**, inner — **32×16px**, last — **118,3**. Min item — **38px**, outer — **38×38px**, last — **260,54**. Nested vertical max/min — **86/38px**.
   - Все **16/16 DOMRects** и **20/20 non-whitespace glyph positions** совпали с Brave; восемь whitespace records, включая один collapsed zero-area record, проверены отдельно. Pixel diff — **0 / 307 200**, D3D11/reference RGBA и statistics совпадают побайтово.
   - Package — **34 176 bytes / 39 sections / 4 containers/items / 8 ordered clips / 16 text runs / 28 glyphs / 32 commands / 26 batches/draw calls**, FNV-1a `0x13DCA029`; RGBA — `0xB06B3545`; matched load — два sequential reads.
   - `tools/flexbox1_deep_inline_evidence.py` проверяет repeated/reversed/CRLF determinism, два negative manifests, exact geometry/glyphs/records/clips, real browser metadata/PNG и RGBA identity. C99 smoke проверяет все deterministic glyph positions и render stats; D3D11 smoke проверяет parity.
   - Прежний `001280` mixed-inline golden сначала выявил ошибочные 96px вместо 80px из-за двойного trailing-space contribution. После scoped fix прежние package/RGBA evidence и `001281` vertical golden проходят без изменений.

4. **Регистрация и полный VS2026 gate.**
   - Добавлены GUID `27C/27D` во все committed solutions, C99/D3D11 smoke и CTest corpus. Focused CTest — **3/3 за 1.14 s**.
   - Полный VS2026 CTest — **1 606/1 606 за 53.26 s**, включая applications и все существующие suites.
   - Manifest gate: **1 283 cases**, **2 370 mappings**, solutions **5/5**, native registration **324**, registry **1 099 / 215 PASS**, solutions **393/393/460/460/460**. Feature generator — zero changed files.
   - Committed VS2026 PowerShell verifier собрал solution и завершил **324 native tests**, `Native solution verification passed: vs26`, exit code 0.

5. **Границы и следующий этап.**
   - Этап является acceptance evidence для bounded deep-inline/nested-vertical profile. General writing-mode inline layout, shaping, complete Flexbox Level 1 и full WPT не объявляются.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **71 пункт**. Следующий этап — **5.12 Grid**: tracks, placement, spanning, alignment и intrinsic sizing.



## 2027-01-01 — Этап 5.12.1: Explicit Grid tracks и placement

1. **Подготовка профиля и Brave oracle.**
   - Начат этап **5.12 Grid** после публикации Flexbox `a4b4beaa`. Общий этап разбит на explicit placement, spanning, track sizing, alignment и acceptance.
   - Создан `tests/cases/001284_css3_grid_explicit`: три 100×50px containers с двумя columns и 20/30px rows. Fixed tracks — **40/60px**, percentage — **25%/75%**, definite item — `grid-column: 2; grid-row: 2`.
   - Real Brave **159.1.101.68** при **640×480 / DPR 1** подтвердил 11 DOMRects: percentage widths **25/75px**, definite item **440,20,60,30**, auto sibling **440,0,60,20**. Нормативные ссылки — CSS Grid 1 explicit grids, track sizing и auto-placement algorithm.

2. **Append-only binary/C99 расширение.**
   - Добавлены `ATHENA_GRID1_ENABLED` с default-on поведением, feature **111** и sections **119–121**. Старые IDs, strides и packages не изменены.
   - `athena_css3_grid_container_t`, `athena_css3_grid_track_t` и `athena_css3_grid_item_t` занимают ровно **12 bytes**. Используются 16-bit node/track/line indices, 8-bit axis/kind/span/flags и signed Q4 length/percentage.
   - Добавлены indexed и lookup C99 APIs для containers/tracks/items. Validation проверяет section version/stride, sorted nodes, track ownership/axis/order/counts, declaration ranges, one-based lines/spans, cascade flags и reserved bytes.
   - Compile-time disabled variant возвращает `NOT_COMPILED` для всех шести lookups; runtime-disabled extension возвращает `UNSUPPORTED_FEATURE`. Smoke изменяет reserved byte в payload и подтверждает `UNSUPPORTED_FORMAT` с последующим восстановлением.

3. **Bounded baker layout и диагностика.**
   - `grid1_append_tracks` выполняет два прохода по declaration tokens: validation/count и append. Fixed length/percentage/calc components используют существующий `box3_atom`; unsupported track functions не попадают в explicit-only records.
   - `grid1_append_container` связывает contiguous column/row tracks по 16-bit `first_track`; `grid1_append_item` сохраняет positive numeric `grid-column`/`grid-row` и default span=1.
   - `grid1_apply` сначала резервирует definite items, затем выполняет row-flow auto placement через lookup по уже размещённым item records. Occupancy matrix и второй layout tree не создаются. Track sizes/origins и final boxes записываются в существующие linear vectors.
   - Первый `OUT_OF_MEMORY` был вызван отсутствием новых vectors в `ready_` growth/reserve chain, а не placement algorithm. Vectors подключены к той же bounded memory policy с reserves 64/256. Последующий `INVALID_STATE` был вызван обработкой items чужого container вместо `continue`; фильтр parent исправлен.
   - C99 validator сначала ошибочно отклонял несколько tracks одной axis как duplicate. Порядок исправлен: запрещён decreasing axis, repeated tracks внутри axis разрешены и проверяются container count/ownership.

4. **Numbered executable evidence.**
   - Package — **7 104 bytes / 34 sections / 3 containers / 12 tracks / 8 items / 8 clips / 8 commands/batches/draw calls**, FNV-1a `0xA136812A`; RGBA — `0xC53E191D`; matched load — два sequential reads.
   - Все **11/11 DOMRects** совпали с Brave, pixel diff — **0 / 307 200**. D3D11/reference RGBA и statistics совпадают побайтово.
   - `tools/grid1_explicit_evidence.py` проверяет repeated/reversed/CRLF determinism, два negative manifests, exact binary records/DOMRects, real browser metadata/PNG и RGBA identity.
   - Focused CTest — **4/4 за 1.15 s**: C99/layout/RGBA, compile-disabled API, D3D11 parity и deterministic corpus. Полный VS2026 CTest — **1 610/1 610 за 51.97 s**. Manifest checker обнаружил unbraced CHECK macro body в test source; после исправления focused gate повторён успешно.

5. **Регистрация, verifier и следующий этап.**
   - Добавлены GUID `27E/27F/280/281` для main/D3D11/disabled implementation/disabled smoke во все committed solutions.
   - Manifest gate: **1 284 cases**, **2 370 mappings**, solutions **5/5**, native registration **327**, registry **1 099 / 215 PASS**, solutions **397/397/464/464/464**. Feature generator — zero changed files.
   - Committed VS2026 PowerShell verifier собрал solution и завершил **327 native tests**, `Native solution verification passed: vs26`, exit code 0.
   - Spanning, `fr`, intrinsic/implicit tracks, alignment и complete Grid/WPT не объявляются. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **70 пунктов**. Следующий этап — **5.12.2**: longhands/shorthands, spans, negative/named lines, areas, implicit placement и `order`.



## 2027-01-01 — Этап 5.12.2.1: Numeric Grid placement и spanning

1. **Brave fixture и область подэтапа.**
   - Создан `tests/cases/001285_css3_grid_spanning`: два 120×75px containers с 30/40/50px columns и 20/25/30px rows.
   - Fixture покрывает `grid-column`/`grid-row`, start/end longhands, `span N`, negative lines, shorthand/longhand cascade, definite и automatic ranges. Named lines/areas, implicit tracks и `order` вынесены в 5.12.2.2.
   - Brave **159.1.101.68** подтвердил **8 DOMRects** при **640×480 / DPR 1**: `mixed-a` **70×20**, `mixed-b` **50×30**, `mixed-c` **70×25**, `negative-a` **90×45**, `negative-b` **30×45**, `negative-c` **30×30**.

2. **Numeric parsing и cascade.**
   - `grid1_line_value` разбирает `auto`, signed integer и `span N` в stack locals. Spans ограничены 255 tracks, lines — существующим 16-bit диапазоном.
   - `grid1_axis` обрабатывает shorthand и start/end longhands независимо для каждой стороны через `rule_priority`. Longhand может переопределить только start или end после shorthand.
   - Negative line `-1` выбирает последнюю explicit line; resolved positive lines и 8-bit spans сохраняются в существующий 12-byte `athena_css3_grid_item_t`, ABI не изменился.
   - Поддержаны комбинации start/end lines, start+end span, start span+end line и automatic span. Declaration indices и explicit/cascade bit flags сохраняются.

3. **Occupied ranges и binary validation.**
   - Auto placement проверяет, что весь requested span помещается в explicit row/column, прежде чем сканировать занятость. При одной definite axis другая axis ищет свободный range; final width/height суммирует все tracks span.
   - `athena_detail_grid_item_view` теперь связывает item с parent container через DOM preorder и отклоняет `line + span` за границей explicit grid. Smoke изменяет `column_span` на 4 для 3-column container, получает `UNSUPPORTED_FORMAT` и восстанавливает валидное значение.
   - Первый новый bake сразу совпал со всеми 8 Brave DOMRects. Прежний `001284` explicit package и RGBA остаются byte-exact.

4. **Executable evidence и полный gate.**
   - Package — **6 464 bytes / 34 sections / 2 containers / 12 tracks / 6 items / 6 clips / 6 commands/batches/draw calls**, FNV-1a `0xAFB22D4B`; RGBA — `0x5E8AD4B5`; matched load — два sequential reads.
   - Brave pixel diff — **0 / 307 200**; D3D11/reference RGBA и statistics совпадают побайтово. Repeated/reversed/CRLF determinism и два negative manifests подтверждены.
   - `tools/grid1_spanning_evidence.py`, C99/D3D11 smoke и CTest corpus зарегистрированы. Focused CTest — **3/3 за 1.02 s**, полный VS2026 CTest — **1 613/1 613 за 61.12 s**.
   - Manifest gate: **1 285 cases**, **2 370 mappings**, solutions **5/5**, native registration **329**, registry **1 099 / 215 PASS**, solutions **399/399/466/466/466**. Feature generator — zero changed files.

5. **Committed verifier и следующий этап.**
   - Добавлены GUID `282/283` во все committed solutions. Committed VS2026 verifier завершил **329 native tests**, `Native solution verification passed: vs26`, exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **69 пунктов**. Следующий этап — **5.12.2.2**: named lines/areas, implicit tracks и order-modified placement/painting.



## 2027-01-01 — Этап 5.12.2.2: Named Grid lines и areas

1. **Fixture и проверка браузерной модели.**
   - Создан `tests/cases/001286_css3_grid_named`: два 120×75px containers с 30/40/50px columns и 20/25/30px rows.
   - Первый container использует `[left]`, `[middle]`, `[right]`, `[edge]` в track lists и named axis shorthands/longhands. Второй использует `"head head ."`, `"main . rail"`, `"foot . rail"` и single-name `grid-area`.
   - Первоначальный template имел две cells на строку при трёх tracks; Brave корректно размещал rail во второй колонке. Template исправлен на три cells, после чего capture подтвердил ожидаемые 10 DOMRects. Временный debug HTML удалён и не попал в репозиторий.

2. **Named lookup без изменения binary ABI.**
   - Track parser пропускает bracket groups при подсчёте fixed tracks. Single-token `[name]` больше не поглощает следующий размер: поиск закрывающей `]` выполняется только для группы с пробелами/несколькими именами.
   - `grid1_named_line` проходит raw template declaration, связывает имена с line перед следующим track и возвращает 16-bit line для shorthand/longhand resolution.
   - `grid1_named_area` проходит quoted rows, пропускает `.` cells и вычисляет rectangular min/max row/column и 8-bit spans. Single-name `grid-area` использует эти resolved values.
   - Binary item records остаются 12-byte. Matched loading получает positive lines/spans и не выполняет name lookup или CSS parsing.

3. **Geometry и executable evidence.**
   - `lines-a` — **30×20**, `lines-b` — **90×25**, `lines-c` — **40×20**; `areas-a` — **70×20**, `areas-b` — **50×55**, `areas-c` — **30×25**, `areas-d` — **30×30**, `areas-e` — **50×20**.
   - Package — **7 552 bytes / 34 sections / 2 containers / 12 tracks / 8 items / 8 clips / 8 commands/batches/draw calls**, FNV-1a `0x94DBC5BD`; RGBA — `0x72447361`; matched load — два sequential reads.
   - Brave **159.1.101.68** подтвердил **10/10 DOMRects** и **0 / 307 200 pixels**. D3D11/reference parity побайтовый. Repeated/reversed/CRLF determinism и два negative manifests подтверждены; `001284/001285` остаются byte-exact.
   - Добавлены C99/D3D11 smoke, deterministic `tools/grid1_named_evidence.py`, CTest corpus и validator. Focused CTest — **3/3 за 0.98 s**.

4. **Полный VS2026 gate и регистрация.**
   - Полный CTest — **1 616/1 616 за 53.61 s**, включая applications и прежние suites.
   - Manifest gate: **1 286 cases**, **2 370 mappings**, solutions **5/5**, native registration **331**, registry **1 099 / 215 PASS**, solutions **401/401/468/468/468**. Feature generator — zero changed files.
   - Добавлены GUID `284/285` во все committed solutions. Committed verifier завершил **331 native test**, `Native solution verification passed: vs26`, exit code 0.

5. **Следующий этап.**
   - Implicit tracks, order-modified placement/painting и complete Grid/WPT не объявляются. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **68 пунктов**. Следующий этап — **5.12.2.3**.



## 2027-01-02 — Этап 5.12.2.3.1: Fixed implicit Grid tracks

1. **Fixture и Brave oracle.**
   - Создан `tests/cases/001287_css3_grid_implicit`: `overflow` с rows 4–5, mixed `implicit` с columns 4–5 и row 4, а также `flow` с пятью auto items в одной explicit row.
   - Fixed `grid-auto-rows` — **15px**, `grid-auto-columns` — **35px**. Brave **159.1.101.68** подтвердил **15 DOMRects** при **640×480 / DPR 1**, включая boxes за пределами explicit grid.
   - `order` вынесен в отдельный следующий этап, чтобы не смешивать implicit placement и paint-order acceptance.

2. **Auto track templates и binary flags.**
   - Добавлены `grid1_auto_tracks_`, `grid1_explicit_counts_` и `grid1_expanded_tracks_` с существующей bounded growth/reserve policy.
   - `ATHENA_CSS3_GRID_TRACK_IMPLICIT = 0x08` добавлен к track flags, `ATHENA_CSS3_GRID_TRACK_AUTO = 4` зарезервирован для последующего intrinsic sizing. Структуры остаются 12-byte, старые package records валидны.
   - C99 validation принимает implicit flags и проверяет AUTO numeric fields, contiguous `first_track`, axis ordering, counts и declaration indices.

3. **Placement и contiguous expansion.**
   - Positive explicit lines сначала увеличивают required row/column counts. Fully automatic items используют собственный cursor; items с одной automatic axis сканируют range независимо и не продвигают его.
   - При отсутствии свободной explicit cell row-flow добавляет implicit rows. Intrinsic `auto` track sizing пока возвращает `UNSUPPORTED_FEATURE` и не выдаётся за реализованный.
   - Expansion выполняется после placement: explicit+implicit columns записываются перед explicit+implicit rows. Первый вариант порядка explicit columns→rows→implicit columns→rows привёл к неверным origins mixed container и был исправлен до единого axis ordering.
   - `grid1_tracks_.swap(grid1_expanded_tracks_)` сохраняет linear records и исключает runtime pointer fixups. C99 validation подтверждает итоговый порядок.

4. **Executable evidence и регрессии.**
   - Package — **9 472 bytes / 35 sections / 3 containers / 22 tracks / 12 items / 12 clips / 12 commands/batches/draw calls**, FNV-1a `0xE26DB7C5`; RGBA — `0x5E931AFD`; matched load — два sequential reads.
   - Все **15/15 DOMRects** совпали с Brave, **0 / 307 200 pixels**. D3D11/reference parity побайтовый. `001284–001286` остаются byte-exact.
   - C99/D3D11 smoke проверяет implicit flags, lengths, contiguous first tracks, resolved lines/spans и malformed span rejection. Deterministic evidence проверяет repeated/reversed/CRLF и два negative manifests. Focused CTest — **3/3 за 0.97 s**.

5. **Полный gate и следующий этап.**
   - Полный VS2026 CTest — **1 619/1 619 за 53.84 s**.
   - Manifest gate: **1 287 cases**, **2 370 mappings**, solutions **5/5**, native registration **333**, registry **1 099 / 215 PASS**, solutions **403/403/470/470/470**. Feature generator — zero changed files.
   - Добавлены GUID `286/287` во все committed solutions. Committed verifier завершил **333 native tests**, `Native solution verification passed: vs26`, exit code 0.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **67 пунктов**. Следующий этап — **5.12.2.3.2**: stable order-modified placement и painting.



## 2027-01-02 — Этап 5.12.2.3.2: Order-modified Grid placement и painting

1. **Overlap и placement oracle.**
   - Создан `tests/cases/001288_css3_grid_order`: overlap container, три fully automatic items с DOM order 3/1/2 и definite container с дополнительным auto item.
   - Brave **159.1.101.68** подтвердил **13 DOMRects** и order-dependent painting: full-size red закрывает green, blue bottom-right рисуется последним. Auto items занимают columns в порядке green/blue/red по `order=1/2/3`.

2. **Stable order-modified placement.**
   - Добавлен bounded `grid1_order_` со stable insertion sort по существующим Display 3 `order` records. Индексы items сортируются без изменения DOM preorder или accessibility order.
   - Definite и automatic placement проходят item indices в order-modified document order. Fully automatic cursor не наследует cursor частично positioned item.
   - Обнаружено, что исходный placement запрещал overlap для definite items. Теперь definite items сохраняют назначенные области напрямую, а occupancy проверяется только при automatic placement. Это соответствует разрешённым Grid overlaps.

3. **Order-modified painting.**
   - `paint_builder` получает `display3.order` через binary lookup по grid item node и записывает его в существующий `stack_z_` по layout box index.
   - Stable command sorting используется тот же, что для Flexbox; positioned `z-index` records сохраняют установленный precedence. Новых binary fields или sections не потребовалось.
   - Package — **8 192 bytes / 34 sections / 3 containers / 14 tracks / 10 items / 10 clips / 10 commands/batches/draw calls**, FNV-1a `0x97C35A9A`; RGBA — `0x91208305`; matched load — два sequential reads.

4. **Executable evidence и полный gate.**
   - Brave подтвердил **13/13 DOMRects** и **0 / 307 200 pixels**, включая overlap. D3D11/reference parity побайтовый.
   - C99/D3D11 smoke проверяет Display 3 orders, resolved placement, tracks, malformed record rejection и render stats. Deterministic evidence проверяет repeated/reversed/CRLF и два negative manifests. Preceding packages остаются byte-exact.
   - Focused CTest — **3/3 за 1.00 s**, полный VS2026 CTest — **1 622/1 622 за 57.13 s**.
   - Manifest gate: **1 288 cases**, **2 370 mappings**, solutions **5/5**, native registration **335**, registry **1 099 / 215 PASS**, solutions **405/405/472/472/472**. Feature generator — zero changed files.

5. **Committed verifier и следующий этап.**
   - Добавлены GUID `288/289` во все committed solutions. Committed verifier завершил **335 native tests**, `Native solution verification passed: vs26`, exit code 0.
   - `fr` tracks, intrinsic `auto` tracks и complete Grid/WPT не объявляются. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **66 пунктов**. Следующий этап — **5.12.3 Track sizing**.



## 2027-01-02 — Этап 5.12.3.1: Fractional Grid tracks и gaps

1. **Fixture и точная модель.**
   - Создан `tests/cases/001289_css3_grid_fraction`: `1fr 2fr`, fixed+flex tracks с `gap: 6px 4px`, и `25% 1fr 2fr`.
   - Brave **159.1.101.68** подтвердил **13 DOMRects**: flex columns **40/80px**, rows **20/40px**, gap tracks **34/68px** с X=264/302, second row Y=16, percentage columns **30/30/60px**.

2. **Q8 flex factors и weighted sizing.**
   - Добавлены `grid1_flex_factors_` и `grid1_expanded_flex_` с bounded growth/reserve и expansion параллельно track records.
   - `grid1_flex_data` принимает positive `fr` и сохраняет factor Q8. Fixed lengths/percentages и gutters вычитаются первыми, оставшееся пространство распределяется по factors.
   - `ATHENA_CSS3_GRID_TRACK_FLEX = 5` добавлен append-only. FLEX records получают resolved Q4 sizes; matched load не выполняет CSS parsing или fraction calculation.

3. **Gutters и области.**
   - `grid1_gap_value` использует существующий bounded dimension parser для `gap`, `row-gap` и `column-gap`.
   - Shorthand mapping исправлен: первое значение — row-gap, второе — column-gap. Начальный reversed mapping дал 32.67/65.33px вместо 34/68px и был исправлен до byte-exact Brave geometry.
   - Origins включают gap после каждого non-final track, а area sizes включают gaps внутри span. Fully automatic cursor behavior прежних stages сохранён.

4. **Executable evidence и полный gate.**
   - Package — **7 808 bytes / 34 sections / 3 containers / 14 tracks / 10 items / 10 clips / 10 commands/batches/draw calls**, FNV-1a `0x09F80566`; RGBA — `0xA649C67D`; matched load — два sequential reads.
   - Brave подтвердил **13/13 DOMRects** и **0 / 307 200 pixels**. D3D11/reference parity побайтовый. Preceding packages остаются byte-exact.
   - C99/D3D11 smoke проверяет FLEX kinds, resolved sizes, placement и render stats. Deterministic evidence проверяет repeated/reversed/CRLF и два negative manifests. Focused CTest — **3/3 за 0.97 s**, полный VS2026 CTest — **1 625/1 625 за 62.94 s**.
   - Manifest gate: **1 289 cases**, **2 370 mappings**, solutions **5/5**, native registration **337**, registry **1 099 / 215 PASS**, solutions **407/407/474/474/474**. Feature generator — zero changed files.

5. **Committed verifier и следующий этап.**
   - Добавлены GUID `28A/28B` во все committed solutions. Committed verifier завершил **337 native tests**, `Native solution verification passed: vs26`, exit code 0.
   - `repeat`, `minmax`, intrinsic `auto` tracks и complete Grid/WPT не объявляются. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **65 пунктов**. Следующий этап — **5.12.3.2 Repeat и minmax**.



## 2027-01-02 — Этап 5.12.3.2: Repeat и minmax

1. **Fixture и Brave oracle.**
   - Создан `tests/cases/001290_css3_grid_repeat_minmax`: repeated 40px columns/30px rows, fixed 40px minimum с 1fr/2fr, repeated `minmax(20px, 1fr)` с fixed 50px track.
   - Brave **159.1.101.68** подтвердил **16 DOMRects**: minmax columns **40/50/100**, rows **50/100**, combined **55/55/50** и **45px rows**.

2. **Bounded repeat expansion.**
   - Добавлены `grid1_repeat_source` и `grid1_source_expansion_`: fixed-count `repeat(...)` разворачивается потоково без AST/рекурсии и std::string.
   - Expanded records получают `ATHENA_CSS3_GRID_TRACK_REPEAT = 0x20`; combined repeat+minmax получает `0x30`.
   - Parser сначала использовал исходный `text.size` и обрезал третий повтор. После перехода на expanded `source_size` все repeated tracks и остальные cases стали соответствовать Brave.

3. **Minmax records и free-space algorithm.**
   - Добавлены parallel `grid1_min_tracks_` и `grid1_expanded_min_tracks_` с Q4 minimum dimensions и `ATHENA_CSS3_GRID_TRACK_MINMAX = 0x10`.
   - Non-flex minimum clamp учитывается до распределения free space. Flex tracks распределяют остаток по Q8 factors и затем применяют minimum. Это одновременно даёт fixed 40px, fractional 50/100px и combined 55px.
   - `grid1_minmax_data` разбирает min/max через bounded dimension/flex helpers и сериализует resolved Q4 main size; matched load не выполняет parsing.

4. **Executable evidence и полный gate.**
   - Package — **9 216 bytes / 34 sections / 3 containers / 15 tracks / 13 items / 13 clips / 13 commands/batches/draw calls**, FNV-1a `0x58CD0595`; RGBA — `0x378D67D3`; matched load — два sequential reads.
   - Все **16/16 DOMRects** совпали с Brave, **0 / 307 200 pixels**. D3D11/reference parity побайтовый. Preceding packages остаются byte-exact.
   - C99/D3D11 smoke проверяет kinds, flags, resolved geometry и render stats. Deterministic evidence проверяет repeated/reversed/CRLF и два negative manifests. Focused CTest — **3/3 за 0.96 s**, полный VS2026 CTest — **1 628/1 628 за 65.25 s**.
   - Manifest gate: **1 290 cases**, **2 370 mappings**, solutions **5/5**, native registration **339**, registry **1 099 / 215 PASS**, solutions **409/409/476/476/476**. Feature generator — zero changed files.

5. **Committed verifier и следующий этап.**
   - Добавлены GUID `28C/28D` во все committed solutions. Committed verifier завершил **339 native tests**, `Native solution verification passed: vs26`, exit code 0.
   - Intrinsic `auto` tracks и complete Grid/WPT не объявляются. Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **64 пункта**. Следующий этап — **5.12.3.3 Intrinsic tracks**.




## 2027-01-02 — Этап 5.12.3.3: Intrinsic Grid tracks и content contributions

1. **Fixture и Brave oracle.**
   - Создан `tests/cases/001291_css3_grid_intrinsic`: `auto 1fr` с implicit min-content column/max-content row, `min-content 1fr` и `max-content 1fr`; embedded Ahem 16px, transparent glyphs.
   - Brave **159.1.101.68** подтвердил **10 DOMRects** и **19/19 glyph positions** при 640×480/DPR 1. Automatic columns=32/56/32, rows=16/16/32; min-content column=32 с двумя строками по 16px и second row=28; max-content column=80 с second column=40 и second row=44.
   - Зафиксировано, что implicit intrinsic row потребляет пространство до `fr`, а text-bearing `1fr` сохраняет automatic min-content minimum 16px. Первоначальная модель без implicit contribution и automatic minimum была скорректирована по реальному Brave capture.

2. **Append-only track parsing и binary representation.**
   - Добавлены `ATHENA_CSS3_GRID_TRACK_MIN_CONTENT=6` и `ATHENA_CSS3_GRID_TRACK_MAX_CONTENT=7`; AUTO=4 и FLEX=5 сохраняют source kind и resolved nonnegative Q4 size в прежнем 12-byte record.
   - `grid1_track_data` объединяет bounded parsing lengths/percentages/calc/fr/auto/min/max; `grid1_minmax_data` использует тот же helper для minimum и maximum. Implicit intrinsic expansion больше не отклоняется как `UNSUPPORTED_FEATURE`.
   - `athena_detail_grid_track_view` допускает resolved Q4 sizes для intrinsic kinds, сохраняя проверки stride/count/order/flags/ownership. Section IDs 119–121 и старые packages не изменены; matched load по-прежнему выполняет два sequential reads без parsing/text measurement.

3. **Linear intrinsic measurement и text reflow.**
   - `grid1_content_size` вычисляет single-span direct-text contributions через существующие linear helpers без нового дерева, рекурсии, persistent cache или allocations.
   - Columns разрешаются первыми; automatic item widths применяются, glyphs переносятся по resolved width, затем вычисляются row contributions. `1fr` без explicit minmax minimum использует min-content contribution text-bearing item.
   - Grid подключён к существующему full-em Ahem path и compact `text.reserved`; `athena_layout_open` принимает эти baked metrics при feature 111 через `grid1_metrics`. Новых static/global variables не добавлено.

4. **Executable evidence и rendering parity.**
   - Package — **30 848 bytes / 37 sections / 3 containers / 14 tracks / 7 items / 7 clips / 11 text runs / 19 glyphs / 18 commands / 12 batches/draw calls**, FNV-1a `0x153E87A7`; RGBA — `0x9417FFC5`.
   - C99 smoke проверяет все 10 rectangles, 19 glyphs, track kinds/sizes/flags, C99 indexed/lookup APIs, malformed intrinsic record rejection, две sequential reads и render statistics. D3D11/reference RGBA и statistics совпадают побайтово.
   - Brave comparison — **0 / 307 200 pixels**, threshold 0.1%, фактический результат 0. Repeated/reversed/CRLF bakes и два negative manifests проходят. Focused intrinsic CTest — **3/3 за 1.05 s**, все 25 Grid tests — **2.49 s**, полный VS2026 CTest — **1 631/1 631 за 72.60 s**.

5. **Регистрация и границы поддержки.**
   - Добавлены case `001291`, CMake/CTest targets, evidence validator, README/docs и GUID `28E/28F` во все committed solutions. Manifest gate: **1 291 cases / 2 370 mappings**, solutions **5/5**, native registration **341**, registry **1 099 / 215 PASS**, projects **411/411/478/478/478**; feature generator — zero changed files.
   - Scope ограничен single-span direct-text contributions. Spanned/nested intrinsic distribution, automatic-track free-space alignment и complete Grid/WPT не объявляются. Следующий этап — **5.12.4 Alignment**.

6. **Compatibility review и финальный committed gate.**
   - При review общего parser сохранён прежний `PERCENTAGE` kind для `0%`: нулевой Q4 больше не переводит explicit track в LENGTH. Все 25 Grid tests, intrinsic evidence, полный VS2026 CTest и committed verifier повторены после этого исправления.
   - Committed VS2026 verifier завершил **341 native test**, `Native solution verification passed: vs26`, exit code 0. Build artifacts находятся только под `build/`; `git diff --check` проходит.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **63 пункта**.




## 2027-01-02 — Этап 5.12.4.1: Grid content/item/self alignment

1. **Fixture и Brave oracle.**
   - Создан `tests/cases/001292_css3_grid_alignment`: пять containers для center/space-between, space-around/space-evenly, item/self overrides, flex aliases и AUTO tracks с positive free-space growth.
   - Brave **159.1.101.68** подтвердил **16 DOMRects** и **3/3 glyph positions** при 640×480/DPR 1. Center tracks начинаются с X=75/95, second row с space-between имеет Y=100; spacing positions=(260,40)/(380,100); item/self positions=(510,11)/(520,52)/(495,30); flex aliases — X=60/80 при Y=160/170.
   - AUTO columns вырастают из intrinsic 16/32px в **72/88px**, обе AUTO rows — из 16px в **40px**. Это закрывает free-space distribution, оставшийся после intrinsic stage.

2. **Append-only binary records и C99 API.**
   - Добавлены optional sections **122/123**: `athena_css3_grid_alignment_t` — **10 bytes**, `athena_css3_grid_item_alignment_t` — **8 bytes**. Records содержат resolved content/items/self modes и representative declaration ID; старые section IDs и strides не изменены.
   - Добавлены indexed/lookup APIs `athena_css3_grid_alignment[_at]` и `athena_css3_grid_item_alignment[_at]` с проверками modes/ownership/declaration/count/order/stride. Compile-disabled calls возвращают `NOT_COMPILED`; malformed modes/flags отклоняются.
   - Sections записываются только при наличии alignment declarations. Default computed values остаются в baker, поэтому прежние packages сохраняются byte-identical. Matched load использует готовые координаты и не выполняет alignment parsing/calculation.

3. **Linear content distribution и item placement.**
   - `grid1_alignment_value` разрешает keywords/default/inherit через bounded parent traversal; vectors `grid1_alignments_` и `grid1_item_alignments_` имеют fixed reserve и не создают secondary tree или persistent cache.
   - `grid1_align_tracks` распределяет positive remaining space по AUTO tracks, обновляет serialized Q4 sizes, затем вычисляет group offsets/gutters для start/end/center, flex aliases и трёх space-distribution modes.
   - `grid1_item_extent` и `grid1_item_offset` реализуют default stretch и start/end/center item/self placement с учётом area size и margins. Column reflow использует resolved alignment width до измерения rows. Новых static/global variables нет.

4. **Executable evidence и rendering parity.**
   - Package — **33 216 bytes / 39 sections / 5 containers / 21 tracks / 11 items / 11 clips / 2 text runs / 3 glyphs / 13 commands / 13 batches/draw calls**, FNV-1a `0x7B32B1BB`; RGBA — `0x52710745`; matched load — два sequential reads.
   - C99 smoke проверяет 16 rectangles, три glyphs, 21 resolved tracks, все container/item records, indexed/lookup calls, malformed records и render statistics. D3D11/reference RGBA и statistics совпадают побайтово; Brave comparison — **0 / 307 200 pixels**.
   - Repeated/reversed/CRLF bakes и два negative manifests проходят. Все 28 Grid tests — **4.78 s**, focused alignment CTest — **3/3 за 1.60 s**, полный VS2026 CTest — **1 634/1 634 за 106.16 s**.

5. **Регистрация и границы поддержки.**
   - Добавлены case `001292`, CMake/CTest targets, evidence validator, README/docs и GUID `290/291` во все committed solutions. Manifest gate: **1 292 cases / 2 370 mappings**, solutions **5/5**, native registration **343**, registry **1 099 / 215 PASS**, projects **413/413/480/480/480**; feature generator — zero changed files.
   - Automatic margins, baseline alignment и writing-mode-aware logical alignment выделены в следующие подэтапы; complete Grid/WPT не объявляется.

6. **Committed verifier и publication gate.**
   - Committed VS2026 verifier завершил **343 native tests**, включая новые C99 alignment и D3D11/reference checks; `Native solution verification passed: vs26`, exit code 0.
   - Повторный manifest gate и feature registry check прошли; `git diff --check` и evidence `--check` успешны. Build artifacts находятся только под `build/`.
   - Полная compiler matrix с VS2013, WSL GCC/Clang, sanitizers и hosted CI по cadence не запускалась; до неё — **62 пункта**. Следующий этап — **5.12.4.2 Automatic margins**.




## 2027-01-02 — Этап 5.12.4.2: Grid automatic margins

1. **Brave oracle и bounded fixture.**
   - Создан `tests/cases/001293_css3_grid_auto_margins`: horizontal/vertical margins, self-alignment override, two-column span, empty auto-width item и negative free space.
   - Brave **159.1.101.68** подтвердил **14 DOMRects**: single left=30, paired left/right=15/15, single top=22, paired top/bottom=11/11, span margins=35/35, negative free margins=0.
   - `margin-right:auto` оставляет item в начале даже при `justify-self:center`. Auto margin отключает stretch: empty auto-width item имеет **0×8px** и left margin **40px**, а не растянутую область.

2. **Linear used-margin algorithm.**
   - `grid1_item_stretch` запрещает stretch на оси с automatic margin. `grid1_item_axis` вычисляет positive free space после fixed margins и item extent, распределяет его между auto sides и применяет precedence над self alignment.
   - Negative free space даёт нулевые auto margins. Used values записываются в существующие 72-byte `athena_layout_box_t.margin`; новых sections, runtime calculations, secondary trees или static/global state нет.

3. **Executable evidence и rendering parity.**
   - Package — **10 112 bytes / 36 sections / 4 containers / 14 tracks / 10 items / 9 clips/commands/batches/draw calls**, FNV-1a `0x134E0F13`; RGBA — `0x6310CDC5`; matched load — два sequential reads.
   - C99 smoke проверяет все rectangles и used margins, self-alignment record и render statistics. D3D11/reference parity побайтовый; Brave comparison — **0 / 307 200 pixels**. Repeated/reversed/CRLF и два negative manifests проходят.
   - Все 31 Grid tests — **3.03 s**, focused CTest — **3/3 за 0.90 s**, полный VS2026 CTest — **1 637/1 637 за 69.08 s**. Committed verifier завершил **345 native tests**, exit code 0.

4. **Регистрация и следующий этап.**
   - Добавлены case `001293`, evidence validator, README/docs и GUID `292/293` во все committed solutions. Manifest gate: **1 293 cases / 2 370 mappings**, solutions **5/5**, native registration **345**, projects **415/415/482/482/482**, registry **1 099 / 215 PASS**, zero changed files.
   - Baseline/writing-mode-aware alignment и complete Grid/WPT не объявляются. Полная compiler matrix по cadence не запускалась; до неё — **61 пункт**. Следующий этап — **5.12.4.3 Baselines и writing modes**.




## 2027-01-02 — Этап 5.12.4.3.1: Grid first/last baseline sets

1. **Fixture и Brave oracle.**
   - Создан `tests/cases/001294_css3_grid_baselines`: first baseline для 20/25/15px Ahem items и last baseline для two-line 20px, one-line 15px и one-line 25px items.
   - Brave **159.1.101.68** подтвердил **8 DOMRects** и **8/8 glyph positions**. First Y=4/0/8; last Y=59/83/75, two-line glyphs Y=59/79.

2. **Baseline groups и AUTO stretch.**
   - `grid1_baseline_offset` вычисляет shared first/last baseline через существующий linear text helper. `grid1_baseline_group_size` учитывает shifted extents и увеличивает row до размера группы.
   - Last baseline group имеет размер **41px** и выравнивается в конце AUTO row после stretch до **100px**, давая group offset **59px**. Это исправляет первоначальное размещение от начала трека и сохраняет готовые координаты для matched load.
   - Alignment values 15/16 добавлены без изменения 10/8-byte records; validation, parsing и C99 APIs сохраняют прежнюю ABI. Новых static/global variables нет.

3. **Executable evidence и gate.**
   - Package — **29 696 bytes / 39 sections / 2 containers / 8 tracks / 6 items / 6 clips / 8 text runs / 8 glyphs / 14 commands / 12 batches/draw calls**, FNV-1a `0x7E5D1F54`; RGBA — `0x1B3A0CE5`.
   - C99/D3D11 smoke и reference parity прошли; Brave comparison — **0 / 307 200 pixels**. Repeated/reversed/CRLF и два negative manifests проходят. Все 34 Grid tests — **3.17 s**, focused CTest — **3/3 за 1.51 s**, полный VS2026 CTest — **1 640/1 640 за 83.19 s**.
   - Добавлены case `001294`, evidence validator, README/docs и GUID `294/295`. Manifest gate: **1 294 cases / 2 370 mappings**, solutions **5/5**, native registration **347**, projects **417/417/484/484/484**, registry **1 099 / 215 PASS**.
   - Inline-axis baseline/writing-mode-aware alignment и complete Grid/WPT не объявляются. До полной матрицы — **60 пунктов**. Следующий этап — **5.12.4.3.2 Writing modes**.

4. **Committed verifier и publication gate.**
   - Committed VS2026 verifier завершил **347 native tests**, `Native solution verification passed: vs26`, exit code 0. Новые baseline C99 и D3D11/reference calls подтверждены и в committed solution.
   - Повторный manifest gate и feature registry check прошли; `git diff --check` и evidence `--check` успешны. Build artifacts находятся только под `build/`.




## 2027-01-02 — Этап 5.12.4.3.2: Grid writing modes

1. **Brave oracle и logical axes.**
   - Создан `tests/cases/001295_css3_grid_writing_modes`: RTL inline direction, vertical-lr и vertical-rl с logical self start/end для explicit-size items.
   - Brave **159.1.101.68** подтвердил **9 DOMRects**: RTL X=92/50, vertical-lr=(240,0)/(322,44), vertical-rl=(572,0)/(490,44). Все items сохраняют размер 8×6.

2. **Linear physical axis mapping.**
   - `grid1_align_tracks` поддерживает reversed inline/block origins. `grid1_item_mode` отражает logical start/end для RTL и vertical-rl. Track percentages и intrinsic measurement используют physical axis size, item margins и used extents сохраняют physical sides.
   - Grid контейнер нормализует заранее преобразованные Writing Modes width/height. После собственного axis mapping generic transform для Grid subtree отключён, устраняя double transform; прежние non-Grid writing packages не изменены.
   - Новых binary records или runtime layout calculation нет: все resolved origins, sizes и margins остаются в существующих linear records; static/global variables не добавлены.

3. **Executable evidence и rendering parity.**
   - Package — **7 424 bytes / 37 sections / 3 containers / 11 tracks / 6 items / 6 clips/commands/batches/draw calls**, FNV-1a `0xFEA7B2ED`; RGBA — `0x194525A5`; matched load — два sequential reads.
   - C99 smoke проверяет все rectangles и self-alignment records. D3D11/reference parity побайтовый; Brave comparison — **0 / 307 200 pixels**. Repeated/reversed/CRLF и два negative manifests проходят.
   - Все 37 Grid tests — **5.45 s**, focused CTest — **3/3 за 1.66 s**, полный VS2026 CTest — **1 643/1 643 за 110.65 s**.

4. **Committed verifier и регистрация.**
   - Добавлены case `001295`, evidence validator, README/docs и GUID `296/297` во все committed solutions. Manifest gate: **1 295 cases / 2 370 mappings**, solutions **5/5**, native registration **349**, projects **419/419/486/486/486**, registry **1 099 / 215 PASS**, zero changed files.
   - Committed VS2026 verifier завершил **349 native tests**, `Native solution verification passed: vs26`, exit code 0.
   - Vertical text intrinsic measurement, inline-axis baseline и complete Grid/WPT не объявляются и вынесены в **5.12.5 Grid acceptance**. Полная compiler matrix по cadence не запускалась; до неё — **59 пунктов**.




## 2027-01-02 — Этап 5.12.5.1: Integrated nested Grid acceptance

1. **Integrated fixture и Brave oracle.**
   - Создан `tests/cases/001296_css3_grid_acceptance`: nested Grid, repeated fractional minmax, min-content/AUTO tracks, spanning, auto margins и order-modified overlap.
   - Brave **159.1.101.68** подтвердил **6 DOMRects**, **6/6 glyph positions** и computed tracks: outer columns=158/158, rows=80/40; inner columns=32/126, rows=48/32. Bottom=(140,150), overlay имеет `order=2`.

2. **Explicit nested contribution regression.**
   - Интегральный test выявил, что explicit height 80px nested Grid item заменялась intrinsic text height 16px при вычислении outer AUTO row. Конечная координата следующего row скрывала ошибку, поэтому в Brave capture добавлены `gridTemplateColumns`, `gridTemplateRows`, `gridAutoColumns`, `gridAutoRows`, `justifyItems`, `justifySelf`.
   - `grid1_content_size` теперь использует explicit dimension через `grid1_item_extent`, а intrinsic min/max helpers применяются только к automatic dimension. Serialized outer AUTO row исправлен на **80px**; прежние packages остаются byte-exact.

3. **Executable evidence и rendering parity.**
   - Package — **28 544 bytes / 39 sections / 2 containers / 8 tracks / 5 items / 4 clips / 4 text runs / 6 glyphs / 8 commands / 6 batches/draw calls**, FNV-1a `0x241D37DE`; RGBA — `0xFCA13005`; matched load — два sequential reads.
   - C99 smoke проверяет все rectangles, glyphs, resolved tracks, span и order. D3D11/reference parity побайтовый; Brave comparison — **0 / 307 200 pixels**. Repeated/reversed/CRLF и два negative manifests проходят.
   - Все 40 Grid tests — **4.83 s**, focused CTest — **3/3 за 1.03 s**, полный VS2026 CTest — **1 646/1 646 за 70.28 s**.

4. **Регистрация и следующий этап.**
   - Добавлены case `001296`, evidence validator, README/docs и GUID `298/299` во все committed solutions. Manifest gate: **1 296 cases / 2 370 mappings**, solutions **5/5**, native registration **351**, projects **421/421/488/488/488**, registry **1 099 / 215 PASS**.
   - Vertical text intrinsic, inline-axis baseline, upstream WPT inventory и complete Grid не объявляются. До полной матрицы — **58 пунктов**. Следующий этап — **5.12.5.2 Upstream inventory и remaining intrinsic behavior**.

5. **Committed verifier и publication gate.**
   - Committed VS2026 verifier завершил **351 native test**, включая integrated C99 и D3D11/reference checks; `Native solution verification passed: vs26`, exit code 0.
   - Повторный manifest gate и feature registry check прошли; `git diff --check` и evidence `--check` успешны. Build artifacts находятся только под `build/`.




## 2027-01-02 — Этап 5.12.5.2: Upstream Grid inventory и auto-height flow

1. **Pinned WPT inventory и localization.**
   - Добавлен `tests/cases/001297_css3_grid_upstream`: revision `4ad746aa56904f76f7ae069c404c66de1e30564d`, **1 supported / 1 pending / 0 excluded**. Исходники и `.url` sidecars сохранены.
   - Inline upstream style перенесён без изменений в общий source pipeline; IDs добавлены deterministic, исходный WPT file не изменяется. Все 11 containers и 27 items имеют machine-readable expected offsets/sizes.

2. **Area-derived tracks и flow corrections.**
   - `grid1_area_dimensions` определяет explicit grid из areas. Template counts, explicit area counts и implicit tracks разделены: area-derived tracks не получают IMPLICIT, default grid создаёт один implicit track на ось.
   - Auto-height container вычисляет resolved block size из tracks и вызывает `css2_page_shift` для последующих flow siblings. Высоты совпадают с Brave: **10/50/10/100/20/50/10/100/20/60/100px**, zero-height overlap устранён.
   - Upstream `pink` добавлен как `0xFFC0CBFF` в named-color/validation lookup.

3. **Executable evidence и rendering parity.**
   - Package — **48 128 bytes / 37 sections / 11 containers / 34 tracks / 27 items / 38 clips/commands/batches**, **36 visible draw calls**, FNV-1a `0x3C847B4A`; RGBA — `0x2D42C585`; matched load — два sequential reads.
   - Все **27 upstream offset/size checks** и **11 computed track lists** совпадают. Brave comparison — **0 / 307 200 pixels**, D3D11/reference parity побайтовый. Repeated/reversed/CRLF и два negative manifests проходят.
   - Все 43 Grid tests — **4.09 s**, focused CTest — **3/3 за 1.86 s**, полный VS2026 CTest — **1 649/1 649 за 90.63 s**.

4. **Регистрация и границы поддержки.**
   - Добавлены case `001297`, evidence validator, README/docs и GUID `29A/29B` во все committed solutions. Manifest gate: **1 297 cases / 2 370 mappings**, solutions **5/5**, native registration **353**, projects **423/423/490/490/490**, registry **1 099 / 215 PASS**.
   - Vertical text intrinsic, inline-axis baseline и complete Grid/WPT не объявляются. До полной матрицы — **57 пунктов**.

5. **Committed verifier и publication gate.**
   - Committed VS2026 verifier завершил **353 native tests**, включая upstream C99 и D3D11/reference checks; `Native solution verification passed: vs26`, exit code 0.
   - Повторный manifest gate, feature registry и evidence `--check` прошли; `git diff --check` успешен. Build artifacts находятся только под `build/`.




## 2027-01-02 — Этап 5.12.5.3: Vertical Grid intrinsic sizing и baseline groups

1. **Pinned WPT input и Brave oracle.**
   - Добавлен `tests/cases/001298_css3_grid_vertical_baseline` для `grid-align-baseline-001.html`, revision `4ad746aa56904f76f7ae069c404c66de1e30564d`. Исходный upstream в `001297` сохранён без изменений; localized CSS использует deterministic IDs, Ahem и эквивалентные hex colors.
   - Brave **159.1.101.68**, 640×480, DPR 1 подтвердил target **206×666**, tracks **100/150/80/100/150/80px** и row **200px**, все **7 DOMRects** и **60/60 glyph positions**. Upstream offsets — **120/105/126/20/35/42**.
   - Raster profile использует transparent glyph ink, как и существующие layout cases: pixel comparison проверяет фоны и рамку, а текстовая геометрия проверяется через DOM/Range records. Visible ClearType/font raster parity не объявляется и не подменяется константной эмуляцией coverage.

2. **Column flow и writing-aware intrinsic measurement.**
   - `grid-auto-flow: column` сериализуется новым `ATHENA_CSS3_GRID_CONTAINER_FLOW_COLUMN=0x10` в существующем 12-byte container record; FLAGS mask расширен append-only до `0x1F`. Старые IDs/strides не изменены.
   - Automatic placement сканирует column-major cells и создаёт implicit columns. Для свободной оси implicit growth выбирается по definite constraints, поэтому row-flow behavior прежних cases сохранён.
   - `grid1_item_intrinsic` переводит logical inline/block measurement в physical axis и переносит border/padding adjustment между осями. Это устранило неверные `101.67/121.67/93.67px` и дало точные **100/150/80px**.
   - Vertical auto inline container extent вычисляется из последнего inline track; target получил высоту **666px**, последующий flow сдвигается на фактическую delta.

3. **Baseline-sharing groups и vertical text layout.**
   - По CSS Align реализована совместимость same-flow/same-preference и opposite-flow/opposite-preference. Items 0–2 образуют physical-end group, items 3–5 — physical-start group.
   - Group near/far extents включают border sizes, baseline distance, margins и padding. Fallback размещает shared baseline на соответствующем physical edge; расчёт не содержит fixture-specific coordinates.
   - `grid1_vertical_text` выполняет один post-layout transform для vertical Grid subtree с раздельными vertical-lr/rl line progression и sideways flags. Generic Writing Modes transform по-прежнему пропускает Grid subtree, поэтому double transform отсутствует.
   - Реализация использует существующие linear vectors и stack records; новых static/global variables, runtime parsing, DOM rebuild или pointer fixups нет.

4. **Binary/render evidence и регистрация.**
   - Package — **31 936 bytes / 41 sections / 1 container / 7 tracks / 6 items / 6 clips / 12 text runs / 60 glyphs / 19 commands / 13 batches / 11 visible draw calls**, FNV-1a `0xC2506FA8`; RGBA — `0xEA490625`; matched load — два sequential reads.
   - Brave comparison — **0 / 307 200 pixels** для transparent-glyph backgrounds/border; C99 и D3D11/reference parity успешны. Repeated/reversed/CRLF bakes и два negative manifests проходят.
   - Upstream inventory `001297` обновлён до **2 supported / 0 pending / 0 excluded**; explicit package остался **48 128 bytes**, FNV-1a `0x3C847B4A`, RGBA `0x2D42C585`, byte-identical.
   - Добавлены English README/case.txt, evidence runner, CMake/CTest entries, manifest validator, docs и GUID **29C/29D**. Solutions — **425/425/492/492/492**, native registration — **355**, manifests — **1 298 cases / 2 370 mappings**, registry — **1 099 / 215 PASS**, zero changed files.

5. **Проверки и завершение Grid1 profile.**
   - Все **46/46 Grid tests** — **4.46 s**; focused vertical CTest — **3/3 за 1.22 s**; полный VS2026 CTest — **1 652/1 652 за 66.45 s**.
   - Committed VS2026 verifier собрал solution и завершил **355 native tests**, включая новые C99 и D3D11/reference calls: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate, feature registry, evidence `--check` и `git diff --check` успешны. Build artifacts находятся только под `build/`.
   - Этапы **5.12/5.12.2/5.12.5** отмечены завершёнными как documented bounded Grid1 profile. Complete CSS Grid/WPT и visible font raster parity не объявляются. До полной compiler/CI матрицы — **56 пунктов**. Следующий этап — **5.13 Transforms/Animations/Transitions**.




## 2027-01-02 — Этап 5.13.1: CSS 2D translation и used transform origin

1. **Feature, ABI и bounded binary representation.**
   - Добавлены `ATHENA_FEATURE_TRANSFORMS_1=112`, `ATHENA_TRANSFORMS1_ENABLED` default-on и optional `ATHENA_PACKAGE_SECTION_TRANSFORM_2D_1=124`.
   - `athena_transform_2d_t` занимает **40 bytes** и хранит node/declaration IDs, matrix `(a,b,c,d,e,f)`, used origin и bit flags. Stride рассчитан на последующие scale/rotate/skew без breaking changes.
   - C99 indexed/node lookups проверяют version/stride/order/flags/finite values/identity invariants/declaration IDs. Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled APIs и invalid compiled extension — `NOT_COMPILED`, конфликт `NONE|TRANSLATE` — `UNSUPPORTED_FORMAT`.

2. **Translation parser и computed values.**
   - Реализованы `translate()`, `translateX()` и `translateY()` с linear bounded parsing, composition слева направо и отслеживанием nested parentheses для `calc()` без AST.
   - `box3_atom` разрешает px, percentages, em/rem и calc через существующий evaluator; signed margins profile используется для отрицательных translations. Comma/whitespace parsing проверяет empty/trailing arguments, неподдержанные functions явно возвращают `UNSUPPORTED_FEATURE`.
   - `transform-origin` поддерживает lengths, percentages, center/left/right/top/bottom, one/two-value forms и reorder. Used origin разрешается относительно border box. `none`, `initial`, `unset`, inherited matrices/origins сохраняют корректные records.
   - Brave capture расширен полями `transform` и `transformOrigin`; все **10 computed matrices и 10 origins** совпадают.

3. **Post-layout geometry и rendering.**
   - Translation выполняется после normal flow, Flexbox, Grid и Writing Modes. `css2_page_shift` перемещает полное subtree: boxes, text runs, glyphs и list-image requests, поэтому sibling flow не изменяется.
   - Nested transforms и `inherit` применяются в preorder к уже вычисленному parent record. Матрица в package остаётся собственным computed transform элемента, а layout содержит конечные координаты после всех parent transforms.
   - Мatched load по-прежнему выполняет два sequential reads и не вызывает CSS parser, matrix evaluation, DOM rebuild или pointer fixups. Новых static/global variables нет.

4. **Case и Brave/D3D11 evidence.**
   - Добавлен `tests/cases/001299_css3_transform_translate`: lengths, percentages, composition, nested transforms, inherit/none/initial/unset и transparent Ahem glyph для geometry.
   - Все **10 DOMRects** и glyph `(45,145)` совпадают. Package — **30 656 bytes / 35 sections / 10 records / 11 commands/batches/draw calls / 1 glyph**, FNV-1a `0x009D5EC5`; RGBA — `0xF1AAC345`.
   - Brave **159.1.101.68**, 640×480, DPR 1: **0 / 307 200 pixels**. D3D11/reference RGBA и statistics совпадают. Repeated/reversed/CRLF bakes детерминированы; два invalid manifests отклоняются.
   - Добавлены English README/case.txt/docs, evidence runner, CMake/CTest registration и manifest validator. GUID **29E/29F/2A0/2A1** добавлены во все solutions.

5. **Gate и границы поддержки.**
   - Focused CTest — **4/4 за 1.10 s**; полный VS2026 CTest — **1 656/1 656 за 65.14 s**.
   - Committed VS2026 verifier завершил **358 native tests**, включая main/disabled/D3D11 checks: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 299 cases / 2 370 mappings**, solutions **429/429/496/496/496**, solutions **5/5**, native registration **358**, registry **1 099 / 215 PASS**, zero changed files.
   - Scale, rotation, skew, general matrix, animations, transitions и complete CSS Transforms Level 1 не объявляются. До полной compiler/CI матрицы — **55 пунктов**. Следующий этап — **5.13.2 Scale/rotate/skew и general matrix**.




## 2027-01-02 — Этап 5.13.2.1: Axis-aligned scale и nested transform origins

1. **Scale parser и matrix composition.**
   - Добавлен `ATHENA_TRANSFORM_2D_SCALE=0x40` без изменения 40-byte record/section ABI. Поддержаны `scale()`, `scaleX()`, `scaleY()`, isotropic/anisotropic/zero factors и inherited matrices/origins.
   - Parser принимает одно/два числа, отклоняет invalid arity и неподдержанные values. Matrix composition использует `M=M×F`: translation после scale учитывает текущие columns, scale после translation не меняет e/f.
   - C99 validation расширен до flags mask `0x7F`: translation-only сохраняет identity linear part, scale records допускают произвольные a/d, NONE конфликтует с TRANSLATE/SCALE. Runtime disable и malformed flags отклоняются.

2. **Correct nested origins.**
   - Local matrices и used origins вычисляются в preorder без изменения геометрии. Затем records применяются в reverse preorder: сначала child со своим border-box origin, затем parent ко всему subtree. Это устраняет parent-first ошибку масштабирования и не требует рекурсии/secondary tree.
   - Axis-aligned boxes преобразуют две противоположные corners и сохраняют положительные dimensions; padding, text runs, glyphs и list-image requests используют ту же matrix. Pure translation сохраняет прежний fast path через `css2_page_shift`.
   - `001300` доказывает nested parent scale 2 + child scale 1.5: parent `(20,120,120,80)`, child `(30,130,60,60)`, glyph `(30,130)`. Composition matrices `(2,0,0,2,10,20)` и `(2,0,0,2,20,40)` различают порядок функций. Zero scale даёт `(330,130,0,0)` и отсутствие видимого background.

3. **Visible-overflow clip correction.**
   - Scale выявил nested parent clip, обрезающий child на 10px. Baker теперь открепляет visible-overflow parent clips для transformed subtrees, а явные overflow clips сохраняются.
   - Paint validator получил согласованное правило: transformed parent с visible overflow не создаёт обязательную nearest-clip связь. Это исправляет как reference validation, так и RGBA, без игнорирования ошибок формата.
   - Translation package перепечатан только с новыми clip links: **30 656 bytes**, FNV-1a теперь `0x7C8FC5F7`; RGBA `0xF1AAC345` и все DOMRects/matrices/origins не изменились. Manifest/README/docs обновлены соответствующе.

4. **Case и executable evidence.**
   - Добавлен `tests/cases/001300_css3_transform_scale`: 11 records, isotropic/anisotropic/zero scale, composition, nested origins и inherit.
   - Все **11 DOMRects/matrices/origins** совпадают с Brave **159.1.101.68**. Package — **31 040 bytes / 35 sections / 11 records / 11 commands/batches/draw calls / 1 glyph**, FNV-1a `0x285CA12B`; RGBA — `0x5C3C5FA5`; matched load — два sequential reads.
   - Brave comparison — **0 / 307 200 pixels**. D3D11/reference RGBA и statistics совпадают. Repeated/reversed/CRLF bakes детерминированы; два invalid manifests отклоняются.
   - Добавлены English README/case.txt, evidence runner, CMake/CTest registration, manifest validator, docs и GUID **2A2/2A3** во все committed solutions.

5. **Gate и границы поддержки.**
   - Combined transform CTest — **7/7 за 4.42 s**; полный VS2026 CTest — **1 659/1 659 за 69.63 s**.
   - Committed VS2026 verifier завершил **360 native tests**, включая scale C99 и D3D11/reference checks: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 300 cases / 2 370 mappings**, solutions **431/431/498/498/498**, solutions **5/5**, native registration **360**, registry **1 099 / 215 PASS**, zero changed files.
   - Visible scaled glyph rasterization, rotation, skew, general matrices, animations, transitions и complete CSS Transforms Level 1 не объявляются. До полной compiler/CI матрицы — **54 пункта**. Следующий этап — **5.13.2.2 Rotate/skew и general matrix**.


## 2027-01-02 — Этап 5.13.2.2: General CSS matrices и baked world transforms

1. **Matrix parser и linear binary representation.**
   - В существующий 40-byte record добавлен `ATHENA_TRANSFORM_2D_GENERAL=128`; flags mask расширен до `0xFF` без изменения section 124 ABI. Реализованы `matrix()`, `rotate()`, `skewX()` и `skewY()` через bounded linear parsing и composition `M=M×F`.
   - Добавлена optional `ATHENA_PACKAGE_SECTION_TRANSFORM_WORLD_2D_1=125`: 48-byte records хранят preorder node, world matrix `(a,b,c,d,e,f)`, source rectangle и нулевые reserved fields. Новые C99 `athena_transform_2d_world_at()`/`athena_transform_2d_world()` проверяют version/stride/order/finite values и independent compile/runtime switches.
   - World section создаётся только при general matrix или transformed ancestor. Translation/scale packages сохраняют прежние bytes/section inventories; repeated evidence runners подтвердили отсутствие побочных golden changes.

2. **Nested geometry и glyph rectangles.**
   - Local matrices/origins вычисляются в preorder, transforms применяются в reverse preorder без рекурсии. World matrices компонуют ancestor transforms и разрешают nested origins. Full-em glyph rectangle преобразуется один раз через world matrix в `transform2d_world_owner()`/`transform2d_world_glyphs()`.
   - Case `001301_css3_transform_matrix` покрывает `matrix`, quarter-turn rotate, skew X/Y, composition, nested world transforms и transparent Ahem glyph geometry. Восемь local matrices, origins, world matrices и DOMRects совпадают с Brave **159.1.101.68**; glyph range — `(68,355,32,32)`.
   - Package — **29 888 bytes / 36 sections / 8 local records / 8 world records / 8 clips / 9 commands/batches/draw calls / 1 text run / 1 glyph**, FNV-1a `0x86DF48FA`, RGBA `0x940B4F6D`; matched load — два sequential reads без parsing/DOM rebuild.

3. **Reference и D3D11 affine raster path.**
   - Добавлен `ATHENA_PAINT_TRANSFORM_RECT=7`: reference и D3D11 используют prepared source rectangle/world matrix. D3D11 копирует текущий render target в `t1`, embedded shader читает destination через `Load`, вычисляет coverage и возвращает precomputed RGB с alpha 1, исключая повторный fixed-function blend.
   - Offline `fxc` обновил embedded shaders: vertex shader **916 bytes**, pixel shader **1 924 bytes**. Shader clipping по границам source UV даёт byte-exact reference/D3D11/Brave parity для solid affine backgrounds и skew edge coverage.
   - Pixel comparison — **0 / 307 200 pixels**, tolerance 0.1% не потребовался. Arbitrary-angle antialiasing и visible transformed glyph contours не входят в raster scope и не объявляются.

4. **Case, negative paths и committed registration.**
   - Добавлены English README/case.txt, HTML/CSS/Ahem inputs, real Brave capture, package/RGBA/JSON/manifest goldens, C99 smoke и D3D11 smoke. Проверены runtime/compile disable, malformed flags/records и два invalid manifests.
   - `tools/transform2d_matrix_evidence.py` воспроизводит package/RGBA/evidence, проверяет local/world matrices, origins, DOMRects/glyph, repeated/reversed/CRLF determinism и Brave pixels. `tools/check_manifests.py` валидирует все identities, implemented/unclaimed scopes, capture hash и target registration.
   - CMake/CTest, committed VS solutions и VS2013 runner обновлены; GUID **2A4/2A5** добавлены во все версии. Native registration увеличена до **362 tests**.

5. **Gate и границы поддержки.**
   - Combined transform CTest — **10/10 за 2.84 s**; полный VS2026 build и CTest — **1 662/1 662 за 77.37 s**.
   - Committed VS2026 verifier завершил **362 native tests**, включая matrix C99 и D3D11/reference checks: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 301 case / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, solutions **433/433/500/500/500**, native registration **362**, feature generator — zero changed files. `git diff --check` прошёл.
   - Arbitrary-angle antialiasing, visible transformed glyph rasterization, animations, transitions и complete CSS Transforms Level 1 не объявляются. До полной compiler/CI матрицы — **53 пункта**. Следующий этап — **5.13.3 Animations**.


## 2027-01-02 — Этап 5.13.3: CSS Animations, deterministic timing и baked frame variants

1. **Feature, binary schema и public C99 API.**
   - Добавлены default-on `ATHENA_ANIMATIONS1_ENABLED`, feature **113** и append-only sections **126–136**. Compile/runtime switches используют существующий extension bitmap без изменения C ABI или старых section IDs.
   - Section 126 содержит 48-byte timelines: node/name/declaration IDs, keyframe range, bit flags, duration, signed delay, iteration count, initial RGBA и timing. Section 127 содержит 28-byte keyframes с Q16 offset/RGBA/timing. Section 128/129 — 16-byte exact-time variant и section directory; 130–136 — precomputed layout/text/glyph/profile/paint/batches/clips.
   - Добавлены indexed/node lookups, keyframe/variant lookups, arbitrary-time `athena_animation_sample()`, pure `athena_animation_resolve()` и `athena_paint_open_animation()`. Validation проверяет versions/strides/order/ranges/flags/timing/endpoints и string IDs через `athena_semantic_string`, включая chunked table (`strings.count` не используется как numeric ID limit).
   - Caller-owned 8-byte `athena_animation_playback_t` хранит enabled/running flags и millisecond timestamp. Реализованы set/advance/pause/restart/enable без глобальных часов, allocations и static/global state; advance насыщается. Missing time возвращает `PROFILE_MISMATCH`, disabled feature — `UNSUPPORTED_FEATURE`, compile-disabled API — `NOT_COMPILED`.

2. **Offline parser и timing resolver.**
   - Реализован bounded `@keyframes` parser с canonical sorted Q16 offsets, from/to/percent selectors, per-keyframe timing и last-group-wins lookup. Поддержаны explicit 0%/100% endpoints и максимум 32 keyframes на timeline.
   - Поддержаны все восемь animation longhands и shorthand: name/duration/timing/delay/iteration/direction/fill/play-state. Cascade использует существующий matcher; shorthand/longhand tie при одинаковом rule order разрешается declaration index, поэтому поздние longhands корректно перекрывают shorthand.
   - Timing включает linear, ease/ease-in/ease-out/ease-in-out, cubic-bezier, steps, step-start/end и per-keyframe override. Signed parser покрывает negative delay и extended Bézier Y controls. Один элемент имеет одну animation; multiple animations, implicit endpoints и другие animatable properties явно отклоняются/не объявляются.
   - Resolver общий для runtime и baker: direction parity, finite/infinite iterations, before/active/after, backwards/forwards/both/no fill, paused state и premultiplied RGBA interpolation. Bézier использует 8 Newton steps, precision early-out и до 20 bisection steps. Исправлен численный сдвиг midpoint на один RGB-квант; arbitrary sample и baked frame используют один алгоритм.

3. **Deterministic frame variants и validation.**
   - `--animation-times` принимает до 32 sorted unique millisecond values. Существующий zoom variant serializer расширен общим append path для animation directories без дублирования layout/paint writer или изменения старых package bytes.
   - Для каждого времени baker повторяет normal layout, применяет sampled RGBA к boxes, solid Background3 layers и computed color records, затем строит обычный paint list. Matched load остаётся двумя sequential reads; exact-time open не выполняет CSS parsing, interpolation, DOM rebuild, relayout, allocations или pointer fixups.
   - Paint validator получил ограниченный animated-solid path: Background3 layer обязан совпадать по node, command color — с variant box и существующей valid timeline. Rounded solid backgrounds используют то же правило. Обычные frames и malformed non-animated packages сохраняют прежнюю строгую проверку.
   - Serialized animation sample использует максимум 32 keyframes, копируемые в bounded 896-byte stack buffer; previous variant records читаются через `memcpy`, без unaligned aliasing casts.

4. **Case, real Brave capture и executable tests.**
   - Добавлен `001302_css3_animations`: 12 элементов для linear/named/custom Bézier/steps, per-keyframe timing, negative/positive delay, fill modes, reverse/alternate/infinite, paused/no-fill и shorthand overrides.
   - Package — **21 696 bytes / 41 sections / 12 timelines / 24 keyframes / 6 variants**, FNV-1a `0xC743FBCE`. Каждый frame содержит **12 commands / 12 batches / 12 draw calls**. C99 smoke проверяет **72/72 samples**, serialized colors, playback, runtime disable, malformed flags и missing time; compile-disabled test проверяет весь API.
   - Изолированный Brave **159.1.101.68**, 640×480, DPR 1 снят через Web Animations `currentTime` для 0/250/500/750/1000/1250 ms. Все **72 computed colors** совпали; per-pixel gate — **0 / 1 843 200 pixels** при допуске 0.1%. D3D11/reference RGBA и statistics совпадают во всех шести frames.
   - RGBA FNV-1a по времени: `0xE99FE045`, `0x56C68645`, `0xDEE5BF45`, `0x379BD645`, `0xD843BE45`, `0x9D99E945`. Repeated/reversed/CRLF bakes детерминированы; два invalid manifests отклоняются. Добавлены English README/case/docs, capture/evidence runners и machine-readable manifest/JSON.

5. **Registration, gate и границы поддержки.**
   - CMake/CTest, manifest validator и committed solutions обновлены. GUID **2A6–2A9** добавлены во все версии; native registration — **365 tests**, project counts — **437/437/504/504/504**.
   - Focused CTest — **4/4 за 3.66 s**; полный VS2026 build и CTest — **1 666/1 666 за 79.86 s**.
   - Committed VS2026 verifier завершил **365 native tests**, включая main/disabled/D3D11 checks: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 302 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Одна animation per element, explicit endpoints, максимум 32 keyframes и 32 variants. Multiple animations, implicit endpoints, transform animation, transitions и complete CSS Animations Level 1 не объявляются. До полной compiler/CI матрицы — **52 пункта**. Следующий этап — **5.13.4 Transitions**.


## 2027-01-02 — Этап 5.13.4: CSS Transitions и event-based frame variants

1. **Feature, binary schema и C99 API.**
   - Добавлены default-on `ATHENA_TRANSITIONS1_ENABLED`, feature **114** и append-only sections **137–147**. Compile/runtime switches используют extension bitmap независимо от Animations1; старые section IDs/strides и package ABI не изменились.
   - Section 137 хранит один 44-byte transition: node/declaration IDs, flags, duration, signed delay, initial/target RGBA и timing. Section 138 — sorted 12-byte start/cancel/restart events, 139/140 — 16-byte variants/directories, 141–147 — precomputed layout/text/glyph/profile/paint/batches/clips.
   - Добавлены indexed/node/event/variant lookups, arbitrary-time `athena_transition_sample()`, pure `athena_transition_resolve()` и `athena_paint_open_transition()`. Validation проверяет versions/strides/node/declaration ranges/flags/timing/reserved/event ordering; максимум 32 events и 32 variants.
   - Caller использует тот же 8-byte animation playback для deterministic time. Missing time возвращает `PROFILE_MISMATCH`, runtime disable — `UNSUPPORTED_FEATURE`, compile-disabled API — `NOT_COMPILED`.

2. **Transition parser, target computation и resolver.**
   - Поддержаны `transition-property`, `transition-duration`, `transition-timing-function`, `transition-delay` и `transition` shorthand для solid `background-color`/`all`. Duration и signed delay используют общий parser; timing — named/custom Bézier и steps из Animations1.
   - Shorthand/longhand tie при равном rule order разрешается declaration index. Multiple properties и transform transitions не объявляются.
   - Manifest `transition-target` участвует в `:hover` только при вычислении target color и не меняет base layout. `transition-event start|cancel|restart <ms>` сохраняется в sorted bounded events. Cancel моделирует `transition-property: none` и немедленный возврат initial value; restart начинает full-duration transition от current value на момент события.
   - Resolver последовательно обходит events один раз, сохраняя active start/current values и phase/event flags. Положительная и отрицательная задержки проверены. General reversing-adjustment для hover reversal не входит в scope.
   - При `ATHENA_ANIMATIONS1_ENABLED=0` используются независимые bounded easing/color helpers, при включённом — общие. Отдельный executable test подтвердил resolver/package без Animations1.

3. **Deterministic baking и rendering.**
   - `--transition-times` принимает до 32 sorted unique millisecond values через общий `sorted_times`. Для каждого времени baker повторяет layout, применяет resolver к boxes/computed colors/solid Background3 layers и сериализует обычный paint list через общий zoom/animation storage.
   - Section 139–147 загружаются бинарным exact-time lookup с полной directory validation. Runtime open не выполняет CSS parsing, interpolation, DOM rebuild, relayout, allocations или pointer fixups; matched load — два sequential reads.
   - Animated-solid validation принимает sampled color только при valid transition timeline и совпадении с variant box. Static sibling сохраняет исходный цвет и доказывает локальность изменений.

4. **Case, Brave и executable tests.**
   - Добавлен `001303_css3_transitions`: `background-color 1s ease-in-out` с `transition-delay:-250ms`, start 0, immediate cancel 500 и restart 750 ms. Семь кадров до 1750 ms проверяют interpolation/easing/cancel/restart/completion и static green sibling.
   - Package — **7 936 bytes / 41 sections / 1 transition / 3 events / 7 variants**, FNV-1a `0xA275856C`; **2 commands/batches/draw calls per frame**. C99 smoke проверяет arbitrary samples, event indices/flags, positive/negative delay, runtime disable, malformed reserved field и missing time.
   - Brave **159.1.101.68**, 640×480, DPR 1 использует `CSS.forcePseudoState` и реальный `CSSTransition.currentTime`. Для immediate cancel browser сначала показал обратный hover transition; сценарий уточнён до `transition-property:none`, соответствующего запечённой модели. Итог — **0 / 2 150 400 pixels** при допуске 0.1%. D3D11/reference RGBA и statistics совпадают во всех frames.
   - RGBA FNV-1a по времени: `0x960617C5`, `0x5BD785C5`, `0x0893EFC5`, `0x960617C5`, `0x5BD785C5`, `0xB2C16FC5`, `0x60FA97C5`. Repeated/reversed/CRLF bakes детерминированы; два invalid manifests отклоняются. Добавлены English README/case/docs и capture/evidence runners.

5. **Registration, gate и границы поддержки.**
   - CMake/CTest, manifest validator и committed solutions обновлены. GUID **2AA–2AE** добавлены во все версии, включая independent `ANIMATIONS1=0` target. Native registration — **369 tests**, project counts — **442/442/509/509/509**.
   - Focused CTest — **5/5 за 4.87 s**; полный VS2026 build и CTest — **1 671/1 671 за 74.43 s**.
   - Committed VS2026 verifier завершил **369 native tests**, включая main/disabled/no-animations/D3D11 checks: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 303 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Одна target/property, до 32 events и 32 variants. Multiple properties, transform transitions, reversing-adjustment и complete CSS Transitions Level 1 не объявляются. До полной compiler/CI матрицы — **51 пункт**. Следующий этап — **5.13.5 Dirty paint paths**.


## 2027-01-02 — Этап 5.13.5: Bounded dirty regions и incremental repainting

1. **Feature и caller-owned snapshot/damage model.**
   - Добавлены default-on `ATHENA_DIRTY_PAINT_ENABLED`, feature **115** и independent runtime switch. Новых global/static state и binary ABI changes нет; feature не требует новых package sections.
   - `athena_paint_snapshot()` копирует compact frame view в caller-owned state, сохраняя immutable borrowed sections. `athena_damage_compute()` не имеет shared tracker и безопасно вызывается параллельно для independent frames.
   - Добавлены 8-byte `athena_damage_rect_t` с uint16 x/y/width/height, versioned `athena_damage_t` и `athena_render_damage_stats_t`. Caller предоставляет до 32 regions; переполнение capacity выбирает один full-viewport region вместо allocation или потери damage.

2. **Damage calculation.**
   - Changed command/text/glyph/clip bounds объединяются при overlap/touch. Background/color-only layout changes не вызывают full redraw, структурные layout-box changes и command-count changes консервативно выбирают full redraw.
   - Transform и box-shadow commands также выбирают safe full redraw, поэтому source rect не ошибочно используется как финальный raster bounds. Null previous создаёт full region, identical frames — zero regions и zero pixels.
   - Реализованы merge overflow fallback, pixel-count accumulation, non-overlap invariants и `ATHENA_DAMAGE_FULL_REDRAW`. Compile-disabled compute возвращает `NOT_COMPILED`, runtime disable — `UNSUPPORTED_FEATURE`.

3. **Reference и D3D11 incremental paths.**
   - Существующие draw loops получили optional region без изменения full `athena_render_draw`. Region clear выполняется только в damaged bounds; region пересекается с исходными paint clips по их axis flags.
   - Очевидные non-intersecting solid rectangles пропускаются; остальные commands используют прежний raster path с clip intersection. D3D11 clear формируется одним quad, reference очищает только нужные pixels. Region clear учитывается как один draw call в обоих backends.
   - `athena_render_draw_damage()` проверяет version/capacity/bounds/non-overlap/pixel_count и суммирует actual draw calls/pixels по всем regions. Overlapping caller regions отклоняются как `INVALID_ARGUMENT`.

4. **Case, exact pixels и multithreading.**
   - Добавлен `001304_dirty_paint`, использующий reviewed transition package и настоящий Brave frame из `001303`. Damage между 0 и 250 ms — ровно `(100,100,80,80)`, **6 400 pixels**, **2 draw calls** (clear + changed solid); static sibling не изменяется.
   - Reference и D3D11 incremental RGBA побайтово совпадает с full-frame RGBA и Brave: **0 / 307 200 pixels**, RGBA FNV-1a `0x5BD785C5`. Linked package — **7 936 bytes**, FNV-1a `0xA275856C`, два sequential reads.
   - No-op возвращает zero draw calls, null previous — full-viewport damage, overlap отклоняется, runtime/compile switches проверены. Четыре C++20 workers выполнили **64 independent snapshot/damage computations** без shared mutable state и data races.
   - Добавлены English README/case/docs и reproducible evidence runner с package/RGBA/Brave hash validation. Complex command coverage и complete damage tracking не объявляются.

5. **Registration и gate.**
   - CMake/CTest, manifest validator и committed solutions обновлены. GUID **2AF–2B3** добавлены во все применимые версии; C++20 thread target присутствует только в поддерживающих solutions. Project counts — **446/446/514/514/514**, VS2013 registration — **372**, VS2026 verifier — **373 tests**.
   - Focused CTest — **5/5 за 0.90 s**; полный VS2026 build и CTest — **1 676/1 676 за 76.03 s**.
   - Committed VS2026 verifier завершил **373 native tests**, включая main/disabled/D3D11/C++20 threads: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 304 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Complex command coverage и complete damage tracking не объявляются. До полной compiler/CI матрицы — **50 пунктов**. Этап 5.13 завершён; следующий — **5.14 Media Queries и остальные Level 3 modules**.


## 2027-01-02 — Этап 5.14.1: Media Queries Level 3 evaluator и binary records

1. **Feature, binary schema и C99 API.**
   - Добавлены default-on `ATHENA_MEDIAQUERIES3_ENABLED`, feature **116** и optional `ATHENA_PACKAGE_SECTION_MEDIA_QUERY_3=148`. Compile/runtime switches используют extension bitmap; Conditional 3 record ABI и старые packages не изменились.
   - 32-byte `athena_media_query_t` хранит group/source IDs, flags/media type, width/height bounds, aspect numerator/denominator, resolution bounds, baked viewport/DPR и result bits. OR-ветви имеют отдельные records с общим Conditional group index.
   - Добавлены `athena_media_query_at`, pure `athena_media_query_matches` и `athena_media_query_evaluate` для OR-ветвей и parent chains. Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled APIs — `NOT_COMPILED`.
   - Baked environment хранится в binary и revalidates result bits; arbitrary environment evaluation не выполняет CSS parsing, allocations, DOM rebuild или layout mutation.

2. **Offline media grammar.**
   - Реализованы `not`, `only`, `and`, comma OR и nested groups. Поддержаны `screen`, `print`, `all` и unknown `OTHER`, который не совпадает со screen/print.
   - Features: min/max-width, min/max-height, orientation, aspect-ratio, min/max-resolution. Width/height — integer CSS pixels, resolution — decimal dppx в Q8, aspect ratio — exact cross multiplication, orientation — сравнение width/height. Print environment использует 300 dpi.
   - Каждая ветвь добавляет compact media record и Conditional marker operation с прежним ABI. Conditional group IDs соответствуют record indices, поэтому OR-ветвь меняет последующие IDs; smoke проверяет фактические `[0,2,…,18,21,23,25,27,29,31]`.
   - Optional `not/only` parser корректно откатывает cursor к media type после отсутствия ключевого слова. Private method declarations, old fallback block и public pure evaluator используются отдельно от internal header implementation, поэтому baker получает тот же numeric algorithm через C99 API.

3. **Executable case и Brave oracle.**
   - Добавлен `001305_media_queries`: 16 groups и 17 OR-records для width/height, orientation, aspect ratio, resolution, not/only/and/or, nested, print и unknown media type. Nested outer и inner groups проверяются раздельно.
   - Package — **10 240 bytes / 32 sections / 33 conditional records / 17 media records**, FNV-1a `0x43D6D3C8`; **15 commands/batches/draw calls**, RGBA `0x7592C1C5`, два sequential reads.
   - Brave **159.1.101.68** снял `matchMedia` для 12 стандартных разрешений, 640×480 и print. Все **224 group/environment evaluations** совпали с Athena. Baked computed colors и PNG — **0 / 307 200 pixels**, D3D11/reference parity.
   - C99 smoke проверяет OR metadata, feature bounds, result bits, runtime/compile disable и malformed result rejection. Repeated/reversed/CRLF bakes детерминированы; два invalid manifests отклоняются. Добавлены English README/case/docs и capture/evidence runners.

4. **Registration и gate.**
   - CMake/CTest, manifest validator и committed solutions обновлены. GUID **2B4–2B7** добавлены во все версии. Project counts — **450/450/518/518/518**, VS2013 registration — **375**, VS2026 verifier — **376 tests**.
   - Focused CTest — **4/4 за 1.15 s**; полный VS2026 build и CTest — **1 680/1 680 за 81.60 s**.
   - Committed VS2026 verifier завершил **376 native tests**, включая main/disabled/D3D11 checks: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 305 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Текущий frame — один baked 640×480/DPR 1. Responsive variants, dynamic relayout, all units и complete Media Queries Level 3 не объявляются. До полной compiler/CI матрицы — **49 пунктов**. Следующий этап — **5.14.2 Responsive snapshot variants**.


## 2027-01-02 — Этап 5.14.2: Responsive Media snapshot variants

1. **Versioned binary schema и C99 API.**
   - Существующий feature **116** и default-on `ATHENA_MEDIAQUERIES3_ENABLED` расширены append-only sections **149–157**. Старые section IDs/strides и base package ABI не изменились.
   - Section 149 хранит sorted 16-byte `athena_media_variant_t` с viewport, Q8 resolution, media type и byte-range directory. Section 150 содержит seven 24-byte layout/text/glyph/profile/paint/batch/clip directory records на каждый variant; sections 151–157 содержат сами precomputed arrays.
   - Добавлены `athena_media_variant_at()` и `athena_paint_open_media()` с independent runtime/compile switches. Exact environment lookup возвращает готовый `athena_paint_frame_t`, missing environment — `PROFILE_MISMATCH`, runtime disable — `UNSUPPORTED_FEATURE`, compile-disabled API — `NOT_COMPILED`.
   - Binary search и directory validation проверяют ordering, versions, strides, ranges, alignments, IDs, reserved fields, chunk counts и profile compatibility. Matched load остаётся двумя sequential reads; runtime не выполняет CSS parsing, DOM rebuild, relayout, allocation или pointer fixup.
   - Media-extension helper вынесен из Conditional-only implementation guard, поэтому полная конфигурация `ATHENA_CONDITIONAL3_ENABLED=0` компилируется с responsive variants и runtime policy.

2. **Offline responsive baking.**
   - `athena_bake --media-viewports` принимает bounded список из 12 exact environments. `refresh_media_conditions()` повторно вычисляет local/effective flags и suppressed rules для каждого viewport, после чего выполняется настоящий layout и обычный paint serializer.
   - `zoom_builder` получил общие `append_media()`/`attach_media()` без копирования существующих zoom/animation/transition writers. Base и variant Background3 validation согласованы для media-adjusted solid colors.
   - CLI `--media-viewports` отклоняет malformed/duplicate/unsorted/overflow profiles. Repeated, reversed-source-order и CRLF bakes побайтово детерминированы; invalid media profile и duplicate media record manifests отклоняются.

3. **Responsive case и исполняемые тесты.**
   - `001305_media_queries` теперь запекает **12 exact viewport variants**: 320×568, 360×800, 375×812, 390×844, 414×896, 768×1024, 1024×768, 1280×720, 1366×768, 1440×900, 1920×1080 и 2560×1440, все screen/DPR 1.
   - Responsive package — **39 744 bytes / 41 sections / 33 Conditional records / 16 groups / 17 OR-branches / 12 variants / 84 directories**, FNV-1a **`0xE72DB257`**. Base RGBA — **`0x7592C1C5`**, два sequential reads.
   - Sections содержат 204 72-byte boxes, 12 16-byte profiles и 180 32-byte commands/180 12-byte batches/180 24-byte clips; text/glyph arrays пустые, поэтому не дублируются.
   - C99 variant smoke открывает и rasterizes все 12 frames, проверяет section descriptors, profile/batch counts, actual draw calls, missing environment и runtime disable. Отдельный D3D11 smoke сравнивает responsive RGBA/statistics с reference. Base smoke buffers увеличены до 65 536 bytes; пути вывода 12 images не пересекаются с входным package.

4. **Real Brave oracle и exact pixels.**
   - Изолированный Brave **159.1.101.68** повторно снял 12 responsive screenshots, base 640×480 и print, включая **224 `matchMedia` results** и computed colors для каждого environment. Print resolution — 800 Q8 (300 dpi).
   - Исправлена коллизия screen/print screenshot filename: print сохраняется как `browser-media-print-640x480.png`, поэтому screen hash больше не перезаписывается print pixels. SHA-256 каждого captured PNG проверяется генератором evidence и общим manifest gate.
   - Base frame совпал с Brave — **0 / 307 200 differing pixels**; все responsive frames — **0 / 12 073 916 differing pixels** при заданном допуске 0.1%. Reference/D3D11 parity подтверждён для base и всех variants.
   - Golden содержит twelve PNG и twelve RGBA files, binary package, evaluator JSON и machine-readable manifest. Evidence runner повторно запекает package, вызывает C99/disabled/D3D11/variant executables, сверяет RGBA/PNG и проверяет deterministic builds.

5. **Registration, gate и границы поддержки.**
   - CMake/CTest, manifest validator, native verifier и committed VS2013/2017/2019/2022/2026 solutions получили `athena_media_variants_smoke` и `athena_media_variants_d3d11_smoke`. GUID **2B8/2B9** используются во всех версиях; project counts — **452/452/520/520/520**, native registration — **377 VS2013 tests**.
   - Focused CTest — **6/6 за 22.20 s**. После исправления compile-guard полная VS2026 build прошла; полный CTest — **1 682/1 682 за 106.18 s**.
   - Committed VS2026 native verifier завершил **378 tests**, включая main/disabled/no-Conditional build/D3D11/responsive checks: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 305 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Runtime выбирает только запечённые exact environments; arbitrary viewport selection, dynamic runtime relayout, all units и complete Media Queries Level 3 не объявляются. До полной compiler/CI матрицы — **48 пунктов**. Следующий этап — **5.14.3 Containment и custom properties**.


## 2027-01-02 — Этап 5.14.3.1: Bounded CSS Variables 1 cascade

1. **Feature, versioned records и C99 API.**
   - Добавлены default-on `ATHENA_VARIABLES1_ENABLED`, feature **117** и append-only sections **158/159** для CSS Custom Properties Level 1. Старые package sections/strides и ABI не изменились.
   - 12-byte `athena_variable_t` хранит node, winning declaration, case-sensitive name ID, computed value ID и inherited/invalid/cycle flags. Аналогичный `athena_variable_use_t` хранит original consumer declaration, property name, resolved value и resolution flags.
   - Добавлены pure `athena_variable_parse()`, `athena_variable_at()`, `athena_variable()` и `athena_variable_use_at()`. Indexed lookup читает готовый record, node/name lookup использует binary search по canonical `(node_index,name_id)` order.
   - Validation проверяет versions/strides/flags/reserved, node kind, ordering, declaration/custom flags, property/name consistency и string IDs. Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled APIs — `NOT_COMPILED`.

2. **Bounded parser и canonical string storage.**
   - Whole-value `var()` parser обрабатывает whitespace, case-sensitive `--name`, balanced nested fallback, quoted parentheses, empty fallback и отклоняет trailing tokens/unbalanced input без allocations.
   - `semantic_builder::prepare_variable_strings()` интернирует names/fallbacks до canonical remap; scratch копия исключает invalidated pool pointers. `unset` всегда доступен для invalid-at-computed-value-time.
   - Разрешение заменяет целый `var()` на существующий canonical string ID, поэтому matched binary не требует дополнительных строк, substitution buffers или runtime parsing.

3. **Cascade, inheritance и cycle handling.**
   - На элементе хранится не более четырёх custom slots. Сначала вычисляются custom declarations всех matching rules с существующим origin/importance/specificity/order cascade, затем обычные declarations используют готовые значения независимо от порядка внутри rule.
   - Поддержаны inherited/initial/inherit/unset, `!important`, inline custom properties и CSS-wide invalid behavior. `all` не назначает custom properties.
   - Custom values вычисляются во временный четырёхrecord array и публикуются вместе: обе стороны dependency cycle получают invalid/cycle, не завися от порядка обхода. Nested fallback, missing names и external fallback при цикле обрабатываются итеративно максимум за восемь references.
   - Original declaration index передаётся в existing color/sizing handlers отдельно от временной substituted declaration. Computed records и DevTools-compatible lookup не ссылаются на stack copy.

4. **Case, Brave и executable tests.**
   - Добавлен `001306_css3_variables`: 15 элементов и 17 consumers для direct/inherited/inline values, `!important`, case-sensitive names, nested/missing fallback, dependency cycle, transparent missing background, inherited invalid foreground и variable dimensions.
   - Package — **12 160 bytes / 33 sections / 29 custom records / 17 resolved uses**, FNV-1a **`0xA88FFB12`**, два sequential reads. Испускаются **14 commands/batches/draw calls**; missing background transparent. RGBA FNV-1a — **`0x50A86A05`**.
   - Brave **159.1.101.68**, 640×480, DPR 1 подтвердил все **15 computed color/geometry records** и пустые custom values для initial/cycle. Reference/D3D11 PNG parity — **0 / 307 200 differing pixels** при допуске 0.1%.
   - C99 smoke проверяет parser, 29 custom records, 17 uses, colors/geometry, inherited/invalid/cycle flags, runtime disable и malformed reserved field. Compile-disabled test покрывает parser/lookups/extension. D3D11 test подтверждает reference parity.
   - Repeated/reversed-source-order/CRLF bakes побайтово детерминированы. Invalid CSS profile, duplicate feature и per-node overflow manifests отклоняются. Добавлены English README/case/docs, real capture и reproducible evidence runner.

5. **Registration, gate и границы поддержки.**
   - CMake/CTest, test manifest, manifest validator, native verifier и committed VS2013/2017/2019/2022/2026 solutions получили main/disabled/D3D11 targets и corpus. GUID **2BA–2BD** добавлены во все версии; project counts — **456/456/524/524/524**, native registration — **380 VS2013 tests**.
   - Focused CTest — **4/4 за 0.91 s**; полный VS2026 CTest — **1 686/1 686 за 85.39 s**. Committed native verifier завершил **381 test**, включая Variables main/disabled/D3D11: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 306 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Поддерживается whole-value substitution для `color`, `background-color`, `width`, `height`; максимум 4 distinct custom properties на элемент и 8 followed references. Token-stream interpolation, arbitrary property substitution, custom-property animation и complete CSS Variables 1 не объявляются. До полной compiler/CI матрицы — **47 пунктов**. Следующий этап — **5.14.3.2 CSS Contain 1/3**.


## 2027-01-02 — Этап 5.14.3.2: CSS Containment Levels 1/3

1. **Feature, versioned records и C99 API.**
   - Добавлены default-on `ATHENA_CONTAINMENT_ENABLED`, feature **118** и optional section **160**. Manifest directive `containment` доступен под `css-profile css3`; compile/runtime switches независимы.
   - 16-byte `athena_containment_t` хранит node/declaration IDs, computed flags, effective flags и четыре Q4 border widths. Old section IDs/strides и package ABI не изменились.
   - `athena_containment_at()` и binary `athena_containment()` проверяют versions/strides, unique sorted nodes, declaration/property consistency, element kind, flags и effective subset. Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled API — `NOT_COMPILED`.

2. **Parser и layout containment.**
   - Поддержаны `none`, `strict`, `content`, `layout`, `style`, `paint`, `size`, `inline-size`, `initial`, `inherit`, `unset` и order-independent комбинации. Duplicate/unknown tokens и смешанные shorthand invalid declarations не создают record.
   - Effective flags отделены от computed: layout/paint/size эффекты применяются к block/inline-block principal boxes, а не молча к любому display.
   - Layout containment изолирует внутренний flow от внешних floats и не выпускает contained floats наружу, без подмены через `overflow:hidden`. Block-formatting root после внешнего float перемещается ниже float; контрольный sibling без containment сохраняет прежнее положение.
   - Paint containment создаёт containing block для absolute/fixed descendants. Clip пересекается с исходным overflow/parent clips по padding box с учётом serialized Q4 borders.

3. **Size containment и runtime validation.**
   - Size containment убирает content contribution из automatic block height и intrinsic inline size, сохраняя layout самих детей и их overflow при отсутствии `paint`.
   - Float intrinsic width также учитывает size/inline-size. Content-box sizing использует существующий Box3 path: fixture с `width:120px` и `padding:4px` корректно получает outer width 128px и auto height 8px.
   - Runtime paint validator получил independent containment recomputation: padding box, overflow, parent intersection, axes и Q4 borders проверяются против serialized clip. Валидный zero-height strict clip допускается; повреждённые records/clips отклоняются.
   - Matched load остаётся двумя sequential reads; runtime не выполняет CSS parsing, allocation, DOM rebuild или relayout.

4. **Case, Brave и executable tests.**
   - Добавлен `001307_css3_containment`: девять records для `none`, `strict`, `content`, `size`, `inline-size`, `paint`, `layout`, `style` и `initial`, включая контрольный layout-ref и external floats.
   - Package — **12 352 bytes / 31 section / 9 records**, FNV-1a **`0x5083DE29`**, RGBA **`0x447C603D`**, два sequential reads. Emit — **20 commands / 16 batches / 14 clips / 15 draw calls**.
   - Brave **159.1.101.68**, 640×480, DPR 1 подтвердил **9/9 computed values и 18/18 parent/child DOMRects**: size 128×8, inline-size 0×30, layout BFC y=360, absolute child x=490/y=210 с padding-box clipping.
   - Reference и D3D11 совпали с Brave — **0 / 307 200 differing pixels** при допуске 0.1%. C99 smoke проверяет flags/rects/runtime disable/malformed flags, disabled smoke — extension, D3D11 — reference parity.
   - Invalid profile и duplicate manifests отклоняются; duplicate/unknown CSS values безопасно игнорируются без records. Repeated/reversed-source-order/CRLF bakes побайтово детерминированы. Добавлены English README/case/docs, capture и evidence runner.

5. **Registration, gate и границы поддержки.**
   - CMake/CTest, test manifest, manifest validator, native verifier и committed solutions получили main/disabled/D3D11/corpus targets. GUID **2BE–2C1** добавлены во все версии; project counts — **460/460/528/528/528**, native registration — **383 VS2013 tests**.
   - Полный VS2026 CTest — **1 690/1 690 за 92.88 s**. Committed native verifier завершил **384 tests**, включая containment main/disabled/D3D11: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 307 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Counter/style scoping, general inline-element containment, все fragmentation/stacking effects и complete Contain 1/3 не объявляются. До полной compiler/CI матрицы — **46 пунктов**. Следующий этап — **5.14.3.3 CSS Will Change 1**.


## 2027-01-02 — Этап 5.14.3.3: CSS Will Change 1 computed hints

1. **Feature, binary schema и C99 API.**
   - Добавлены default-on `ATHENA_WILLCHANGE1_ENABLED`, feature **119** и append-only sections **161/162**. Manifest directive `willchange1` включает модуль под `css-profile css3`.
   - 12-byte `athena_will_change_t` хранит node/declaration, first-property range, count и flags. 4-byte `athena_will_change_property_t` хранит owner node и canonical name string ID.
   - Добавлены `athena_will_change_at()`, binary `athena_will_change()` и `athena_will_change_property_at()`. Validation проверяет versions/strides/order, element kind, declaration/property consistency, ranges, flags, reserved и string IDs.
   - Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled APIs — `NOT_COMPILED`. Layer/cache/GPU resource creation отсутствует.

2. **Bounded parser и canonical names.**
   - Поддержаны `auto`, `transform`, `opacity`, `scroll-position`, `contents`, comma-separated custom identifiers, `initial`, `inherit`, `unset`. Transform/opacity дополнительно получают required `ATHENA_WILL_CHANGE_STACKING_CONTEXT`.
   - Каждый property token интернируется до canonical remap через scratch-owned source bytes; pool reallocation не повреждает следующие tokens.
   - Список публикуется только после полной валидации. `auto` в списке, CSS-wide keywords, trailing comma и более четырёх свойств не оставляют partial computed state.
   - Отдельный priority slot 255 исключает конфликт с `contain`; arrays увеличены до 256 entries без изменения binary ABI.

3. **Case и executable tests.**
   - Добавлен `001308_css3_will_change`: десять summary records и десять property-name records для auto/known/multiple/custom-ident/initial/inherit.
   - Package — **7 104 bytes / 31 section**, FNV-1a **`0xFF12A14A`**, RGBA **`0xD45E9A05`**, два sequential reads. Emit — **9 commands/batches/draw calls**.
   - C99 smoke проверяет все summaries, property names, flags/counts, runtime disable, malformed reserved field и out-of-range lookups. Disabled test проверяет extension, D3D11 test — reference parity.
   - Invalid profile и duplicate manifests отклоняются; invalid CSS lists не создают records. Repeated/reversed-source-order/CRLF bakes побайтово детерминированы.

4. **Brave oracle и exact rendering.**
   - Brave **159.1.101.68**, 640×480, DPR 1 подтвердил **10/10 computed strings**, включая `transform, opacity` и `left, background-color`.
   - Reference и D3D11 совпали с Brave — **0 / 307 200 differing pixels** при допуске 0.1%. Hints не меняют geometry или batching.
   - Добавлены English README/case/docs, isolated capture и evidence runner с binary/RGBA/PNG identities и deterministic checks.

5. **Registration, gate и границы поддержки.**
   - CMake/CTest, test manifest, manifest validator, native verifier и committed solutions получили main/disabled/D3D11/corpus targets. GUID **2C2–2C5** добавлены во все версии; project counts — **464/464/532/532/532**, native registration — **386 VS2013 tests**.
   - Полный VS2026 CTest — **1 694/1 694 за 87.46 s**. Committed native verifier завершил **387 tests**, включая Will Change main/disabled/D3D11: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 308 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - `var()` substitution, compositor layer construction, полные stacking/containing-block effects и complete Will Change 1 не объявляются. Этап 5.14.3 завершён; до полной compiler/CI матрицы — **45 пунктов**. Следующий этап — **5.14.4 Multicol/Regions/Shapes**.


## 2027-01-02 — Этап 5.14.4.1: Definite-height CSS Multi-column Layout

1. **Feature, binary schema и C99 API.**
   - Добавлены default-on `ATHENA_MULTICOL1_ENABLED`, feature **120** и append-only sections **163/164**. Manifest directive `multicol1` включает модуль под `css-profile css3`.
   - 16-byte `athena_multicol_t` хранит node/declaration, count, Q4 width/gap, fill и active/default flags. 8-byte `athena_multicol_item_t` хранит direct child, optional span declaration, assigned column и `SPAN_ALL`.
   - Добавлены indexed/binary `athena_multicol_at`, `athena_multicol`, `athena_multicol_item_at` и `athena_multicol_item`. Validation проверяет versions/strides/order, active flags, parent relationships, column ranges, declarations и element kinds.
   - Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled APIs — `NOT_COMPILED`. Runtime не выполняет parsing, allocations, DOM rebuild или relayout.

2. **Cascade и track computation.**
   - Поддержаны `column-count`, `column-width`, `column-gap`, `column-fill:auto`, `column-span:none/all`, `columns` shorthand и CSS-wide `initial/inherit/unset`. Count ограничен 16, размеры используют Q4.
   - Priority slots 256–261 исключают конфликты с Will Change и остальными свойствами. Invalid counts, negative gaps, unknown span и malformed shorthand не создают partial records.
   - Used track при одновременных width/count равен большему из specified width и available track, что подтверждено `columns:100px 2` → 155px при доступных 310px после gap.

3. **Offline column assignment и spanner.**
   - Direct children получают track по текущему definite-height column cursor. При row overflow выполняется переход в следующую колонку; отдельный child не фрагментируется в этом профиле.
   - `column-span:all` начинается после максимального bottom pre-spanner row и охватывает container. Bounded pre-spanner children переразмещаются по доступным колонкам, после чего flow сбрасывается в первую.
   - ACTIVE синхронизируется обратно во frame style. Container flags, actual item assignment и serialized records остаются согласованными. Overflow columns за пределами declared count отклоняются в текущем профиле.

4. **Case, Brave и executable tests.**
   - Добавлен `001309_css3_multicol`: три containers и 15 item records для definite-height auto fill, computed gaps, `columns` shorthand и `span:all`.
   - Package — **9 664 bytes / 31 section**, FNV-1a **`0x454253ED`**, RGBA **`0x47D79F95`**, два sequential reads. Emit — **18 commands/batches/draw calls**.
   - Brave **159.1.101.68**, 640×480, DPR 1 подтвердил **15/15 DOMRects**: три 100px tracks, два 155px shorthand tracks, spanner и post-spanner flow. Reference и D3D11 совпали с PNG — **0 / 307 200 differing pixels** при допуске 0.1%.
   - C99 smoke проверяет containers/items, column indices, geometry, runtime disable и malformed reserved field. Disabled test проверяет extension, D3D11 — reference parity.
   - Invalid profile/duplicate manifests отклоняются, invalid CSS values не создают records. Repeated/reversed-source-order/CRLF bakes побайтово детерминированы. Добавлены English README/case/docs, capture и evidence runner.

5. **Registration, gate и границы поддержки.**
   - CMake/CTest, test manifest, manifest validator, native verifier и committed solutions получили main/disabled/D3D11/corpus targets. GUID **2C6–2C9** добавлены во все версии; project counts — **468/468/536/536/536**, native registration — **389 VS2013 tests**.
   - Полный VS2026 CTest — **1 698/1 698 за 79.74 s**. Committed native verifier завершил **390 tests**, включая Multicol main/disabled/D3D11: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 309 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Balanced fill, fragmentation отдельного child, column rules, overflow columns, intrinsic/auto-height cases и complete Multi-column Layout 1 не объявляются. До полной compiler/CI матрицы — **44 пункта**. Следующий этап — **5.14.4.2 Multicol balancing/rules**.


## 2027-01-02 — Этап 5.14.4.2: Balanced auto-height Multi-column Layout

1. **Balanced active profile и validation.**
   - Feature 120 и sections 163/164 расширены без ABI changes: ACTIVE теперь допускает как definite-height `column-fill:auto`, так и balanced auto-height. Старые packages и C99 API не изменились.
   - Runtime validator больше не отклоняет ACTIVE при `column_fill=balance`. Container flags `ACTIVE|WIDTH_AUTO=3` проверены исполняемым lookup.
   - Для balanced используются максимум две колонки и до 16 direct non-fragmented children. Более сложные N-column/nested cases не включаются в этот профиль.

2. **Optimal contiguous partition.**
   - `multicol_balance_reflow()` вычисляет все допустимые contiguous source-order splits для двух колонок и выбирает split с минимальной максимальной высотой колонки.
   - Перед закрытием контейнера перезаписывает child x/y, assigned column records и bounded height counters, поэтому paint получает уже окончательную геометрию без runtime relayout.
   - Для 20/40/60/80 выбран split после третьего child: 120px/80px. Для 50/20/30 — после первого: 50px/50px. Container auto height равен большей колонке.
   - `break-inside: avoid` явно задан в fixture через существующий Fragmentation 3 профиль, поэтому browser не объединяет фрагменты одного child в отличающийся DOMRect.

3. **Case и executable tests.**
   - Добавлен `001310_css3_multicol_balance`: два auto-height containers и семь item records с разными высотами детей.
   - Package — **6 784 bytes / 33 sections / 2 containers / 7 items**, FNV-1a **`0xEC1C3836`**, RGBA **`0xF37E2315`**, два sequential reads. Emit — **9 commands/batches/draw calls**.
   - C99 smoke проверяет active flags, tracks, column assignments, container/child DOMRects и pixel output. Общий `athena_multicol_disabled_smoke` подтверждает compile/runtime disable без нового duplicate target. D3D11 совпадает с reference.
   - Invalid profile/duplicate manifests отклоняются, invalid values не создают records. Repeated/reversed-source-order/CRLF bakes побайтово детерминированы. Добавлены English README/case/docs, capture и evidence runner.

4. **Brave comparison и итоговый gate.**
   - Brave **159.1.101.68**, 640×480, DPR 1 подтвердил **2/2 container и 7/7 child DOMRects**. Reference/D3D11 PNG — **0 / 307 200 differing pixels** при допуске 0.1%.
   - Полный VS2026 CTest — **1 701/1 701 за 77.88 s**. Committed native verifier завершил **392 tests**: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 310 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.

5. **Registration и границы поддержки.**
   - CMake/CTest, test manifest, manifest validator, native verifier и committed solutions получили main/D3D11/corpus targets. GUID **2CA/2CB** добавлены во все версии; project counts — **470/470/538/538/538**, native registration — **391 VS2013 test**.
   - General N-column balancing, child fragmentation, column rules, overflow columns и complete Multi-column Layout 1 не объявляются. До полной compiler/CI матрицы — **43 пункта**. Следующий этап — **5.14.4.3 Multicol rules**.


## 2027-01-02 — Этап 5.14.4.3: Multi-column rule painting

1. **Feature, binary schema и C99 API.**
   - Добавлены default-on `ATHENA_MULTICOL_RULES_ENABLED`, feature **121** и optional section **165**. Manifest directive `multicol-rules` требует предварительный `multicol1`.
   - 28-byte `athena_multicol_rule_t` хранит rect, RGBA, owner/declaration IDs, style и active flags. `athena_multicol_rule_at()` проверяет versions/strides/order, declarations, element kinds и paint geometry.
   - Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled lookup — `NOT_COMPILED`. Runtime не создаёт layers, cache или GPU resources.

2. **Cascade и shorthand.**
   - Поддержаны `column-rule`, `column-rule-width`, `column-rule-style`, `column-rule-color`, thin/medium/thick и numeric widths, `none/hidden/solid`, CSS3 colors и `currentColor` default.
   - Priority slots 262–265 не конфликтуют с Multicol и Will Change. Shorthand tokens интернируются до canonical remap через scratch-owned source bytes.
   - Invalid styles, negative widths и malformed declarations не создают partial records.

3. **Geometry и paint validation.**
   - Solid rules создаются после окончательного definite/balanced layout. Каждый record центрируется в gap, ограничен его шириной и не меняет track widths.
   - Paint builder добавляет rules после содержимого в существующий batch pipeline. `athena_detail_multicol_rule_command()` разрешает rectangle только при совпадении owner, geometry, RGBA, style и active flags с section 165.
   - Два sequential reads сохраняются; matched binary не требует parsing, allocations, DOM rebuild или relayout.

4. **Case и executable tests.**
   - Добавлен `001311_css3_multicol_rules`: definite container с red rule и balanced auto-height container с blue rule, семь non-fragmented children.
   - Package — **7 040 bytes / 34 sections / 2 containers / 7 items / 2 rule records**, FNV-1a **`0x42304BA6`**, RGBA **`0xED9B6285`**, два sequential reads. Emit — **11 commands/batches/draw calls**.
   - Definite record: x=173, width 4, height 100. Balanced: x=174, width 2, height 120. Gap 20px, track 145px.
   - C99 smoke проверяет item DOMRects, rule geometry/colors, runtime disable и malformed reserved field. Disabled test проверяет extension, D3D11 — reference parity.
   - Invalid profile/duplicate manifests и unsupported values проверены. Repeated/reversed-source-order/CRLF bakes побайтово детерминированы. Добавлены English README/case/docs, capture и evidence runner.

5. **Brave, registration и итоговый gate.**
   - Brave **159.1.101.68**, 640×480, DPR 1 подтвердил computed rule properties и все DOMRects. Reference/D3D11 PNG — **0 / 307 200 differing pixels** при допуске 0.1%.
   - CMake/CTest, test manifest, manifest validator, native verifier и committed solutions получили main/disabled/D3D11/corpus targets. GUID **2CC–2CF** добавлены во все версии; project counts — **474/474/542/542/542**, native registration — **394 VS2013 tests**.
   - Полный VS2026 CTest — **1 705/1 705 за 121.10 s**. Committed native verifier завершил **395 tests**: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 311 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Non-solid styles, spanner rule segmentation, functional colors с embedded spaces и complete Multi-column Layout 1 не объявляются. До полной compiler/CI матрицы — **42 пункта**. Следующий этап — **5.14.4.4 Historical Regions 3**.


## 2027-01-02 — Этап 5.14.4.4: Historical Regions declarations

1. **Feature, records и C99 API.**
   - Добавлены default-on `ATHENA_REGIONS3_ENABLED`, feature **122** и optional section **166** для historical Regions 3. Manifest directive `regions3` включает модуль под `css-profile css3`.
   - 12-byte `athena_region_flow_t` хранит node/declaration, optional canonical flow-name ID, kind и break flags. Records отсортированы по `(node, kind)`.
   - Добавлены `athena_region_flow_at()` и binary `athena_region_flow()` с проверкой versions/strides/order, declaration/property consistency, element kinds и name IDs.
   - Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled APIs — `NOT_COMPILED`. Records не создают region chains или reflow.

2. **Cascade и invalid handling.**
   - Поддержаны `flow-into`, `flow-from` и `region-overflow: auto|break`, включая `none`, `initial`, `inherit` и `unset`.
   - Flow names используют существующий canonical string pool, дополнительных строк или runtime caches не требуется.
   - Invalid values и CSS-wide keywords внешего вида `revert/revert-layer/default` не создают partial records. Multicol serializer больше не завершает `apply_rules` раньше добавления Regions records.

3. **Case и executable tests.**
   - Добавлен `001312_css3_regions`: независимые `flow-into: content`, `flow-from: content` и `region-overflow: break` на трёх элементов, чтобы один declaration slot не скрывал разные cases.
   - Package — **3 904 bytes / 30 sections / 3 records**, FNV-1a **`0xBFC2ED50`**, RGBA **`0xB4422A85`**, два sequential reads. Emit — **3 commands/batches/draw calls**.
   - C99 smoke проверяет canonical names, kinds, break flag, geometry, runtime disable и malformed reserved field. Disabled test проверяет extension, D3D11 — reference parity.
   - Invalid profile/duplicate manifests и invalid values проверены. Repeated/reversed-source-order/CRLF bakes побайтово детерминированы. Добавлены English README/case/docs, capture и evidence runner.

4. **Brave support oracle и итоговый gate.**
   - Brave **159.1.101.68**, 640×480, DPR 1 сообщает `CSS.supports=false` для всех historical properties и `undefined` computed values. Pixel comparison — no-reflow baseline, не доказательство region chains.
   - Reference и D3D11 совпали с Brave — **0 / 307 200 differing pixels** при допуске 0.1%.
   - Полный VS2026 CTest — **1 709/1 709 за 115.47 s**. Committed native verifier завершил **398 tests**: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 312 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.

5. **Registration и границы поддержки.**
   - CMake/CTest, test manifest, manifest validator, native verifier и committed solutions получили main/disabled/D3D11/corpus targets. GUID **2D0–2D3** добавлены во все версии; project counts — **478/478/546/546/546**, native registration — **397 VS2013 tests**.
   - Region chains, content reflow и complete historical Regions 3 остаются pending. До полной compiler/CI матрицы — **41 пункт**. Следующий этап — **5.14.4.5 Shapes/Exclusions и pagination**.



## 2027-01-02 — Этап 5.14.4.5: Bounded Shapes и atomic-inline exclusions

1. **Feature, versioned records и C99 API.**
   - Добавлены default-on `ATHENA_SHAPES1_ENABLED`, feature **123** и optional section **167**. Manifest directive `shapes1` требует `css-profile css3` и отклоняет duplicate/incompatible profiles.
   - 22-byte `athena_shape_t` хранит node/declaration IDs, kind, bit flags, четыре Q4 inset components, Q4 margin, Q8 threshold и reserved field. Records сортируются по `(node, kind)`.
   - `athena_shape_at()` и binary `athena_shape()` проверяют section version/stride/order, declaration/property consistency, element kind, flags, threshold range и reserved data. Runtime disable возвращает `UNSUPPORTED_FEATURE`, compile-disabled APIs — `NOT_COMPILED`.

2. **Cascade и независимость historical shape.**
   - Поддержаны `shape-outside: inset(...)`, `shape-margin`, `shape-image-threshold` и historical `shape` с `none/initial/inherit/unset` там, где это входит в текущий профиль.
   - Historical inset хранится отдельно от active `shape-outside`. Исправлен исходный дефект этапа: обработка `shape` больше не сбрасывает exclusion flags и не перезаписывает современную геометрию.
   - Explicit inherited outside state использует parent exclusion flag; invalid values и `revert` не создают partial records. Дополнительных runtime caches, layers или allocations нет.

3. **Подтверждённая Brave atomic-inline геометрия.**
   - Для horizontal left float + atomic inline-block реализован right-inset exclusion. `shape-margin` восстанавливает inset reduction максимум до ordinary float boundary, что подтверждено отдельными Brave experiments и окончательным capture.
   - Обычный float даёт x=60, inset 10px + margin 10px — x=240 в своём wrapper, inset-only — x=390. Historical declaration не вызывает reflow.
   - Text line shaping и расширение text exclusion за ordinary float boundary не включены в этот профиль; image-alpha threshold rasterization, circle/ellipse/polygon/url и exclusion positioning остаются следующими этапами.

4. **Case, binary package и executable tests.**
   - Добавлен `001313_css3_shapes` с тремя independent wrappers, пятью records и тремя measured DOMRects. Package — **5 952 bytes / 30 sections**, FNV-1a **`0x6C5FA134`**, RGBA **`0x67A995B5`**, два sequential reads. Emit — **6 commands/batches/draw calls**.
   - C99 smoke проверяет все fields/flags/kinds, indexed/binary lookups, x=60/240/390, runtime disable и malformed reserved field. Compile-disabled test проверяет extension bitmap и `NOT_COMPILED`; D3D11 побайтово совпадает с reference.
   - Два negative manifests отклоняются, invalid CSS values не создают records. Repeated/reversed-source-order/CRLF bakes побайтово детерминированы. Добавлены English case/docs, capture и evidence runner.

5. **Brave, registration и итоговый gate.**
   - Brave **159.1.101.68**, 640×480, DPR 1 подтвердил computed modern properties, unsupported historical `shape` и все три DOMRects. Reference/D3D11 PNG — **0 / 307 200 differing pixels** при допуске 0.1%.
   - CMake/CTest, test manifest, manifest validator, native verifier и committed solutions получили main/disabled/D3D11/corpus targets. GUID **2D4–2D7** добавлены во все версии; project counts — **482/482/550/550/550**, VS2013 registration — **400 tests**.
   - Полный VS2026 CTest — **1 713/1 713 за 117.90 s**. Committed native verifier выполнил **463 test invocations**: `Native solution verification passed: vs26`, exit code 0.
   - Manifest gate — **1 313 cases / 2 370 mappings**, solutions **5/5**, registry **1 099 / 215 PASS**, feature generator — zero changed files, `git diff --check` и final evidence `--check` прошли.
   - Complete Shapes 1/Exclusions и general browser-identical rendering не объявляются. До полной compiler/CI матрицы — **40 пунктов**. Следующий этап — **5.14.4.6 Historical pagination templates**.
