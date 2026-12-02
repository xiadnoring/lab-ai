# Task: Smart Scooter Rebalancing — A* + Evolutionary Algorithm

## 1. Что строим
Консольное приложение на C++20 (модули), реализующее ядро хакатонного прототипа
smart rebalancing of shared scooters.
Ядро = два алгоритма, изученных на курсе:
- A* — поиск кратчайших путей по графу города с учётом весов/пробок
- эволюционный алгоритм — распределение зон по фургонам и порядок объезда

Дополнительно: real-time rerouting при блокировке ребра.

## 2. Технологический стек
- язык: C++20 с модулями (import/export module)
- стандартная библиотека подключается модулями: import <vector>; import <optional>; ...
- сборка: CMake >= 3.28, цель с CXX_STANDARD 20, CXX_MODULE_STD ON
- компилятор: GCC 14+ / Clang 17+ / MSVC 19.38+
- тесты: Catch2 v3 (или собственный lightweight assert-based runner)
- никаких внешних зависимостей для алгоритмов
- headless CLI, ввод/вывод через файлы (json или простой text format)

## 3. Стиль кода — строго
### 3.1. Регистр
- функции и методы: snake_case
- переменные (локальные, поля): camelCase
- типы, классы, struct, enum: PascalCase
- константы времени компиляции: UPPER_SNAKE_CASE
- члены приватных полей: camelCase (без суффикса _)
- шаблонные параметры: PascalCase
- namespace: короткие, snake_case (например core, algo, sim)

### 3.2. Комментарии
- язык: русский
- начинаются со строчной буквы
- без точки и иных знаков препинания в конце
- объясняют только ключевые идеи (почему, а не что)
- не комментировать очевидное (i++ и т.п.)
- одна строка — одна мысль, максимум ~120 символов
- примеры:

  // эвристика а* должна быть допустимой иначе теряем оптимальность
  double heuristicCost = distance_estimate(current, goal);

  // штраф растёт квадратично чтобы сильнее наказывать перегруз фургона
  double penalty = kCapacityWeight * overload * overload;

### 3.3. Форматирование
- отступ 4 пробела
- фигурные скобки на новой строке (allman)
- максимальная длина строки 120
- один оператор на строку
- пробел после ключевых слов, без пробела перед ; и ,
- никаких using namespace std
- явные include/import в каждом модуле

### 3.4. Общий тон
- код имитирует senior-разработчика: минимализм, явные имена, отсутствие магии
- предпочтение std::optional / std::expected вместо bool + out-параметров
- const везде, где возможно
- noexcept где оправдано
- никаких сырых new/delete
- никакого goto
- магические числа вынесены в constexpr

## 4. SOLID — обязательные требования
- s: у каждого модуля одна причина для изменения
  graph — только структура графа
  astar — только поиск пути
  evolution — только оптимизация
  traffic — только динамика весов
  blockage — только блокировки
  reroute — только реакция на события
- o: новые стратегии (pathfinder, allocator, fitness, selection) добавляются
  через интерфейсы без правки существующего кода
- l: любая реализация PathFinder корректно заменяет другую
  (A*, Dijkstra, BFS должны быть взаимозаменяемы там, где нужен контракт)
- i: дробить интерфейсы
  IPathFinder — только поиск пути
  IRouteOptimizer — только планирование порядка и назначения
  IRerouter — только реакция на блокировку
  не сливать в god-interface
- d: application зависит от абстракций (интерфейсов), а не от конкретных классов
  внедрение через конструктор или фабрики

## 5. Модули C++20
Файловая структура (module partitions):

  src/
    core/
      graph.cppm                 export module core.graph;
      types.cppm                 export module core.types;
    algo/
      path_finder.cppm           export module algo.path_finder;      // интерфейс
      astar.cppm                 export module algo.astar;
      dijkstra.cppm              export module algo.dijkstra;         // для бенчмарка
      evolution.cppm             export module algo.evolution;
      fitness.cppm               export module algo.fitness;
    sim/
      traffic.cppm               export module sim.traffic;
      blockage.cppm              export module sim.blockage;
      rerouter.cppm              export module sim.rerouter;
    app/
      main.cpp                   int main()
      benchmark_runner.cppm      export module app.benchmark_runner;
  tests/
    astar_test.cpp
    evolution_test.cpp
    reroute_test.cpp

Каждый модуль экспортирует только публичный интерфейс.
Детали реализации в module :private; или в .cpp-модулях.

## 6. Публичные интерфейсы (эскиз)

  // core.types
  export namespace core
  {
      using NodeId   = std::uint32_t;
      using EdgeId   = std::uint32_t;
      using ZoneId   = std::uint32_t;
      using VanId    = std::uint32_t;
      using Seconds  = double;
      using Scooters = int;
  }

  // core.graph
  export namespace core
  {
      struct Edge
      {
          EdgeId id;
          NodeId from;
          NodeId to;
          Seconds baseTravelTime;
          bool    isBlocked;
      };

      class Graph
      {
      public:
          const Edge* find_edge(NodeId from, NodeId to) const noexcept;
          std::span<const Edge> edges_from(NodeId from) const noexcept;
          Seconds edge_weight(EdgeId id) const noexcept;
          void block_edge(EdgeId id) noexcept;
          void unblock_edge(EdgeId id) noexcept;
          // ...
      };
  }

  // algo.path_finder
  export namespace algo
  {
      struct Path
      {
          std::vector<NodeId> nodes;
          Seconds totalTime;
      };

      class IPathFinder
      {
      public:
          virtual ~IPathFinder() = default;
          virtual std::optional<Path>
          find_path(const core::Graph& graph,
                    core::NodeId      from,
                    core::NodeId      to) const = 0;
      };
  }

  // algo.astar
  export namespace algo
  {
      class AStar final : public IPathFinder
      {
      public:
          explicit AStar(IHeuristic const& heuristic) noexcept;
          std::optional<Path>
          find_path(const core::Graph& graph,
                    core::NodeId      from,
                    core::NodeId      to) const override;
      };

      class IHeuristic
      {
      public:
          virtual ~IHeuristic() = default;
          virtual core::Seconds
          estimate(core::NodeId from, core::NodeId to) const = 0;
      };
  }

  // algo.evolution
  export namespace algo
  {
      struct ZoneTask
      {
          core::ZoneId   zoneId;
          core::Scooters deltaScooters;   // + забрать, - высадить
      };

      struct VanPlan
      {
          core::VanId              vanId;
          std::vector<ZoneTask>    tasks;   // порядок объезда
      };

      struct Plan
      {
          std::vector<VanPlan> vans;
      };

      struct EvolutionParams
      {
          std::size_t populationSize     = 200;
          std::size_t generations        = 500;
          double      crossoverRate      = 0.85;
          double      mutationRate       = 0.15;
          std::size_t tournamentSize     = 3;
          std::size_t elitismCount       = 5;
          std::chrono::milliseconds timeLimit{ 30'000 };
          std::uint32_t seed             = 42;
      };

      class IRouteOptimizer
      {
      public:
          virtual ~IRouteOptimizer() = default;
          virtual Plan optimize(const Plan& initialPlan,
                                const EvolutionParams& params) const = 0;
      };

      class EvolutionOptimizer final : public IRouteOptimizer
      {
      public:
          EvolutionOptimizer(IFitness const&    fitness,
                             ICrossover const&  crossover,
                             IMutation const&   mutation,
                             ISelection const&  selection,
                             IPathFinder const& pathFinder,
                             const core::Graph& graph) noexcept;

          Plan optimize(const Plan& initialPlan,
                        const EvolutionParams& params) const override;
      };
  }

## 7. A* — спецификация
- f(n) = g(n) + h(n), открытое множество — std::priority_queue по f
- закрытое множество — std::vector<bool> по NodeId (или unordered_set при разряжённом графе)
- допускается только admissible-эвристика (straight-line / max_speed)
  если координат нет — вернуть 0 и деградировать до Dijkstra
- учитывать флаг Edge::isBlocked: заблокированные рёбра не расширяются
- веса брать через Graph::edge_weight (уже с учётом трафика)
- восстанавливать Path через parent-map
- сложность O((V + E) log V), без рекурсии
- edge cases:
  - from == to → путь из одной вершины, время 0
  - недостижимо → std::nullopt
  - граф пуст → std::nullopt

## 8. Эволюционный алгоритм — спецификация
### 8.1. Представление
- хромосома = Plan (vector<VanPlan>)
- каждый VanPlan — упорядоченный список ZoneTask
- сумма deltaScooters по зонам должна покрыть требуемые изменения
  недостающие задачи покрываются в mutation (add missing task)
### 8.2. Fitness
- makespan = max по фургонам (сумма времени проезда между последовательными
  зонами через A* + время обслуживания)
- penalties:
  - pCapacity = kCapacityWeight * Σ max(0, loadAfterTask - capacity)
  - pImbalance = kImbalanceWeight * Σ |remainingDelta|
  - pUnreachable = kUnreachableWeight * count(unreachable zones)
- итог: fitness = makespan + penalties (минимизируем)
- штрафы квадратичные, чтобы избегать граничных решений
### 8.3. Операторы
- selection: tournament size = 3
- elitism: k лучших переходят в следующее поколение без изменений
- crossover:
  - для порядка внутри фургона — Order Crossover (OX)
  - для распределения зон между фургонами — двухточечный по VanPlan
- mutation (равновероятно):
  - swap двух задач внутри фургона
  - reverse подотрезка (2-opt)
  - перенос зоны из одного фургона в другой
  - переупорядочивание задач в случайном фургоне
- никакой мутации, нарушающей sum(delta) — вместо этого добавляется
  корректирующая задача
### 8.4. Остановка
- достигли generations
- или timeout EvolutionParams::timeLimit
- или стагнация: лучший fitness не улучшается kStagnationGenerations = 50
### 8.5. Детерминизм
- seed из EvolutionParams::seed
- std::mt19937 во всех случайных операциях
- один и тот же вход + seed = один и тот же выход

## 9. Rerouting — спецификация
- после события блокировки Rerouter получает:
  blockedEdgeId, currentVanId, remainingTasks, currentPosition
- текущий план не пересчитывается глобально, если осталось < kTasksToKeep
  (только пересчёт пути до следующей зоны через A*)
- если следующая зона недостижима — перезапуск EvolutionOptimizer
  на оставшихся задачах с текущих позиций фургонов
- время перепланирования ≤ 5 секунд, иначе вернуть исходный план
- логировать: event, affected vans, time spent, old/new makespan

## 10. Симуляция
- TrafficSimulator: меняет веса рёбер по расписанию слотов
  (morning / daytime / evening / night) коэффициентами
- BlockageSimulator: по seed генерирует события блокировки
  с заданной вероятностью на такт
- SimulationLoop: тик = kTickSeconds (например 30 секунд),
  на каждом тике обновить веса, применить события, вызвать rerouter,
  обновить позиции фургонов вдоль пути
- вывод в stdout в формате, пригодном для презентации:
  time, vanId, position, remainingTasks, makespan

## 11. Бенчмарки и метрики
- вход: СМОТРИ ПАПКУ ./benchmarks
- сравнивать A* vs Dijkstra в отчёте (для защиты — «используем A*, потому что
  быстрее на тех же путях»)
- evolution: записывать bestFitnessByGeneration для отчёта

## 12. Definition of Done
- компилируется без warning-ов на -Wall -Wextra -Wpedantic
- проходит тесты:
  - A* на эталонном графе даёт известный кратчайший путь
  - A* корректно возвращает nullopt при блокировке единственного пути
  - A* с эвристикой 0 совпадает по стоимости с Dijkstra
  - evolution детерминирован при фиксированном seed
  - evolution улучшает фитнес относительно случайного старта
  - rerouter возвращает валидный план после блокировки за < 5 секунд
- benchmark_runner прогоняет три уровня и пишет result.json
- demo: одна команда запуска `./rebalancer --benchmark medium --simulate`
  печатает псевдо-realtime лог и итоговую метрику
- комментарии соответствуют стилю из раздела 3.2 (русский, строчная,
  без пунктуации, только ключевые идеи)
- публичные заголовки только через export module, без экспонирования деталей

## 13. Запрещено
- использовать сторонние библиотеки для A* или GA (boost graph, etc.)
- using namespace std в заголовках модулей
- сырые указатели на владение
- макросы кроме include guard-ов модулей (их быть не должно вообще)
- глобальное состояние (кроме std::mt19937, инкапсулированного в Rng)
- TODO/FIXME в основном коде
- комментарии-пересказ кода («увеличиваем i на 1»)
- нарушение SOLID ради «быстрее написать»

## 14. Пример стиля (эталон)

  export module algo.astar;

  import <queue>;
  import <unordered_map>;
  import <vector>;
  import <optional>;
  import core.graph;
  import algo.path_finder;

  export namespace algo
  {
      class AStar final : public IPathFinder
      {
      public:
          explicit AStar(const IHeuristic& heuristic) noexcept
              : heuristic(heuristic) {}

          std::optional<Path>
          find_path(const core::Graph& graph,
                    core::NodeId      from,
                    core::NodeId      to) const override
          {
              if (from == to)
              {
                  // тривиальный случай без обхода графа
                  return Path{ { from }, 0.0 };
              }

              // g-оценка накопленной стоимости от старта
              std::unordered_map<core::NodeId, core::Seconds> gScore;
              gScore[from] = 0.0;

              std::priority_queue<OpenEntry,
                                  std::vector<OpenEntry>,
                                  CompareByF> openSet;
              openSet.push(make_entry(from, 0.0, heuristic.estimate(from, to)));

              while (!openSet.empty())
              {
                  auto current = openSet.top();
                  openSet.pop();

                  if (current.node == to)
                  {
                      return reconstruct_path(gScore, to);
                  }

                  for (const auto& edge : graph.edges_from(current.node))
                  {
                      // блокировка ребра исключает его из расширения
                      if (edge.isBlocked)
                      {
                          continue;
                      }

                      auto tentative = gScore[current.node]
                                     + graph.edge_weight(edge.id);
                      if (!better_than_known(gScore, edge.to, tentative))
                      {
                          continue;
                      }

                      gScore[edge.to] = tentative;
                      parent[edge.to] = { current.node, edge.id };
                      openSet.push(make_entry(
                          edge.to,
                          tentative,
                          tentative + heuristic.estimate(edge.to, to)));
                  }
              }

              return std::nullopt;
          }

      private:
          const IHeuristic& heuristic;
          mutable std::unordered_map<core::NodeId, ParentLink> parent;
          // ...
      };
  }