#pragma once

#include <cstdint>
#include <optional>

#include "core/graph.h"
#include "core/types.h"

namespace sim {

// blockages are generated deterministically from the seed through the shared rng
class BlockageSimulator {
public:
    BlockageSimulator(double blockProbability, core::Rng& rngRef) noexcept
        : probability(blockProbability), rng(rngRef) {}

    // returns the blocked edge id or nothing when the tick passes clean
    std::optional<core::EdgeId> maybe_block(core::Graph& graph);

private:
    double probability;
    core::Rng& rng;
};

} // namespace sim
