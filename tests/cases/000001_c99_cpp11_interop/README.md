# 000001 — C99 consumer + C++11 implementation

## Что тестируется

Проверяется базовый C ABI Athena: C99 translation unit вызывает implementation, скомпилированную как C++11. Проверяются version API, runtime feature bitmap, UTF-8 validation и 64-byte binary header.

## References

- ISO/IEC 9899:1999 (C99), draft: https://www.open-std.org/jtc1/sc22/wg14/www/docs/n1256.pdf
- `athena.h`, SECTIONS 03–08 и 10–12.
- `AGENTS.md`, правила языков, UTF-8 и binary compatibility.

Browser reference не применяется: визуальный rendering в этом тесте отсутствует.

## Входные условия

- Consumer: `c99_consumer.c`, C99.
- Implementation: `tests/support/implementation_cpp11.cpp`, C++11.
- Exceptions отключены для C++ implementation.
- External dependencies отсутствуют.
- UTF-8 non-ASCII данные заданы байтами, чтобы не зависеть от source execution charset.

## Ожидаемое поведение

- Возвращаются версии library `0.0.1` и binary format `1.0.0`.
- Default config проходит validation.
- Runtime enable отсутствующей compiled feature возвращает `ATHENA_STATUS_NOT_COMPILED`; disable восстанавливает valid config.
- ASCII, empty и корректные UTF-8 bytes принимаются; overlong sequence `C0 80` отклоняется.
- Default binary header проходит validation; повреждённый magic возвращает `ATHENA_STATUS_BAD_MAGIC`.
- Приложение выводит `athena C99 smoke: success` и возвращает exit code 0.

## Критерии прохождения

Все `ATHENA_TEST_CHECK` успешны на VS2013/2017/2019/2022/2026 и WSL GCC/Clang. Предупреждения компиляции запрещены настройками `/WX` и `-Werror`.

## Запуск

```sh
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_c99_smoke$' --output-on-failure
```

Generated executables и object files находятся только в `build/<toolchain>`.
