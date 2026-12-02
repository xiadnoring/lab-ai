#pragma once

#include <optional>
#include <span>
#include <vector>

#include "core/graph.h"
#include "core/types.h"

namespace algo {

// a leg between two stops as an explicit edge sequence with both metrics
struct LegPath {
    std::vector<core::EdgeId> edges;
    core::Seconds minutes = 0.0;
    double km = 0.0;
};

// dijkstra on a weighted road graph: fastest first, a shorter km breaks ties
class RoadRouter {
public:
    std::optional<LegPath> find_path(const core::Graph& graph, core::NodeId from,
                                     core::NodeId to, std::span<const double> closureMinutes = {},
                                    double minute = 0.0) const;
};

} // namespace algo