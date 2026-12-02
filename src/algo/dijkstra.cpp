#include "algo/dijkstra.h"

#include <algorithm>

namespace algo {

namespace {

struct QueueEntry {
    core::NodeId node;
    core::Seconds distance;
};

struct GreaterByDist {
    bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const noexcept {
        if (lhs.distance == rhs.distance) {
            return lhs.node > rhs.node;
        }
        return lhs.distance > rhs.distance;
    }
};

using Queue = std::priority_queue<QueueEntry, std::vector<QueueEntry>, GreaterByDist>;

using ParentMap = std::unordered_map<core::NodeId, std::pair<core::NodeId, core::EdgeId>>;

Path reconstruct_path(const ParentMap& parent, core::NodeId from, core::NodeId to,
                      core::Seconds totalTime) {
    std::vector<core::NodeId> nodes{to};
    core::NodeId current = to;
    while (current != from) {
        current = parent.at(current).first;
        nodes.push_back(current);
    }
    std::reverse(nodes.begin(), nodes.end());
    return Path{std::move(nodes), totalTime};
}

} // namespace

std::optional<Path> Dijkstra::find_path(const core::Graph& graph, core::NodeId from,
                                        core::NodeId to) const {
    if (from >= graph.node_count() || to >= graph.node_count()) {
        return std::nullopt;
    }
    if (from == to) {
        return Path{{from}, 0.0};
    }

    std::unordered_map<core::NodeId, core::Seconds> dist;
    dist.reserve(graph.node_count());
    dist.emplace(from, 0.0);

    ParentMap parent;

    Queue queue;
    queue.push(QueueEntry{from, 0.0});

    std::unordered_set<core::NodeId> settled;

    while (!queue.empty()) {
        const QueueEntry current = queue.top();
        queue.pop();

        if (current.node == to) {
            return reconstruct_path(parent, from, to, dist.at(to));
        }
        if (!settled.insert(current.node).second) {
            continue;
        }

        for (const core::Edge& edge : graph.edges_from(current.node)) {
            if (edge.isBlocked) {
                continue;
            }

            const core::Seconds candidate = dist.at(current.node) + graph.edge_weight(edge.id);

            const auto known = dist.find(edge.to);
            if (known != dist.end() && known->second <= candidate) {
                continue;
            }

            dist[edge.to] = candidate;
            parent[edge.to] = {current.node, edge.id};
            queue.push(QueueEntry{edge.to, candidate});
        }
    }

    return std::nullopt;
}

} // namespace algo
