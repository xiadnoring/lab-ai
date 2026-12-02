#include "app/solution_writer.h"

namespace app {

namespace {

void append_stop_json(std::string& out, const CaseData& data, const algo::Stop& stop) {
    if (!out.empty()) {
        out.push_back(',');
    }
    if (stop.isDepot) {
        out += "{\"station_id\":\"depot\"}";
        return;
    }
    if (stop.stationIndex < 0 || stop.stationIndex >= static_cast<int>(data.stations.size())) {
        return;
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
    if (stop.collect > 0) {
        out += ",\"collect\":" + std::to_string(stop.collect);
    }
    out.push_back('}');
}

} // namespace

std::string solution_to_json(const CaseData& data, const algo::Solution& solution) {
    std::string out = "{\"routes\":[";
    bool firstRoute = true;
    for (const algo::Route& route : solution.routes) {
        if (route.stops.empty()) {
            continue;
        }
        if (route.truckIndex < 0 || route.truckIndex >= static_cast<int>(data.trucks.size())) {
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
        for (const algo::Stop& stop : route.stops) {
            append_stop_json(stops, data, stop);
        }
        out += stops;
        out += "]}";
    }
    out += "]}";
    return out;
}

} // namespace app
