# 000007 — `athena_profiler` integrated overlay smoke

## Что тестируется

Проверяются bounded profiling history, средний FPS, GPU percentile, heavy-document counters и формирование CPU/GPU overlay непосредственно в output того же приложения.

## References

- `apps/common/profiling.hpp`.
- `apps/profiler/main.cpp`.
- `AGENTS.md`, profiling и no-global-state rules.

Browser reference не применяется: проверяется telemetry/overlay, а не correctness rendering.

## Входные условия

- Heavy document model: 24000 nodes, 96000 attributes, 72000 declarations и 4001 selectors по умолчанию.
- Восемь deterministic profile samples.
- Bounded history: 64 samples с ring overwrite.
- CPU/GPU samples на этом этапе synthetic и обязаны быть явно помечены `simulated`.

## Ожидаемое поведение

- History содержит требуемое число samples; average FPS и GPU p95 вычисляются.
- Overlay содержит FPS, CPU/GPU milliseconds, nodes, draw calls и batches.
- GPU section содержит MainUI bar; CPU section содержит DOM/Style/Layout/Paint bars.
- Output явно содержит `CPU(simulated)` и `GPU(simulated)`, поэтому synthetic data не выдаётся за hardware measurement.
- Приложение выводит `synthetic history and integrated overlay: success` и возвращает 0.

## Критерии прохождения

VS2019/2022/2026 и WSL GCC/Clang проходят smoke. Пустая history корректно обрабатывается; overlay labels присутствуют; crashes и compiler warnings отсутствуют.

## Запуск

```sh
athena_profiler --smoke
athena_profiler --frames 16 --nodes 100000
ctest --test-dir build/<toolchain> -C Debug \
  -R '^athena_profiler_smoke$' --output-on-failure
```

GPU timestamp queries, Tracy transport и graphical timeline подключаются на profiling/backend этапе. Текущий тест проверяет работающий in-app data/display foundation.
