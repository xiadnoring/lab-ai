#include "app/graph_builder.h"

#include <cmath>

namespace app {

CityGraph build_city_graph(const algo::CaseView& caseView) {
    CityGraph city;
    city.points.emplace_back(caseView.depotXKm, caseView.depotYKm);
    for (const algo::StationView& station : caseView.stations) {
        city.points.emplace_back(station.xKm, station.yKm);
    }

    const std::size_t nodeCount = city.points.size();
    for (std::size_t i = 0; i < nodeCount; ++i) {
        city.graph.add_node();
    }

    for (std::size_t from = 0; from < nodeCount; ++from) {
        for (std::size_t to = 0; to < nodeCount; ++to) {
            if (from == to) {
                continue;
            }
            const double dx = city.points[from].first - city.points[to].first;
            const double dy = city.points[from].second - city.points[to].second;
            const double km = std::sqrt(dx * dx + dy * dy);
            // the edge weight is in minutes from the start: km / speed * 60
            city.graph.add_edge(static_cast<core::NodeId>(from), static_cast<core::NodeId>(to),
                                km / caseView.speedKmh * 60.0);
        }
    }
    return city;
}

core::Graph build_road_graph(const CaseDataV2& data) {
    core::Graph graph;
    for (std::size_t i = 0; i < data.nodes.size(); ++i) {
        graph.add_node();
    }
    // graph edge ids follow the case edge order, id n maps to data.edges[n]
    const int period = period_index(data.period);
    for (const V2EdgeData& edge : data.edges) {
        const auto from = static_cast<core::NodeId>(data.nodeIndex.at(edge.from));
        const auto to = static_cast<core::NodeId>(data.nodeIndex.at(edge.to));
        graph.add_edge(from, to, edge.travelMinutes[period], edge.distanceKm);
    }
    // closures from events are known upfront, a static plan never enters them
    for (const V2EventData& event : data.events) {
        for (const std::string& edgeId : event.edgeIds) {
            graph.block_edge(static_cast<core::EdgeId>(data.edgeIndex.at(edgeId)));
        }
    }
    return graph;
}

} // namespace app
