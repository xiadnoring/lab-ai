#include "app/case_io.h"

#include <cmath>
#include <fstream>
#include <iterator>

#include "app/json.h"

namespace app {

std::optional<std::string> read_file(const std::string& path) {
    std::ifstream stream(path, std::ios::binary);
    if (!stream) {
        return std::nullopt;
    }
    std::string content((std::istreambuf_iterator<char>(stream)), std::istreambuf_iterator<char>());
    return content;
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

std::optional<StationData> parse_station(const JsonValue& value, bool& ok) {
    if (value.type != JsonValue::Type::object) {
        ok = false;
        return std::nullopt;
    }
    StationData station;
    station.id = string_field(value, "id", ok);
    station.kind = value.find("kind") != nullptr ? value.find("kind")->as_string_or("") : "";
    const JsonValue* point = value.find("x_km");
    if (point == nullptr) {
        ok = false;
        return std::nullopt;
    }
    station.xKm = number_field(value, "x_km", ok);
    station.yKm = number_field(value, "y_km", ok);
    station.available = int_field(value, "available", ok);
    station.lowBattery = int_field(value, "low_battery", ok);
    station.target = int_field(value, "target", ok);
    station.collectionRequired = int_field(value, "collection_required", ok);
    if (!ok) {
        return std::nullopt;
    }
    return station;
}

std::optional<TruckData> parse_truck(const JsonValue& value, bool& ok) {
    if (value.type != JsonValue::Type::object) {
        ok = false;
        return std::nullopt;
    }
    TruckData truck;
    truck.id = string_field(value, "id", ok);
    truck.capacity = int_field(value, "capacity", ok);
    truck.maxDistanceKm = number_field(value, "max_distance_km", ok);
    truck.shiftMinutes = number_field(value, "shift_minutes", ok);
    if (!ok) {
        return std::nullopt;
    }
    return truck;
}

} // namespace

std::optional<CaseData> parse_case(const std::string& text) {
    const auto root = json_parse(text);
    if (!root || root->type != JsonValue::Type::object) {
        return std::nullopt;
    }

    bool ok = true;
    CaseData data;
    data.id = string_field(*root, "id", ok);
    data.difficulty = string_field(*root, "difficulty", ok);
    data.period = string_field(*root, "period", ok);
    data.seed = static_cast<std::uint32_t>(int_field(*root, "seed", ok));
    data.speedKmh = number_field(*root, "speed_kmh", ok);
    data.serviceMinutesPerScooter = number_field(*root, "service_minutes_per_scooter", ok);

    const JsonValue* weights = root->find("weights");
    if (weights == nullptr || weights->type != JsonValue::Type::object) {
        return std::nullopt;
    }
    data.weightUnmetTarget = number_field(*weights, "unmet_target", ok);
    data.weightUncollected = number_field(*weights, "uncollected", ok);
    data.weightDistanceKm = number_field(*weights, "distance_km", ok);

    const JsonValue* depot = root->find("depot");
    if (depot == nullptr || depot->type != JsonValue::Type::object) {
        return std::nullopt;
    }
    data.depotXKm = number_field(*depot, "x_km", ok);
    data.depotYKm = number_field(*depot, "y_km", ok);

    const JsonValue* stations = root->find("stations");
    if (stations == nullptr || stations->type != JsonValue::Type::array) {
        return std::nullopt;
    }
    data.stations.reserve(stations->array.size());
    for (const JsonValue& stationValue : stations->array) {
        auto station = parse_station(stationValue, ok);
        if (!station) {
            return std::nullopt;
        }
        data.stations.push_back(std::move(*station));
    }

    const JsonValue* trucks = root->find("trucks");
    if (trucks == nullptr || trucks->type != JsonValue::Type::array) {
        return std::nullopt;
    }
    data.trucks.reserve(trucks->array.size());
    for (const JsonValue& truckValue : trucks->array) {
        auto truck = parse_truck(truckValue, ok);
        if (!truck) {
            return std::nullopt;
        }
        data.trucks.push_back(std::move(*truck));
    }

    if (!ok || data.speedKmh <= 0.0 || data.stations.empty() || data.trucks.empty()) {
        return std::nullopt;
    }
    return data;
}

} // namespace app
