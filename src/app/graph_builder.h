#pragma once

#include <utility>
#include <vector>

#include "algo/solution.h"
#include "app/case_io_v2.h"
#include "core/graph.h"

namespace app {

struct CityGraph {
    core::Graph graph;
    // node 0 is always the depot, node i+1 corresponds to station i
    std::vector<std::pair<double, double>> points;
};

// a complete graph of pairwise distances: a* on it gives exact euclidean times
CityGraph build_city_graph(const algo::CaseView& caseView);

// the directed road graph of a v2 case, closures from events arrive pre-blocked
core::Graph build_road_graph(const CaseDataV2& data);

} // namespace app
