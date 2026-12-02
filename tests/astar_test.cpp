#include "test_util.h"

#include "algo/astar.h"
#include "algo/dijkstra.h"
#include "core/graph.h"
#include "core/types.h"

namespace {

core::Graph make_chain_graph() {
    // 0 -> 1 -> 2 is cheaper than the direct 0 -> 2
    core::Graph graph;
    graph.add_node();
    graph.add_node();
    graph.add_node();
    graph.add_edge(0, 1, 1.0);
    graph.add_edge(1, 2, 1.0);
    graph.add_edge(0, 2, 3.0);
    return graph;
}

void shortest_path_found() {
    const core::Graph graph = make_chain_graph();
    const algo::ZeroHeuristic heuristic;
    const algo::AStar astar(heuristic);

    const auto path = astar.find_path(graph, 0, 2);
    check(path.has_value(), "astar finds path", __FILE__, __LINE__);
    if (path) {
        check_close(path->totalTime, 2.0, 1e-9, "astar cost is optimal", __FILE__, __LINE__);
        check(path->nodes.size() == 3, "astar path passes through node 1", __FILE__, __LINE__);
    }
}

void trivial_path_is_single_node() {
    const core::Graph graph = make_chain_graph();
    const algo::ZeroHeuristic heuristic;
    const algo::AStar astar(heuristic);

    const auto path = astar.find_path(graph, 1, 1);
    check(path.has_value(), "trivial path exists", __FILE__, __LINE__);
    if (path) {
        check_close(path->totalTime, 0.0, 1e-9, "trivial path costs nothing", __FILE__, __LINE__);
        check(path->nodes.size() == 1, "trivial path is one node", __FILE__, __LINE__);
    }
}

void blocked_edge_makes_unreachable() {
    core::Graph graph = make_chain_graph();
    // block both edges leading to node 2
    graph.block_edge(1);
    graph.block_edge(2);

    const algo::ZeroHeuristic heuristic;
    const algo::AStar astar(heuristic);
    const auto path = astar.find_path(graph, 0, 2);
    check(!path.has_value(), "blocked destination is unreachable", __FILE__, __LINE__);
}

void zero_heuristic_matches_dijkstra() {
    const core::Graph graph = make_chain_graph();
    const algo::ZeroHeuristic heuristic;
    const algo::AStar astar(heuristic);
    const algo::Dijkstra dijkstra;

    const auto astarPath = astar.find_path(graph, 0, 2);
    const auto dijkstraPath = dijkstra.find_path(graph, 0, 2);
    check(astarPath.has_value() && dijkstraPath.has_value(), "both finders return paths", __FILE__,
          __LINE__);
    if (astarPath && dijkstraPath) {
        check_close(astarPath->totalTime, dijkstraPath->totalTime, 1e-9,
                    "astar with zero heuristic equals dijkstra", __FILE__, __LINE__);
    }
}

} // namespace

bool run_astar_tests() {
    shortest_path_found();
    trivial_path_is_single_node();
    blocked_edge_makes_unreachable();
    zero_heuristic_matches_dijkstra();
    return test_failures() == 0;
}
