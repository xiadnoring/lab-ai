#include "app/case_io_v2.h"

#include <cmath>

#include "app/case_io.h"
#include "app/json.h"

namespace app {

int period_index(const std::string& period) {
    if (period == "morning") {
        return 0;
    }
    if (period == "daytime") {
        return 1;
    }
    if (period == "evening") {
        return 2;
    }
    if (period == "night") {
        return 3;
    }
    return -1;
}

int sniff_case_version(const std::string& text) {
    const auto root = json_parse(text);
    if (!root || root->type != JsonValue::Type::object) {
        return 1;
    }
    const JsonValue* version = root->find("version");
    if (version != nullptr && version->type == JsonValue::Type::number
        && std::fabs(version->number - 2.0) < 1e-9) {
        return 2;
    }
    return 1;
}

namespace {

int int_field(const JsonValue& object, const char* key, bool& ok) {
    const JsonValue* field = object.find(key);
    if (field == nullptr || field->type != JsonValue::Type::number) {
        ok = false;
        return 0;
    }
    const double rounded = std::floor(field->number + 0.5);
    if (std::fabs(field->number - rounded) > 1e-9) {
        ok = false;
        return 0;
    }
    return static_cast<int>(rounded);
}

double number_field(const JsonValue& object, const char* key, bool& ok) {
    const JsonValue* field = object.find(key);
    if (field == nullptr || field->type != JsonValue::Type::number) {
        ok = false;
        return 0.0;
    }
    return field->number;
}

std::string string_field(const JsonValue& object, const char* key, bool& ok) {
    const JsonValue* field = object.find(key);
    if (field == nullptr || field->type != JsonValue::Type::string) {
        ok = false;
        return {};
    }
    return field->text;
}

std::vector<std::string> string_list(const JsonValue& value, bool& ok) {
    std::vector<std::string> items;
    if (value.type != JsonValue::Type::array) {
        ok = false;
        return items;
    }
    items.reserve(value.array.size());
    for (const JsonValue& entry : value.array) {
        if (entry.type != JsonValue::Type::string) {
            ok = false;
            return items;
        }
        items.push_back(entry.text);
    }
    return items;
}

bool fill_index(const std::string& id, std::unordered_map<std::string, int>& index) {
    if (id.empty() || index.contains(id)) {
        return false;
    }
    index.emplace(id, static_cast<int>(index.size()));
    return true;
}

std::optional<V2EdgeData> parse_edge(const JsonValue& value, bool& ok) {
    if (value.type != JsonValue::Type::object) {
        ok = false;
        return std::nullopt;
    }
    V2EdgeData edge;
    edge.id = string_field(value, "id", ok);
    edge.from = string_field(value, "from", ok);
    edge.to = string_field(value, "to", ok);
    edge.distanceKm = number_field(value, "distance_km", ok);
    const JsonValue* travel = value.find("travel_minutes");
    if (travel == nullptr || travel->type != JsonValue::Type::object) {
        ok = false;
        return std::nullopt;
    }
    // all four periods must be present, a missing key is a case error
    static const char* kPeriods[4] = {"morning", "daytime", "evening", "night"};
    for (int i = 0; i < 4; ++i) {
        edge.travelMinutes[i] = number_field(*travel, kPeriods[i], ok);
    }
    if (!ok || edge.distanceKm <= 0.0) {
        return std::nullopt;
    }
    for (int i = 0; i < 4; ++i) {
        if (edge.travelMinutes[i] <= 0.0) {
            return std::nullopt;
        }
    }
    return edge;
}

} // namespace

std::optional<CaseDataV2> parse_case_v2(const std::string& text) {
    const auto root = json_parse(text);
    if (!root || root->type != JsonValue::Type::object) {
        return std::nullopt;
    }

    bool ok = true;
    CaseDataV2 data;
    data.id = string_field(*root, "id", ok);
    data.difficulty = string_field(*root, "difficulty", ok);
    data.period = string_field(*root, "period", ok);
    // the seed is optional, control cases ship without one
    const JsonValue* seedField = root->find("seed");
    if (seedField != nullptr && seedField->type == JsonValue::Type::number) {
        const double rounded = std::floor(seedField->number + 0.5);
        if (std::fabs(seedField->number - rounded) > 1e-9) {
            return std::nullopt;
        }
        data.seed = static_cast<std::uint32_t>(rounded);
    }
    data.deadlineMinutes = number_field(*root, "deadline_minutes", ok);
    const int period = period_index(data.period);
    if (!ok || period < 0 || data.deadlineMinutes <= 0.0) {
        return std::nullopt;
    }

    const JsonValue* nodes = root->find("nodes");
    if (nodes == nullptr || nodes->type != JsonValue::Type::array) {
        return std::nullopt;
    }
    data.nodes.reserve(nodes->array.size());
    for (const JsonValue& nodeValue : nodes->array) {
        if (nodeValue.type != JsonValue::Type::object) {
            return std::nullopt;
        }
        V2NodeData node;
        node.id = string_field(nodeValue, "id", ok);
        // coordinates are optional, plain road graphs ship nodes without them
        const JsonValue* x = nodeValue.find("x_km");
        if (x != nullptr && x->type == JsonValue::Type::number) {
            node.xKm = x->number;
        }
        const JsonValue* y = nodeValue.find("y_km");
        if (y != nullptr && y->type == JsonValue::Type::number) {
            node.yKm = y->number;
        }
        if (!ok || !fill_index(node.id, data.nodeIndex)) {
            return std::nullopt;
        }
        data.nodes.push_back(std::move(node));
    }

    const JsonValue* edges = root->find("edges");
    if (edges == nullptr || edges->type != JsonValue::Type::array) {
        return std::nullopt;
    }
    data.edges.reserve(edges->array.size());
    for (const JsonValue& edgeValue : edges->array) {
        auto edge = parse_edge(edgeValue, ok);
        if (!edge || !ok || !fill_index(edge->id, data.edgeIndex)
            || !data.nodeIndex.contains(edge->from) || !data.nodeIndex.contains(edge->to)
            || edge->from == edge->to) {
            return std::nullopt;
        }
        data.edges.push_back(std::move(*edge));
    }

    const JsonValue* stations = root->find("stations");
    if (stations == nullptr || stations->type != JsonValue::Type::array) {
        return std::nullopt;
    }
    data.stations.reserve(stations->array.size());
    for (const JsonValue& stationValue : stations->array) {
        if (stationValue.type != JsonValue::Type::object) {
            return std::nullopt;
        }
        V2StationData station;
        station.id = string_field(stationValue, "id", ok);
        station.nodeId = string_field(stationValue, "node_id", ok);
        station.available = int_field(stationValue, "available", ok);
        station.target = int_field(stationValue, "target", ok);
        if (!ok || !fill_index(station.id, data.stationIndex)
            || !data.nodeIndex.contains(station.nodeId)) {
            return std::nullopt;
        }
        data.stations.push_back(std::move(station));
    }

    const JsonValue* trucks = root->find("trucks");
    if (trucks == nullptr || trucks->type != JsonValue::Type::array || trucks->array.empty()) {
        return std::nullopt;
    }
    data.trucks.reserve(trucks->array.size());
    for (const JsonValue& truckValue : trucks->array) {
        if (truckValue.type != JsonValue::Type::object) {
            return std::nullopt;
        }
        V2TruckData truck;
        truck.id = string_field(truckValue, "id", ok);
        truck.startNodeId = string_field(truckValue, "start_node_id", ok);
        truck.capacity = int_field(truckValue, "capacity", ok);
        truck.initialLoad = int_field(truckValue, "initial_load", ok);
        if (!ok || !fill_index(truck.id, data.truckIndex)
            || !data.nodeIndex.contains(truck.startNodeId) || truck.capacity <= 0
            || truck.initialLoad != 0) {
            return std::nullopt;
        }
        data.trucks.push_back(std::move(truck));
    }

    const JsonValue* events = root->find("events");
    if (events != nullptr && events->type == JsonValue::Type::array) {
        for (const JsonValue& eventValue : events->array) {
            if (eventValue.type != JsonValue::Type::object) {
                return std::nullopt;
            }
            V2EventData event;
            event.atMinute = number_field(eventValue, "at_minute", ok);
            const JsonValue* edgeIds = eventValue.find("edge_ids");
            if (edgeIds == nullptr) {
                return std::nullopt;
            }
            event.edgeIds = string_list(*edgeIds, ok);
            if (!ok || event.atMinute <= 0.0 || event.edgeIds.empty()
                || event.atMinute >= data.deadlineMinutes) {
                return std::nullopt;
            }
            for (const std::string& edgeId : event.edgeIds) {
                if (!data.edgeIndex.contains(edgeId)) {
                    return std::nullopt;
                }
            }
            data.events.push_back(std::move(event));
        }
    }

    if (!ok || data.nodes.empty() || data.edges.empty() || data.stations.empty()
        || data.trucks.size() > 5) {
        return std::nullopt;
    }
    return data;
}

} // namespace app