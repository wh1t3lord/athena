# 000005 — `athena_conformance` smoke

## Что тестируется

Проверяется C++20 entry point conformance-приложения: чтение ordered manifest, уникальность IDs/targets, наличие README sections, выбор case, циклическая навигация Left/Right и held-key repeat.

## References

- `tests/manifest.txt`.
- `AGENTS.md`, правила numbered tests и `athena_conformance`.
- `apps/common/navigation.hpp`.
- `apps/conformance/main.cpp`.

Browser reference не применяется: visual rendering ещё не вызывается этим smoke test.

## Входные условия

- Application: `athena_conformance`, C++20.
- `--root <repository>` задаёт корень исходников без абсолютных путей в binary.
- Manifest содержит cases `000001–000009`.
- Navigation repeat: delay 350 ms, interval 90 ms.
- External dependencies отсутствуют.

## Ожидаемое поведение

- `--list` выводит все cases в manifest order.
- `--case 000005` выводит только соответствующую запись; несуществующий ID возвращает ошибку.
- README каждого case существует и содержит обязательные sections.
- Right/Left переходят между cases, переход за границу выполняется циклически.
- Первое направление применяется сразу; до 350 ms повторов нет; затем repeat срабатывает с периодом 90 ms и обрабатывает несколько elapsed intervals одним update.
- `--smoke` выводит `9 cases, README validation and held-key repeat: success` и возвращает 0.

## Критерии прохождения

Приложение проходит на VS2019/2022/2026 и WSL GCC/Clang. Отсутствуют crashes, invalid reads, compiler warnings и неправильные index transitions.

## Запуск

```sh
athena_conformance --root . --list
athena_conformance --root . --case 000005
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_conformance_smoke$' --output-on-failure
```

Следующий rendering этап добавит graphical reference/diff views; текущий smoke проверяет только working CLI и navigation foundation.
