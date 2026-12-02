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