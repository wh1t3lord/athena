# 000004 — Athena implementation as C++20

## Что тестируется

Проверяется второй supported integration mode: пользователь определяет `ATHENA_IMPLEMENTATION` и компилирует всю implementation непосредственно как C++20.

## References

- ISO/IEC 14882:2020 (C++20).
- `char8_t` proposal P0482R6: https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0482r6.html
- `athena.h`, SECTIONS 01 и 09–12.
- Test `000003_cpp20_cpp11_interop` описывает общие UTF-8 expectations.

## Входные условия

- Implementation: `tests/support/implementation_cpp20.cpp`.
- Consumer переиспользуется из `000003_cpp20_cpp11_interop`, чтобы не дублировать behavior checks.
- Implementation и consumer компилируются как C++20 и линкуются вместе.
- Toolchain поддерживает C++20.

## Ожидаемое поведение

- C++11-compatible implementation не ломается под C++20.
- `char8_t` adapters и `ATHENA_TEXT_VIEW` компилируются без преобразования через `std::string`.
- Все UTF-8 checks успешны.
- Приложение выводит success и возвращает exit code 0.

## Критерии прохождения

Тест проходит на VS2019/2022/2026 и WSL GCC/Clang без warnings. Duplicate symbols отсутствуют: implementation находится ровно в одном translation unit.

## Запуск

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_cpp20_single_smoke$' --output-on-failure
```
