#include "algo/v2_context.h"

#include <algorithm>

namespace algo {

std::uint64_t leg_key(core::NodeId from, core::NodeId to) {
    return (static_cast<std::uint64_t>(from) << 32) | static_cast<std::uint64_t>(to);
}

void V2Context::fill_leg_cache() {
    const core::NodeId count = static_cast<core::NodeId>(graph.node_count());
    legCache.clear();
    legCache.reserve(static_cast<std::size_t>(count) * count);
    for (core::NodeId from = 0; from < count; ++from) {
        for (core::NodeId to = 0; to < count; ++to) {
            legCache.emplace(leg_key(from, to), router.find_path(graph, from, to));
        }
    }
}

const std::optional<LegPath>& V2Context::leg(core::NodeId from, core::NodeId to) const {
    static const std::optional<LegPath> missing;
    const auto it = legCache.find(leg_key(from, to));
    return it != legCache.end() ? it->second : missing;
}

V2Context::Travel V2Context::travel(core::NodeId from, core::NodeId to,
                                   double departureMinute,
                                   std::vector<core::EdgeId>* traversed) const {
    const auto& openLeg = leg(from, to);
    if (!openLeg) {
        return {};
    }
    if (closureMinutes.empty()) {
        if (traversed) {
            *traversed = openLeg->edges;
        }
        return {true, openLeg->minutes, openLeg->km};
    }

    Travel result;
    while (from != to) {
        const double minute = departureMinute + result.minutes;
        const auto& open = leg(from, to);
        const auto closed = [&](core::EdgeId id) {
            return closureMinutes[id] <= minute + 1e-9;
        };
        const bool needsDetour = std::any_of(open->edges.begin(), open->edges.end(), closed);
        const auto detour = needsDetour ? router.find_path(graph, from, to, closureMinutes, minute)
                                       : std::nullopt;
        if (needsDetour && !detour) {
            return result;
        }
        const core::EdgeId next = (needsDetour ? detour : open)->edges.front();
        const auto outgoing = graph.edges_from(from);
        const auto edge = std::find_if(outgoing.begin(), outgoing.end(),
                                       [next](const core::Edge& road) { return road.id == next; });
        // A closure prevents entry. A van already on a road completes that traversal.
        if (traversed) {
            traversed->push_back(next);
        }
        from = edge->to;
        result.minutes += graph.edge_weight(next);
        result.km += graph.edge_distance(next);
    }
    result.reached = true;
    return result;
}

} // namespace algo
