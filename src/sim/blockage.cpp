#include "sim/blockage.h"

namespace sim {

std::optional<core::EdgeId> BlockageSimulator::maybe_block(core::Graph& graph) {
    if (rng.next_double() >= probability) {
        return std::nullopt;
    }
    if (graph.edge_count() == 0) {
        return std::nullopt;
    }
    const core::EdgeId victim =
        static_cast<core::EdgeId>(rng.next_int(0, static_cast<int>(graph.edge_count()) - 1));
    graph.block_edge(victim);
    return victim;
}

} // namespace sim
