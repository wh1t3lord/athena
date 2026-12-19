# 000003 — C++20 consumer + C++11 implementation

## Что тестируется

Проверяется интеграция C++20 application с отдельно скомпилированной C++11 implementation. Особое внимание уделяется `char8_t`, `std::u8string`, Cyrillic literals и `ATHENA_TEXT_VIEW`.

## References

- ISO/IEC 14882:2020 (C++20).
- `char8_t` proposal P0482R6: https://www.open-std.org/jtc1/sc22/wg21/docs/papers/2018/p0482r6.html
- `athena.h`, SECTIONS 01, 06 и 09.

Browser reference не применяется: проверяются bytes и ABI, а не glyph rendering.

## Входные условия

- Consumer: `cpp20_consumer.cpp`, C++20.
- Implementation: `tests/support/implementation_cpp11.cpp`, C++11.
- Toolchain поддерживает C++20. На VS2013/VS2017 target не создаётся.
- Используются Cyrillic, `std::u8string`, emoji `U+1F600` и macro-created literal views.

## Ожидаемое поведение

- `char8_t*` и `std::u8string::data()` принимаются C++ adapters без копирования.
- Explicit byte size сохраняется.
- Все корректные UTF-8 sequences проходят validation, включая four-byte emoji.
- C++20 consumer успешно линкуется с C++11 implementation без STL в C ABI.
- Приложение выводит `athena C++20 smoke: success (char8_t=1)` на конфигурациях с `char8_t` и возвращает exit code 0.

## Критерии прохождения

Все checks успешны на VS2019/2022/2026 и WSL GCC/Clang. Compiler warnings отсутствуют.

## Запуск

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_cpp20_smoke$' --output-on-failure
```
