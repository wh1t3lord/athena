# 000009 — CI и manifest validation

## Что тестируется

Проверяются dependency-free validator `tools/check_manifests.py` и CI workflows для hosted Windows/Linux/macOS и self-hosted legacy Windows/WSL toolchains.

## References

- `.github/workflows/ci.yml`.
- `.github/workflows/legacy-windows.yml`.
- `tests/manifest.txt` и `tests/standards/`.
- `AGENTS.md`, CI/CD и commit checklist.

Browser reference не применяется: тест проверяет repository metadata и build automation.

## Входные условия

- Python 3 standard library; third-party packages не требуются.
- Hosted MSVC Windows, GCC/Clang Linux и AppleClang macOS.
- Debug и Release configurations.
- Self-hosted runner labels `windows`, `athena-toolchain` и опционально `wsl` для legacy jobs.

## Ожидаемое поведение

- Validator проверяет record field counts, IDs, targets, directories, README titles/sections, statuses и reference commit hashes.
- Validator также проверяет пять committed solutions, counts projects, toolsets, относительные paths и output directories.
- Все numbered directories зарегистрированы; отсутствуют unregistered cases.
- Level 3 inventory покрывает все 36 modules из закреплённого CSSWG root.
- Hosted CI выполняет configure/build/CTest и applications-only build для каждого matrix entry.
- Legacy workflow запускается вручную и вызывает проверенные offline VS/WSL generators.
- Ошибка metadata или failed test приводит к nonzero exit.

## Критерии прохождения

Локальный validator завершается с summary `9 cases` и `36/36`. YAML files имеют валидную структуру, а фактические CI runs завершаются успешно на доступных runners.

## Запуск

```sh
python3 tools/check_manifests.py
```

Legacy Windows:

```text
Actions → Legacy Windows Toolchains → Run workflow
```
