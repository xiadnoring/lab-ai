cmake_minimum_required(VERSION 3.28)

project(rebalancer
    VERSION 0.1.0
    DESCRIPTION "Smart scooter rebalancing: A* + evolutionary algorithm"
    LANGUAGES CXX
)

set(CMAKE_CXX_STANDARD 20)
set(CMAKE_CXX_STANDARD_REQUIRED ON)
set(CMAKE_CXX_EXTENSIONS OFF)
set(CMAKE_EXPORT_COMPILE_COMMANDS ON)

set(REBALANCER_WARNING_FLAGS
    -Wall
    -Wextra
    -Wpedantic
)

# core: the graph structure and shared types only
add_library(core STATIC
    src/core/graph.cpp
)
target_include_directories(core PUBLIC src)
target_compile_features(core PUBLIC cxx_std_20)
target_compile_options(core PRIVATE ${REBALANCER_WARNING_FLAGS})

# algo: path search and optimization
add_library(algo STATIC
    src/algo/astar.cpp
    src/algo/dijkstra.cpp
    src/algo/evaluator.cpp
    src/algo/evaluator_v2.cpp
    src/algo/heuristic.cpp
    src/algo/initial_planner.cpp
    src/algo/initial_planner_v2.cpp
    src/algo/operators.cpp
    src/algo/pso.cpp
    src/algo/evolution.cpp
    src/algo/road_router.cpp
    src/algo/v2_context.cpp
)
target_link_libraries(algo PUBLIC core)
target_compile_options(algo PRIVATE ${REBALANCER_WARNING_FLAGS})

# sim: weight dynamics, blockages, route recomputation
add_library(sim STATIC
    src/sim/simulation.cpp
    src/sim/traffic.cpp
    src/sim/blockage.cpp
    src/sim/rerouter.cpp
)
target_link_libraries(sim PUBLIC core algo)
target_compile_options(sim PRIVATE ${REBALANCER_WARNING_FLAGS})

# app: case parser, benchmarks, entry point
add_library(app_core STATIC
    src/app/case_io.cpp
    src/app/case_io_v2.cpp
    src/app/graph_builder.cpp
    src/app/json.cpp
    src/app/solution_writer.cpp
    src/app/solution_writer_v2.cpp
    src/app/v2_runner.cpp
)
target_link_libraries(app_core PUBLIC core algo sim)
target_compile_options(app_core PRIVATE ${REBALANCER_WARNING_FLAGS})

add_executable(rebalancer src/app/main.cpp)
target_link_libraries(rebalancer PRIVATE app_core)
target_compile_options(rebalancer PRIVATE ${REBALANCER_WARNING_FLAGS})

# tests: an own assert runner, no external dependencies
enable_testing()

add_executable(rebalancer_tests
    tests/test_main.cpp
    tests/astar_test.cpp
    tests/case_test.cpp
    tests/evolution_test.cpp
    tests/reroute_test.cpp
    tests/v2_test.cpp
)
target_include_directories(rebalancer_tests PRIVATE tests)
target_link_libraries(rebalancer_tests PRIVATE core algo sim app_core)
target_compile_options(rebalancer_tests PRIVATE ${REBALANCER_WARNING_FLAGS})

add_test(NAME all_tests COMMAND rebalancer_tests)
