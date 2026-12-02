#pragma once

#include <chrono>
#include <optional>
#include <string>
#include <vector>

#include "algo/path_finder.h"
#include "core/graph.h"
#include "core/types.h"

namespace app {

struct PathFinderTiming {
    std::string name;
    std::optional<core::Seconds> totalTime;
    double elapsedMs;
};

struct PathFinderComparison {
    PathFinderTiming first;
    PathFinderTiming second;
    bool sameCost;
};

// timing of a single query for the a* vs dijkstra report
template<typename Finder>
PathFinderTiming time_path_finder(const std::string& name, const Finder& finder,
                                  const core::Graph& graph, core::NodeId from, core::NodeId to) {
    const auto startedAt = std::chrono::steady_clock::now();
    const auto path = finder.find_path(graph, from, to);
    const double elapsedMs = std::chrono::duration<double, std::milli>(
                                 std::chrono::steady_clock::now() - startedAt)
                                 .count();
    std::optional<core::Seconds> cost;
    if (path) {
        cost = path->totalTime;
    }
    return PathFinderTiming{name, cost, elapsedMs};
}

} // namespace app
