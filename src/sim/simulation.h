#pragma once

#include <cstddef>
#include <vector>

#include "algo/path_finder.h"
#include "algo/solution.h"
#include "core/graph.h"
#include "core/types.h"
#include "sim/rerouter.h"

namespace sim {

constexpr double kTickMinutes = 0.5;

struct SimulationConfig {
    std::size_t vanCount = 1;
    double blockProbabilityPerTick = 0.01;
    bool verbose = false;
};

struct SimulationStats {
    double makespanMinutes = 0.0;
    double totalTravelMinutes = 0.0;
    std::size_t blockageEvents = 0;
    std::size_t rerouteEvents = 0;
    std::size_t unreachableEvents = 0;
};

// tick loop: vans follow a* paths, blockage events trigger the rerouter
class SimulationLoop {
public:
    SimulationLoop(const algo::CaseView& caseViewRef, core::Graph& graphRef,
                   const algo::IPathFinder& pathFinderRef, const algo::Solution& planRef,
                   const IRerouter& rerouterRef, core::Rng& rngRef,
                   SimulationConfig configRef) noexcept
        : caseView(caseViewRef)
        , graph(graphRef)
        , pathFinder(pathFinderRef)
        , plan(planRef)
        , rerouter(rerouterRef)
        , rng(rngRef)
        , config(configRef) {}

    SimulationStats run();

private:
    struct VanState {
        std::vector<algo::Stop> stops;
        core::NodeId position;
        std::size_t stopCursor;
        std::vector<core::NodeId> path;
        double pathRemainder;
        bool done;
    };

    std::optional<core::EdgeId> blockage_maybe();

    void advance_to_next_stop(VanState& van, std::size_t vanIndex, SimulationStats& stats);

    void handle_blockage_for(VanState& van, std::size_t vanIndex, SimulationStats& stats);

    bool is_stop_node(const VanState& van, core::NodeId node) const;

    std::size_t remaining_stops(const VanState& van) const;

    void print_progress(double clockMinutes, const std::vector<VanState>& vans) const;

    const algo::CaseView& caseView;
    core::Graph& graph;
    const algo::IPathFinder& pathFinder;
    const algo::Solution& plan;
    const IRerouter& rerouter;
    core::Rng& rng;
    SimulationConfig config;
};

} // namespace sim
