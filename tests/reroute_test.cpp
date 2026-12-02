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

// Close the next road after reaching the junction. The graph is directed:
// a restart at the already visited pickup would strand this van.
class CloseAfterPickup final : public algo::IPathFinder {
public:
    CloseAfterPickup(core::Graph& graph, const algo::AStar& astar) : graph(graph), astar(astar) {}

    std::optional<algo::Path> find_path(const core::Graph& roads, core::NodeId from,
                                       core::NodeId to) const override {
        auto path = astar.find_path(roads, from, to);
        if (from == 1 && to == 2 && !closed) {
            graph.block_edge(1);
            closed = true;
        }
        return path;
    }

private:
    core::Graph& graph;
    const algo::AStar& astar;
    mutable bool closed = false;
};

void simulation_keeps_pending_stops() {
    core::Graph graph;
    for (int i = 0; i < 5; ++i) {
        graph.add_node();
    }
    graph.add_edge(0, 1, 0.5);
    graph.add_edge(1, 2, 0.5);
    graph.add_edge(1, 3, 0.5);
    graph.add_edge(3, 2, 0.5);
    graph.add_edge(2, 4, 0.5);
    const algo::ZeroHeuristic heuristic;
    const algo::AStar astar(heuristic);
    const CloseAfterPickup pathFinder(graph, astar);
    const algo::CaseView view;
    algo::Solution plan;
    algo::Route route;
    route.truckIndex = 0;
    for (const int station : {0, 1, 3}) {
        algo::Stop stop;
        stop.isDepot = false;
        stop.stationIndex = station;
        route.stops.push_back(stop);
    }
    plan.routes.push_back(route);

    core::Rng rng(42);
    const sim::Rerouter rerouter(astar, nullptr);
    sim::SimulationConfig config;
    config.blockProbabilityPerTick = 0.0;
    sim::SimulationLoop loop(view, graph, pathFinder, plan, rerouter, rng, config);
    const auto stats = loop.run();

    check(stats.rerouteEvents == 1 && stats.unreachableEvents == 0,
          "closure triggers a single successful reroute", __FILE__, __LINE__);
    check_close(stats.totalTravelMinutes, 2.0, 1e-9,
                "van takes detour and visits both pending stops", __FILE__, __LINE__);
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
    simulation_keeps_pending_stops();
    return test_failures() == 0;
}
