#include "app/benchmark_runner.h"

namespace app {

PathFinderComparison compare_path_finders(const algo::IPathFinder& first,
                                          const algo::IPathFinder& second,
                                          const std::string& firstName,
                                          const std::string& secondName, const core::Graph& graph,
                                          core::NodeId from, core::NodeId to) {
    const PathFinderTiming firstTiming =
        time_path_finder(firstName, first, graph, from, to);
    const PathFinderTiming secondTiming =
        time_path_finder(secondName, second, graph, from, to);

    const bool sameCost = firstTiming.totalTime.has_value() == secondTiming.totalTime.has_value()
                          && (!firstTiming.totalTime
                              || *firstTiming.totalTime == *secondTiming.totalTime);
    return PathFinderComparison{firstTiming, secondTiming, sameCost};
}

} // namespace app
