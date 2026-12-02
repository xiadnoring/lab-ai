#include "algo/road_router.h"

#include <algorithm>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>

namespace algo {

namespace {

struct QueueEntry {
    core::Seconds minutes;
    double km;
    core::NodeId node;
};

struct GreaterByCost {
    bool operator()(const QueueEntry& lhs, const QueueEntry& rhs) const noexcept {
        // the id tie-break makes the traversal order deterministic
        if (lhs.minutes != rhs.minutes) {
            return lhs.minutes > rhs.minutes;
        }
        if (lhs.km != rhs.km) {
            return lhs.km > rhs.km;
        }
        return lhs.node > rhs.node;
    }
};

using Cost = std::pair<core::Seconds, double>;
using ParentMap = std::unordered_map<core::NodeId, std::pair<core::NodeId, core::EdgeId>>;

bool cost_less(const Cost& lhs, const Cost& rhs) noexcept {
    if (lhs.first != rhs.first) {
        return lhs.first < rhs.first;
    }
    return lhs.second < rhs.second;
}

} // namespace

std::optional<LegPath> RoadRouter::find_path(const core::Graph& graph, core::NodeId from,
                                             core::NodeId to,
                                             std::span<const double> closureMinutes,
                                             double minute) const {
    if (from >= graph.node_count() || to >= graph.node_count()) {
        return std::nullopt;
    }
    if (from == to) {
        return LegPath{};
    }

    // the pair cost mirrors the benchmark router: minutes first, km second
    std::unordered_map<core::NodeId, Cost> best;
    best.emplace(from, Cost{0.0, 0.0});
    ParentMap parent;

    std::priority_queue<QueueEntry, std::vector<QueueEntry>, GreaterByCost> queue;
    queue.push(QueueEntry{0.0, 0.0, from});

    std::unordered_set<core::NodeId> settled;

    while (!queue.empty()) {
        const QueueEntry current = queue.top();
        queue.pop();

        if (current.node == to) {
            LegPath leg;
            leg.minutes = best.at(to).first;
            leg.km = best.at(to).second;
            core::NodeId node = to;
            while (node != from) {
                const auto step = parent.at(node);
                leg.edges.push_back(step.second);
                node = step.first;
            }
            std::reverse(leg.edges.begin(), leg.edges.end());
            return leg;
        }
        if (!settled.insert(current.node).second) {
            continue;
        }

        for (const core::Edge& edge : graph.edges_from(current.node)) {
            if (edge.isBlocked
                || (!closureMinutes.empty() && closureMinutes[edge.id] <= minute + 1e-9)) {
                continue;
            }
            const Cost candidate{current.minutes + graph.edge_weight(edge.id),
                                 current.km + graph.edge_distance(edge.id)};
            const auto known = best.find(edge.to);
            if (known != best.end() && !cost_less(candidate, known->second)) {
                continue;
            }
            best[edge.to] = candidate;
            parent[edge.to] = {current.node, edge.id};
            queue.push(QueueEntry{candidate.first, candidate.second, edge.to});
        }
    }

    return std::nullopt;
}

} // namespace algo