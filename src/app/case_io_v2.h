#pragma once

#include <cstdint>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

namespace app {

struct V2NodeData {
    std::string id;
    double xKm = 0.0;
    double yKm = 0.0;
};

struct V2EdgeData {
    std::string id;
    std::string from;
    std::string to;
    double distanceKm = 0.0;
    // minutes by period: morning, daytime, evening, night
    double travelMinutes[4] = {0.0, 0.0, 0.0, 0.0};
};

struct V2StationData {
    std::string id;
    std::string nodeId;
    int available = 0;
    int target = 0;
};

struct V2TruckData {
    std::string id;
    std::string startNodeId;
    int capacity = 10;
    int initialLoad = 0;
};

struct V2EventData {
    double atMinute = 0.0;
    std::vector<std::string> edgeIds;
};

// a version 2 case: a weighted road graph instead of euclidean stations
struct CaseDataV2 {
    std::string id;
    std::string difficulty;
    std::string period;
    std::uint32_t seed = 0;
    double deadlineMinutes = 0.0;
    std::vector<V2NodeData> nodes;
    std::vector<V2EdgeData> edges;
    std::vector<V2StationData> stations;
    std::vector<V2TruckData> trucks;
    std::vector<V2EventData> events;
    // name to index lookups filled after a successful parse
    std::unordered_map<std::string, int> nodeIndex;
    std::unordered_map<std::string, int> edgeIndex;
    std::unordered_map<std::string, int> stationIndex;
    std::unordered_map<std::string, int> truckIndex;
};

// period order matches benchmark.py: morning, daytime, evening, night
int period_index(const std::string& period);

// returns 2 when the text is a version 2 case, 1 otherwise
int sniff_case_version(const std::string& text);

// an empty optional means an invalid or incomplete v2 case
std::optional<CaseDataV2> parse_case_v2(const std::string& text);

} // namespace app