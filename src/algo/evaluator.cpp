#include "algo/evaluator.h"

#include <algorithm>
#include <cmath>
#include <numeric>

namespace algo {

namespace {

constexpr double kDistanceToleranceKm = 1e-9;
constexpr double kViolationWeight = 1000.0;

// a quadratic penalty punishes a van overload harder
double quadratic_penalty(double excess) {
    return excess > 0.0 ? excess * excess : 0.0;
}

double euclidean_km(double x1, double y1, double x2, double y2) {
    const double dx = x1 - x2;
    const double dy = y1 - y2;
    return std::sqrt(dx * dx + dy * dy);
}

} // namespace

FitnessResult ReplayEvaluator::evaluate(const Solution& solution) const {
    // copies of station states repeat the evaluate semantics from benchmark.py
    std::vector<StationView> stations = caseView.stations;

    const int initialReady = static_cast<int>(std::accumulate(
        stations.begin(), stations.end(), 0,
        [](int sum, const StationView& s) { return sum + s.available; }));
    const int initialLow = static_cast<int>(std::accumulate(
        stations.begin(), stations.end(), 0,
        [](int sum, const StationView& s) { return sum + s.lowBattery; }));

    std::vector<int> collected(stations.size(), 0);
    std::vector<bool> truckUsed(caseView.trucks.size(), false);

    int depotReady = 0;
    int depotLow = 0;
    double totalDistanceKm = 0.0;
    double vehicleMinutes = 0.0;
    double penalties = 0.0;

    for (const Route& route : solution.routes) {
        if (route.truckIndex < 0 || route.truckIndex >= static_cast<int>(caseView.trucks.size())) {
            penalties += kViolationWeight;
            continue;
        }
        if (truckUsed[route.truckIndex]) {
            penalties += kViolationWeight;
            continue;
        }
        truckUsed[route.truckIndex] = true;

        const TruckView& truck = caseView.trucks[route.truckIndex];
        int ready = 0;
        int low = 0;
        int handled = 0;
        double km = 0.0;
        double positionX = caseView.depotXKm;
        double positionY = caseView.depotYKm;

        for (const Stop& stop : route.stops) {
            if (stop.isDepot) {
                km += euclidean_km(positionX, positionY, caseView.depotXKm, caseView.depotYKm);
                positionX = caseView.depotXKm;
                positionY = caseView.depotYKm;
                depotReady += ready;
                depotLow += low;
                handled += ready + low;
                ready = 0;
                low = 0;
                continue;
            }
            if (stop.stationIndex < 0 || stop.stationIndex >= static_cast<int>(stations.size())) {
                penalties += kViolationWeight;
                continue;
            }

            StationView& station = stations[stop.stationIndex];
            km += euclidean_km(positionX, positionY, station.xKm, station.yKm);
            positionX = station.xKm;
            positionY = station.yKm;

            // drop first, then pickup of charged scooters, then collection of discharged ones
            if (stop.drop > ready) {
                penalties +=
                    kViolationWeight * quadratic_penalty(static_cast<double>(stop.drop - ready));
            } else {
                ready -= stop.drop;
                station.available += stop.drop;
            }

            if (stop.pickup > station.available) {
                penalties += kViolationWeight
                             * quadratic_penalty(static_cast<double>(stop.pickup
                                                                    - station.available));
            } else {
                ready += stop.pickup;
                station.available -= stop.pickup;
            }

            if (stop.collect > station.lowBattery) {
                penalties += kViolationWeight
                             * quadratic_penalty(static_cast<double>(stop.collect
                                                                    - station.lowBattery));
            } else {
                low += stop.collect;
                station.lowBattery -= stop.collect;
                collected[stop.stationIndex] += stop.collect;
            }

            handled += stop.pickup + stop.drop + stop.collect;

            if (ready + low > truck.capacity) {
                penalties += kViolationWeight
                             * quadratic_penalty(static_cast<double>(ready + low - truck.capacity));
            }
        }

        // the return to the depot and unloading of the remainder are mandatory
        km += euclidean_km(positionX, positionY, caseView.depotXKm, caseView.depotYKm);
        depotReady += ready;
        depotLow += low;
        handled += ready + low;

        const double minutes = km / caseView.speedKmh * 60.0
                               + static_cast<double>(handled) * caseView.serviceMinutesPerScooter;

        if (km > truck.maxDistanceKm + kDistanceToleranceKm) {
            penalties += kViolationWeight * quadratic_penalty(km - truck.maxDistanceKm);
        }
        if (minutes > truck.shiftMinutes + kDistanceToleranceKm) {
            penalties += kViolationWeight * quadratic_penalty(minutes - truck.shiftMinutes);
        }

        totalDistanceKm += km;
        vehicleMinutes += minutes;
    }

    // scooter preservation: the total imbalance goes into the penalty
    const int finalReady = static_cast<int>(std::accumulate(
        stations.begin(), stations.end(), 0,
        [](int sum, const StationView& s) { return sum + s.available; }));
    const int finalLow = static_cast<int>(std::accumulate(
        stations.begin(), stations.end(), 0,
        [](int sum, const StationView& s) { return sum + s.lowBattery; }));
    penalties += kViolationWeight
                 * static_cast<double>(std::abs(finalReady + depotReady - initialReady)
                                       + std::abs(finalLow + depotLow - initialLow));

    int unmet = 0;
    int uncollected = 0;
    for (std::size_t i = 0; i < stations.size(); ++i) {
        unmet += std::max(0, stations[i].target - stations[i].available);
        uncollected += std::max(0, stations[i].collectionRequired - collected[i]);
    }

    FitnessResult result;
    result.unmetTarget = unmet;
    result.uncollected = uncollected;
    result.distanceKm = totalDistanceKm;
    result.vehicleMinutes = vehicleMinutes;
    result.score = static_cast<double>(unmet) * caseView.weightUnmetTarget
                   + static_cast<double>(uncollected) * caseView.weightUncollected
                   + totalDistanceKm * caseView.weightDistanceKm;
    result.penalties = penalties;
    result.total = result.score + penalties;
    return result;
}

} // namespace algo
