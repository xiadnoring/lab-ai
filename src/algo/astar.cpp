#include "algo/astar.h"

#include <algorithm>

namespace algo {

namespace {

struct OpenEntry {
    core::NodeId node;
    core::Seconds fScore;
};

struct GreaterByF {
    bool operator()(const OpenEntry& lhs, const OpenEntry& rhs) const noexcept {
        // the id tie-break makes the traversal order deterministic
        if (lhs.fScore == rhs.fScore) {
            return lhs.node > rhs.node;
        }
        return lhs.fScore > rhs.fScore;
    }
};

using OpenQueue = std::priority_queue<OpenEntry, std::vector<OpenEntry>, GreaterByF>;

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

std::optional<Path> AStar::find_path(const core::Graph& graph, core::NodeId from,
                                     core::NodeId to) const {
    if (from >= graph.node_count() || to >= graph.node_count()) {
        return std::nullopt;
    }
    if (from == to) {
        // trivial case without graph traversal
        return Path{{from}, 0.0};
    }

    std::unordered_map<core::NodeId, core::Seconds> gScore;
    gScore.reserve(graph.node_count());
    gScore.emplace(from, 0.0);

    ParentMap parent;

    OpenQueue openSet;
    openSet.push(OpenEntry{from, heuristic.estimate(from, to)});

    std::unordered_set<core::NodeId> closedSet;

    while (!openSet.empty()) {
        const OpenEntry current = openSet.top();
        openSet.pop();

        if (current.node == to) {
            return reconstruct_path(parent, from, to, gScore.at(to));
        }
        if (!closedSet.insert(current.node).second) {
            continue;
        }

        for (const core::Edge& edge : graph.edges_from(current.node)) {
            // a blocked edge is excluded from expansion
            if (edge.isBlocked) {
                continue;
            }

            const core::Seconds tentative = gScore.at(current.node) + graph.edge_weight(edge.id);

            const auto known = gScore.find(edge.to);
            if (known != gScore.end() && known->second <= tentative) {
                continue;
            }

            gScore[edge.to] = tentative;
            parent[edge.to] = {current.node, edge.id};
            openSet.push(OpenEntry{edge.to, tentative + heuristic.estimate(edge.to, to)});
        }
    }

    return std::nullopt;
}

} // namespace algo
