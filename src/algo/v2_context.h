#pragma once

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

#include "algo/road_router.h"
#include "core/graph.h"
#include "core/types.h"

namespace algo {

// shared v2 data: the road graph with pre-blocked closures plus cached legs
struct V2Context {
    core::Graph graph;
    // station index -> map node, truck index -> start node
    std::vector<core::NodeId> stationNodes;
    std::vector<core::NodeId> truckStartNodes;
    double deadlineMinutes = 0.0;
    double makespanWeight = 0.05;
    RoadRouter router;
    // a full path table over map nodes, filled once per case
    std::unordered_map<std::uint64_t, std::optional<LegPath>> legCache;

    // a cached leg between map nodes, an empty optional means no available path
    const std::optional<LegPath>& leg(core::NodeId from, core::NodeId to) const;

    // computes every pair once, all evaluations reuse the table
    void fill_leg_cache();
};

std::uint64_t leg_key(core::NodeId from, core::NodeId to);

} // namespace algo