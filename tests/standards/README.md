# Standards и test manifests

Эти файлы являются исходным инвентарём будущих conformance-задач. Запись `PLANNED` означает только запланированную область реализации и не является заявлением о поддержке.

## Файлы

- `html.txt` — HTML/XHTML profiles и нормативные publications.
- `css.txt` — CSS1/2/2.1, все Level 3 directories из закреплённого `w3c/csswg-drafts`, historical Level 3 drafts и отдельно согласованные Level 1/2 families.
- `rml.txt` — RML/RCSS documentation inventory.
- `references.txt` — immutable source commits, browser reference и test corpus versions.

## Формат записей

Основной разделитель: `|`.

HTML/CSS module record:

```text
id|family|level|publication URL|source path|implementation status
```

`source path` относится к commit, указанному в `references.txt`. Для historical publications используется `historical` вместо source path.

## Статусы реализации

- `PLANNED` — поведение включено в scope, реализация не начата.
- `IMPLEMENTING` — реализация начата, conformance ещё не подтверждён.
- `PASS` — все обязательные applicable tests пройдены.
- `FAIL` — есть проваленные обязательные tests.
- `N/A:<reason>` — поведение неприменимо к UI scope, причина обязательна.
- `BLOCKED:<reason>` — внешняя блокировка, причина и доказательства обязательны.

Наличие записи в manifest не разрешается трактовать как поддержку feature.

## Правила тестов

1. Каждое отдельное поведение получает стабильный test ID и папку `tests/cases/NNNNNN_slug/`.
2. README теста содержит spec anchors, references, inputs, environment, expected behavior и pass criteria.
3. Одно поведение не дублируется для каждого backend; backend variants перечисляются в одном case.
4. Modern behavior сравнивается с закреплённым Chromium-based browser.
5. Historical profiles используют spec-derived goldens. Chromium не рассматривается как эмулятор HTML1/CSS1.
6. JavaScript/Web APIs вне UI scope получают явный `N/A:<reason>`; rendering/DOM behavior через C99 API тестируется.
7. Superseded historical drafts сохраняются в инвентаре, но повторные tests текущего successor не дублируются.
8. При обновлении spec commit или browser создаётся отдельная запись в `HISTORY.md` с изменениями references и результатами comparison.

## CSS scope

Все Level 3 directories были получены из root listing pinned `w3c/csswg-drafts` commit. Дополнительные Level 1/2 records выделены как `separate` или `related`: они необходимы для Flexbox/Grid/Transforms/Animations/Transitions, RCSS, SVG и распространённого CSS3-era behavior. Modules Level 4+ включаются только через отдельный будущий profile и не смешиваются с CSS Level 3 profile.
