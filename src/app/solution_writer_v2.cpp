#include "app/solution_writer_v2.h"

namespace app {

namespace {

void append_stop(std::string& out, const CaseDataV2& data, const algo::Stop& stop,
                 const std::vector<core::EdgeId>* edges) {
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
    if (edges) {
        out += ",\"edge_ids\":[";
        bool firstEdge = true;
        for (const core::EdgeId edgeId : *edges) {
            if (!firstEdge) {
                out.push_back(',');
            }
            firstEdge = false;
            out += "\"";
            out += data.edges[edgeId].id;
            out += "\"";
        }
        out += "]";
    }
    out += "}";
}

} // namespace

std::optional<std::string> v2_solution_to_json(const algo::V2Context& context,
                                                const CaseDataV2& data,
                                                const algo::Solution& solution,
                                                bool stopPlan) {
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
        double minute = 0.0;
        for (const algo::Stop& stop : route.stops) {
            if (stop.isDepot || stop.stationIndex < 0
                || stop.stationIndex >= static_cast<int>(data.stations.size())) {
                continue;
            }
            std::vector<core::EdgeId> traversed;
            if (!stopPlan) {
                const auto target = context.stationNodes[stop.stationIndex];
                const auto leg = context.travel(currentNode, target, minute, &traversed);
                minute += leg.minutes;
                if (!leg.reached || minute > context.deadlineMinutes + 1e-9) {
                    return std::nullopt;
                }
                currentNode = target;
            }
            append_stop(stops, data, stop, stopPlan ? nullptr : &traversed);
        }
        out += stops;
        out += "]}";
    }
    out += "]}";
    return out;
}

} // namespace app
