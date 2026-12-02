#pragma once

#include <cstdint>
#include <optional>
#include <queue>
#include <unordered_map>
#include <unordered_set>
#include <utility>
#include <vector>

#include "algo/path_finder.h"

namespace algo {

// dijkstra serves as a reference for comparison with a* in the benchmark
class Dijkstra final : public IPathFinder {
public:
    std::optional<Path> find_path(const core::Graph& graph, core::NodeId from,
                                  core::NodeId to) const override;
};

} // namespace algo
