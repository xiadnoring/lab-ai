#pragma once

#include <cstddef>
#include <optional>
#include <span>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "core/types.h"

namespace core {

struct Edge {
    EdgeId id;
    NodeId from;
    NodeId to;
    Seconds baseTravelTime;
    bool isBlocked;
    // the length in km only matters on weighted road graphs, euclidean cases keep zero
    double distanceKm;
};

// the graph stores only topology and base weights, weight dynamics live outside
class Graph {
public:
    NodeId add_node();

    EdgeId add_edge(NodeId from, NodeId to, Seconds baseTravelTime);

    // road graphs carry a real length per edge, euclidean cases stay with the default
    EdgeId add_edge(NodeId from, NodeId to, Seconds baseTravelTime, double distanceKm);

    const Edge* find_edge(NodeId from, NodeId to) const noexcept;

    std::span<const Edge> edges_from(NodeId from) const noexcept;

    // the weight already includes the current traffic factor
    Seconds edge_weight(EdgeId id) const noexcept;

    double edge_distance(EdgeId id) const noexcept;

    void set_edge_factor(EdgeId id, Seconds factor);

    void block_edge(EdgeId id);

    void unblock_edge(EdgeId id);

    bool is_blocked(EdgeId id) const noexcept;

    std::size_t node_count() const noexcept;

    std::size_t edge_count() const noexcept;

private:
    // the blocked flag lives in edge copies inside the adjacency lists
    void patch_blocked_flag(EdgeId id, bool blocked);

    std::vector<std::vector<Edge>> adjacency;
    std::unordered_map<EdgeId, Seconds> weightById;
    std::unordered_map<EdgeId, double> distanceById;
    std::unordered_set<EdgeId> blockedIds;
    NodeId nextNodeId = 0;
    EdgeId nextEdgeId = 0;
};

} // namespace core
