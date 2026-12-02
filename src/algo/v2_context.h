#pragma once

#include <cstdint>
#include <optional>
#include <unordered_map>
#include <vector>

#include "algo/road_router.h"
#include "core/graph.h"
#include "core/types.h"

namespace algo {

// shared v2 data: the open road graph, timed closures, and cached open legs
struct V2Context {
    core::Graph graph;
    // station index -> map node, truck index -> start node
    std::vector<core::NodeId> stationNodes;
    std::vector<core::NodeId> truckStartNodes;
    double deadlineMinutes = 0.0;
    double makespanWeight = 0.05;
    RoadRouter router;
    // Earliest closure per edge, or infinity for a road that stays open.
    std::vector<double> closureMinutes;

    struct Travel {
        bool reached = false;
        double minutes = 0.0;
        double km = 0.0;
    };

    Travel travel(core::NodeId from, core::NodeId to, double departureMinute,
                  std::vector<core::EdgeId>* traversed = nullptr) const;
    // a full path table over map nodes, filled once per case
    std::unordered_map<std::uint64_t, std::optional<LegPath>> legCache;

    // a cached leg between map nodes, an empty optional means no available path
    const std::optional<LegPath>& leg(core::NodeId from, core::NodeId to) const;

    // computes every pair once, all evaluations reuse the table
    void fill_leg_cache();
};

std::uint64_t leg_key(core::NodeId from, core::NodeId to);

} // namespace algo
