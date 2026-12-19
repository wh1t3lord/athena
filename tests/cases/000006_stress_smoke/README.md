# 000006 — `athena_stress` deterministic smoke

## Что тестируется

Проверяются три execution modes C++20 stress-приложения: чистый render-thread, раздельные simulation/render threads с bounded SPSC queue и task-system с двумя workers.

## References

- `apps/common/workload.hpp`.
- `apps/stress/main.cpp`.
- `AGENTS.md`, threading и application verification rules.

Browser reference не применяется: сравниваются deterministic workload results, а не изображения.

## Входные условия

- 16 frames, 64 tasks на frame.
- Один и тот же deterministic `workload_value(frame, task)` во всех modes.
- Simulation/render queue: четыре reusable frame packets, acquire/release publication.
- Task system: два реальных `std::thread`, unique output slot для каждой task.
- Аргументы frames/tasks проверяются без exception-based parsing.

## Ожидаемое поведение

- Все modes выполняют одинаковое число operations и frames.
- Checksum всех modes совпадает с single-thread baseline.
- Несоответствие checksum является failed test.
- Приложение завершает все threads и не зависает при заполнении queue.
- `--frames`, `--tasks` и `--mode` позволяют запускать отдельные scenarios.
- Приложение выводит `deterministic modes: success` и возвращает 0.

## Критерии прохождения

Repeated runs дают одинаковый checksum. VS2019/2022/2026 и WSL GCC/Clang проходят smoke без crashes, data-race symptoms, warnings и thread leaks.

## Запуск

```sh
athena_stress --smoke
athena_stress --frames 32 --tasks 64 --mode simulation-render
athena_stress --frames 32 --tasks 64 --mode tasks
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_stress_smoke$' --output-on-failure
```

Actual Athena rendering подключается на соответствующем backend этапе; текущий smoke проверяет execution architecture и determinism.
