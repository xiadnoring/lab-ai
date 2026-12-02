#include "test_util.h"

#include "algo/astar.h"
#include "algo/initial_planner.h"
#include "app/graph_builder.h"
#include "core/graph.h"
#include "sim/rerouter.h"
#include "sim/simulation.h"

namespace {

void blocking_only_edge_breaks_connectivity() {
    core::Graph graph;
    graph.add_node();
    graph.add_node();
    graph.add_edge(0, 1, 5.0);

    const algo::ZeroHeuristic heuristic;
    const algo::AStar astar(heuristic);

    const auto before = astar.find_path(graph, 0, 1);
    check(before.has_value(), "path exists before blockage", __FILE__, __LINE__);

    graph.block_edge(0);
    const auto after = astar.find_path(graph, 0, 1);
    check(!after.has_value(), "single blocked edge kills path", __FILE__, __LINE__);

    graph.unblock_edge(0);
    const auto restored = astar.find_path(graph, 0, 1);
    check(restored.has_value(), "unblock restores path", __FILE__, __LINE__);
}

void empty_graph_returns_nothing() {
    const core::Graph graph;
    const algo::ZeroHeuristic heuristic;
    const algo::AStar astar(heuristic);
    const auto path = astar.find_path(graph, 0, 0);
    check(!path.has_value(), "empty graph has no paths", __FILE__, __LINE__);
}

void simulation_completes_on_tiny_case() {
    // full cycle: parser -> plan -> simulation with blockages and the rerouter
    const auto data = app::parse_case(tiny_case_json());
    if (!data) {
        check(false, "tiny case parses", __FILE__, __LINE__);
        return;
    }

    const algo::CaseView view = make_case_view(*data);
    auto city = app::build_city_graph(view);
    const algo::ZeroHeuristic heuristic;
    const algo::AStar astar(heuristic);
    const algo::Solution plan = algo::InitialPlanner(view).build();

    core::Rng rng(42);
    const sim::Rerouter rerouter(astar, nullptr);
    sim::SimulationConfig config;
    config.vanCount = 1;
    config.blockProbabilityPerTick = 0.05;

    sim::SimulationLoop loop(view, city.graph, astar, plan, rerouter, rng, config);
    const sim::SimulationStats stats = loop.run();

    check(stats.makespanMinutes > 0.0, "simulation advances clock", __FILE__, __LINE__);
    check(stats.totalTravelMinutes > 0.0, "vans actually travel", __FILE__, __LINE__);
}

} // namespace

bool run_reroute_tests() {
    blocking_only_edge_breaks_connectivity();
    empty_graph_returns_nothing();
    simulation_completes_on_tiny_case();
    return test_failures() == 0;
}
