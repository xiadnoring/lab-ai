#pragma once

#include <utility>
#include <vector>

#include "algo/astar.h"

namespace algo {

// the euclidean heuristic stays admissible: a straight line is never longer than any graph path
class EuclideanHeuristic final : public IHeuristic {
public:
    EuclideanHeuristic(std::vector<std::pair<double, double>> pointsRef, double speedKmh) noexcept
        : points(std::move(pointsRef)), speed(speedKmh) {}

    core::Seconds estimate(core::NodeId from, core::NodeId to) const override;

private:
    std::vector<std::pair<double, double>> points;
    double speed;
};

} // namespace algo
