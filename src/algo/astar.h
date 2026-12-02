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

// the heuristic must stay admissible, otherwise path optimality is lost
class IHeuristic {
public:
    virtual ~IHeuristic() = default;

    virtual core::Seconds estimate(core::NodeId from, core::NodeId to) const = 0;
};

// a zero heuristic turns a* into dijkstra
class ZeroHeuristic final : public IHeuristic {
public:
    core::Seconds estimate(core::NodeId, core::NodeId) const override { return 0.0; }
};

class AStar final : public IPathFinder {
public:
    explicit AStar(const IHeuristic& heuristicRef) noexcept : heuristic(heuristicRef) {}

    std::optional<Path> find_path(const core::Graph& graph, core::NodeId from,
                                  core::NodeId to) const override;

private:
    const IHeuristic& heuristic;
};

} // namespace algo
