#include "algo/heuristic.h"

#include <cmath>

namespace algo {

core::Seconds EuclideanHeuristic::estimate(core::NodeId from, core::NodeId to) const {
    if (from >= points.size() || to >= points.size()) {
        return 0.0;
    }
    const double dx = points[from].first - points[to].first;
    const double dy = points[from].second - points[to].second;
    const double km = std::sqrt(dx * dx + dy * dy);
    return km / speed * 60.0;
}

} // namespace algo
