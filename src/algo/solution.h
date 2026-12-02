#pragma once

#include <cstdint>
#include <vector>

namespace algo {

// station indexing is flat: 0..N-1, the depot is encoded with a separate flag
struct Stop {
    bool isDepot = true;
    int stationIndex = -1;
    int pickup = 0;
    int drop = 0;
    int collect = 0;
};

struct Route {
    int truckIndex = -1;
    std::vector<Stop> stops;
};

struct Solution {
    std::vector<Route> routes;
};

// a case slice with only what the optimizer and the evaluator need
struct StationView {
    double xKm = 0.0;
    double yKm = 0.0;
    int available = 0;
    int lowBattery = 0;
    int target = 0;
    int collectionRequired = 0;
};

struct TruckView {
    int capacity = 0;
    double maxDistanceKm = 0.0;
    double shiftMinutes = 0.0;
};

struct CaseView {
    double depotXKm = 0.0;
    double depotYKm = 0.0;
    double speedKmh = 0.0;
    double serviceMinutesPerScooter = 0.0;
    double weightUnmetTarget = 0.0;
    double weightUncollected = 0.0;
    double weightDistanceKm = 0.0;
    std::vector<StationView> stations;
    std::vector<TruckView> trucks;
};

} // namespace algo
