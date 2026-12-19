# 000002 — C++11 consumer + C++11 implementation

## Что тестируется

Проверяются C++11 literal adapters, explicit-size UTF-8 views и binary compatibility errors. Implementation и consumer компилируются как C++11.

## References

- ISO/IEC 14882:2011 (C++11).
- `athena.h`, SECTIONS 06–12.
- `AGENTS.md`, правила UTF-8 и binary versioning.

Browser reference не применяется: тест проверяет API и validation, а не rendering.

## Входные условия

- Consumer: `cpp11_consumer.cpp`.
- Implementation: `tests/support/implementation_cpp11.cpp`.
- Используются ASCII literals, embedded null, UTF-8 surrogate sequence и truncated four-byte sequence.
- MSVC v120 использует ordinary literal только для ASCII, поскольку не поддерживает `u8` literals.

## Ожидаемое поведение

- `ATHENA_TEXT_VIEW("Athena")` содержит шесть bytes и совпадает с null-terminated view.
- Embedded null сохраняется в explicit-size view и не делает UTF-8 invalid.
- Surrogate sequence `ED A0 80` и truncated sequence отклоняются.
- Default header принимается.
- Новый major и serialization ABI отклоняются соответствующими status codes.
- Более новый minor без required features совместим.
- Required feature, отсутствующая в runtime, возвращает `ATHENA_STATUS_NOT_COMPILED`.
- Некорректное alignment `3` отклоняется.
- Приложение выводит `athena C++11 smoke: success` и возвращает exit code 0.

## Критерии прохождения

Все checks успешны на VS2013/2017/2019/2022/2026 и WSL GCC/Clang без compiler warnings.

## Запуск

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_cpp11_smoke$' --output-on-failure
```
