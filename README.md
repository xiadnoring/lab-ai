# rebalancer 

## Сборка

```bash
cmake 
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
- клик по дороге — закрыть/открыть её вручную; с галочкой
  **Recompute paths on closures** фургоны перестраиваются на лету
  (игнорируются зафиксированные `edge_ids` из файла решения);
- горячие клавиши: `Space` — пауза/старт, `R` — сброс, `H` — скрыть панели.

Формат поддерживается один — v2 (weighted graph, `benchmarks_v2`).
Кейсы v1 (grid, без `nodes`/`edges`) визуализатором не читаются и дают
понятную ошибку; сам v1 (папка `benchmarks/`, `--simulate`) остаётся в репо
без изменений — живой объезд из v1-симуляции это отдельное демо через CLI.