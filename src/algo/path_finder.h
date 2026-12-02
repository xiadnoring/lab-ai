#pragma once

#include <optional>
#include <vector>

#include "core/graph.h"
#include "core/types.h"

namespace algo {

struct Path {
    std::vector<core::NodeId> nodes;
    core::Seconds totalTime;
};

// path search contract: any implementation is interchangeable
class IPathFinder {
public:
    virtual ~IPathFinder() = default;

    virtual std::optional<Path> find_path(const core::Graph& graph, core::NodeId from,
                                          core::NodeId to) const = 0;
};

} // namespace algo
