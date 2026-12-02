#include "algo/v2_context.h"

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

} // namespace algo