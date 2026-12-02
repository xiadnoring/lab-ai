#pragma once

#include <chrono>
#include <cstddef>
#include <optional>
#include <vector>

#include "algo/evolution.h"
#include "algo/fitness.h"
#include "algo/path_finder.h"
#include "core/graph.h"
#include "core/types.h"

namespace sim {

constexpr std::size_t kTasksToKeep = 3;

// the rerouter reacts to blockages only, planning stays in algo
class IRerouter {
public:
    virtual ~IRerouter() = default;

    virtual algo::Solution handle_blockage(const algo::Solution& currentPlan,
                                           core::EdgeId blockedEdgeId,
                                           core::VanId currentVanId,
                                           const std::vector<algo::Stop>& remainingTasks,
                                           core::NodeId currentPosition) const = 0;
};

class Rerouter final : public IRerouter {
public:
    Rerouter(const algo::IPathFinder& pathFinderRef,
             const algo::IRouteOptimizer* optimizerPtr) noexcept
        : pathFinder(pathFinderRef), optimizer(optimizerPtr) {}

    algo::Solution handle_blockage(const algo::Solution& currentPlan, core::EdgeId blockedEdgeId,
                                   core::VanId currentVanId,
                                   const std::vector<algo::Stop>& remainingTasks,
                                   core::NodeId currentPosition) const override;

private:
    // path recompute to the first remaining task without a new assignment
    algo::Solution patch_first_task(const algo::Solution& currentPlan, core::VanId currentVanId,
                                    core::NodeId currentPosition,
                                    const std::vector<algo::Stop>& remainingTasks) const;

    const algo::IPathFinder& pathFinder;
    [[maybe_unused]] const algo::IRouteOptimizer* optimizer;
};

} // namespace sim
