#pragma once

#include "core/graph.h"
#include "core/types.h"

namespace sim {

enum class Period {
    morning,
    daytime,
    evening,
    night
};

// the factors correspond to the periods from the case set
struct PeriodFactors {
    double morning = 1.5;
    double daytime = 1.0;
    double evening = 1.3;
    double night = 0.8;
};

// traffic changes only edge weights, the topology stays intact
class TrafficSimulator {
public:
    explicit TrafficSimulator(PeriodFactors factorsRef) noexcept : factors(factorsRef) {}

    void apply(core::Graph& graph, Period period) const;

private:
    double factor_for(Period period) const noexcept;

    PeriodFactors factors;
};

} // namespace sim
