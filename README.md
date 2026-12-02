# rebalancer 

## Сборка

```bash
cmake -S . -B build
cmake --build build
```

## Запуск

```bash
./build/rebalancer --case benchmarks/cases/easy_daytime_s100.json \
    --time-limit-ms 5000 --optimizer ea --out solution.json
```

Флаги:
- `--case <path.json>` — бенчмарк-кейс (формат официального benchmark.py)
- `--time-limit-ms <ms>` — бюджет оптимизатора (по умолчанию 5000)
- `--optimizer <ea|pso>` — EA (основной) или PSO (альтернатива), оба за интерфейсом `IRouteOptimizer`
- `--simulate` — после решения прогнать тиковую симуляцию: случайные блокировки дорог,
  фургоны перерасчитывают маршрут через A* (`SimulationLoop` + `Rerouter`)
- `--out <path.json>` — записать решение в формате, совместимом с бенчмарком
- `--stop-plan` (v2) — записать остановки без `edge_ids` для пересчёта путей при воспроизведении

## Валидация

```bash
python3 benchmarks/benchmark.py evaluate benchmarks/cases/easy_daytime_s100.json solution.json
python3 benchmarks_v2/benchmark.py evaluate benchmarks_v2/cases/easy_daytime_s100.json solution_v2.json
```

## Тесты

```bash
./build/rebalancer_tests         
./build/rebalancer_tests astar    # по одному: astar|case|evo|reroute|v2
```

## Визуализатор

`vizualizator.html` — самодостаточная страница (открывается в браузере без сервера):

- открывается сразу со встроенным демо: дорогу перекрывают на 1-й минуте,
  фургон перестраивает маршрут в обход (4.9 км / 8 мин, 1 reroute — цифры со слайда);
- **Case JSON / Solution JSON** — загрузить кейс v2 и решение, например
  `benchmarks_v2/cases/easy_daytime_s108.json`;
- **🤖 Solve (greedy)** — если файла решения нет, страница сама строит план
  жадным агентом прямо в браузере;
- **⏭ Closure** — прыжок к моменту первого перекрытия (для живого демо);
- клик по дороге добавляет перекрытие на текущей минуте, повторный клик
  отменяет его. Включите **Recompute paths on closures**, чтобы браузер
  пересчитал пути из загруженного решения с явными `edge_ids`;
- горячие клавиши: `Space` — пауза/старт, `R` — сброс, `H` — скрыть панели.

Чтобы показать маршруты команды, запустите C++ и загрузите кейс и полученный
`solution.json` в визуализатор. Оставьте **Recompute paths on closures**
выключенным, чтобы воспроизвести записанные `edge_ids`.

```bash
./build/rebalancer --case benchmarks_v2/cases/edge_closure_detour.json --out solution.json
python3 benchmarks_v2/benchmark.py evaluate benchmarks_v2/cases/edge_closure_detour.json solution.json
```

Повторите запуск с `--stop-plan`, если хотите увидеть отметку объезда,
который визуализатор рассчитывает сам. V1-симуляция доступна через CLI
с флагом `--simulate`.
