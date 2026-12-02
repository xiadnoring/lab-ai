#include "app/solution_writer_v2.h"

namespace app {

namespace {

void append_stop(std::string& out, const algo::V2Context& context, const CaseDataV2& data,
                 const algo::Stop& stop, core::NodeId& currentNode) {
    if (!out.empty()) {
        out.push_back(',');
    }
    out += "{\"station_id\":\"";
    out += data.stations[stop.stationIndex].id;
    out += "\"";
    if (stop.pickup > 0) {
        out += ",\"pickup\":" + std::to_string(stop.pickup);
    }
    if (stop.drop > 0) {
        out += ",\"drop\":" + std::to_string(stop.drop);
    }
    // the leg goes out as explicit edge ids, an empty list means the current node
    out += ",\"edge_ids\":[";
    const std::optional<algo::LegPath>& legPath =
        context.leg(currentNode, context.stationNodes[stop.stationIndex]);
    if (legPath.has_value()) {
        bool firstEdge = true;
        for (const core::EdgeId edgeId : legPath->edges) {
            if (!firstEdge) {
                out.push_back(',');
            }
            firstEdge = false;
            out += "\"";
            out += data.edges[edgeId].id;
            out += "\"";
        }
    }
    out += "]}";
    currentNode = context.stationNodes[stop.stationIndex];
}

} // namespace

std::string v2_solution_to_json(const algo::V2Context& context, const CaseDataV2& data,
                                const algo::Solution& solution) {
    std::string out = "{\"routes\":[";
    bool firstRoute = true;
    for (const algo::Route& route : solution.routes) {
        if (route.stops.empty()
            || route.truckIndex < 0
            || route.truckIndex >= static_cast<int>(data.trucks.size())) {
            continue;
        }
        if (!firstRoute) {
            out.push_back(',');
        }
        firstRoute = false;
        out += "{\"truck_id\":\"";
        out += data.trucks[route.truckIndex].id;
        out += "\",\"stops\":[";
        std::string stops;
        core::NodeId currentNode = context.truckStartNodes[route.truckIndex];
        for (const algo::Stop& stop : route.stops) {
            if (stop.isDepot || stop.stationIndex < 0
                || stop.stationIndex >= static_cast<int>(data.stations.size())) {
                continue;
            }
            append_stop(stops, context, data, stop, currentNode);
        }
        out += stops;
        out += "]}";
    }
    out += "]}";
    return out;
}

} // namespace app