#include "sim/traffic.h"

namespace sim {

void TrafficSimulator::apply(core::Graph& graph, Period period) const {
    const double factor = factor_for(period);
    for (core::EdgeId id = 0; id < graph.edge_count(); ++id) {
        graph.set_edge_factor(id, factor);
    }
}

double TrafficSimulator::factor_for(Period period) const noexcept {
    switch (period) {
    case Period::morning:
        return factors.morning;
    case Period::daytime:
        return factors.daytime;
    case Period::evening:
        return factors.evening;
    case Period::night:
        return factors.night;
    }
    return factors.daytime;
}

} // namespace sim
