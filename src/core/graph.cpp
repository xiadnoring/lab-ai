#include "core/graph.h"

namespace core {

NodeId Graph::add_node() {
    adjacency.emplace_back();
    return nextNodeId++;
}

EdgeId Graph::add_edge(NodeId from, NodeId to, Seconds baseTravelTime) {
    return add_edge(from, to, baseTravelTime, 0.0);
}

EdgeId Graph::add_edge(NodeId from, NodeId to, Seconds baseTravelTime, double distanceKm) {
    const EdgeId id = nextEdgeId++;
    adjacency.at(from).push_back(Edge{id, from, to, baseTravelTime, false, distanceKm});
    weightById.emplace(id, baseTravelTime);
    distanceById.emplace(id, distanceKm);
    return id;
}

const Edge* Graph::find_edge(NodeId from, NodeId to) const noexcept {
    if (from >= adjacency.size()) {
        return nullptr;
    }
    for (const Edge& edge : adjacency[from]) {
        if (edge.to == to) {
            return &edge;
        }
    }
    return nullptr;
}

std::span<const Edge> Graph::edges_from(NodeId from) const noexcept {
    if (from >= adjacency.size()) {
        return {};
    }
    return adjacency[from];
}

Seconds Graph::edge_weight(EdgeId id) const noexcept {
    const auto it = weightById.find(id);
    return it == weightById.end() ? 0.0 : it->second;
}

double Graph::edge_distance(EdgeId id) const noexcept {
    const auto it = distanceById.find(id);
    return it == distanceById.end() ? 0.0 : it->second;
}

void Graph::set_edge_factor(EdgeId id, Seconds factor) {
    const auto it = weightById.find(id);
    if (it != weightById.end()) {
        it->second *= factor;
    }
}

void Graph::block_edge(EdgeId id) {
    blockedIds.insert(id);
    patch_blocked_flag(id, true);
}

void Graph::unblock_edge(EdgeId id) {
    blockedIds.erase(id);
    patch_blocked_flag(id, false);
}

bool Graph::is_blocked(EdgeId id) const noexcept {
    return blockedIds.contains(id);
}

std::size_t Graph::node_count() const noexcept {
    return adjacency.size();
}

std::size_t Graph::edge_count() const noexcept {
    return weightById.size();
}

// the blocked flag lives in edge copies inside the adjacency lists
void Graph::patch_blocked_flag(EdgeId id, bool blocked) {
    for (auto& bucket : adjacency) {
        for (Edge& edge : bucket) {
            if (edge.id == id) {
                edge.isBlocked = blocked;
            }
        }
    }
}

} // namespace core
