#include "sim/rerouter.h"

namespace sim {

algo::Solution Rerouter::handle_blockage(const algo::Solution& currentPlan, core::EdgeId,
                                         core::VanId currentVanId,
                                         const std::vector<algo::Stop>& remainingTasks,
                                         core::NodeId currentPosition) const {
    // with a small remainder the global plan stays untouched
    if (remainingTasks.size() < kTasksToKeep || optimizer == nullptr) {
        return patch_first_task(currentPlan, currentVanId, currentPosition, remainingTasks);
    }
    return optimizer->optimize(currentPlan);
}

algo::Solution Rerouter::patch_first_task(const algo::Solution& currentPlan,
                                          core::VanId currentVanId,
                                          core::NodeId currentPosition,
                                          const std::vector<algo::Stop>& remainingTasks) const {
    algo::Solution patched = currentPlan;
    for (algo::Route& route : patched.routes) {
        if (route.truckIndex != static_cast<int>(currentVanId)) {
            continue;
        }
        (void)currentPosition;
        (void)remainingTasks;
    }
    return patched;
}

} // namespace sim
