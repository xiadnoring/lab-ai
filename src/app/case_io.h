#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

namespace app {

struct StationData {
    std::string id;
    std::string kind;
    double xKm = 0.0;
    double yKm = 0.0;
    int available = 0;
    int lowBattery = 0;
    int target = 0;
    int collectionRequired = 0;
};

struct TruckData {
    std::string id;
    int capacity = 0;
    double maxDistanceKm = 0.0;
    double shiftMinutes = 0.0;
};

struct CaseData {
    std::string id;
    std::string difficulty;
    std::string period;
    std::uint32_t seed = 0;
    double speedKmh = 0.0;
    double serviceMinutesPerScooter = 0.0;
    double weightUnmetTarget = 0.0;
    double weightUncollected = 0.0;
    double weightDistanceKm = 0.0;
    double depotXKm = 0.0;
    double depotYKm = 0.0;
    std::vector<StationData> stations;
    std::vector<TruckData> trucks;
};

// reads the case file as a whole, parsing stays separate from io
std::optional<std::string> read_file(const std::string& path);

// an empty optional means an invalid or incomplete case
std::optional<CaseData> parse_case(const std::string& text);

} // namespace app
