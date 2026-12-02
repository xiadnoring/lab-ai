#include "algo/initial_planner.h"

#include <algorithm>
#include <cmath>
#include <optional>

namespace algo {

namespace {

constexpr double kEps = 1e-9;

double euclidean_km(double x1, double y1, double x2, double y2) {
    const double dx = x1 - x2;
    const double dy = y1 - y2;
    return std::sqrt(dx * dx + dy * dy);
}

struct TripCandidate {
    double kmPerScooter;
    int sourceIndex;
    int destIndex; // -1 means battery collection
    int count;
    double km;
};

// one greedy step repeats the baseline logic from benchmark.py
std::optional<TripCandidate> best_trip(const CaseView& caseView,
                                       const std::vector<StationView>& stations,
                                       const TruckView& truck, double kmUsed,
                                       double minutesUsed) {
    std::optional<TripCandidate> best;
    const double service = caseView.serviceMinutesPerScooter;

    for (int source = 0; source < static_cast<int>(stations.size()); ++source) {
        const StationView& src = stations[source];
        const int surplus = src.available - src.target;
        const double depotToSource =
            euclidean_km(caseView.depotXKm, caseView.depotYKm, src.xKm, src.yKm);

        if (surplus > 0) {
            for (int dest = 0; dest < static_cast<int>(stations.size()); ++dest) {
                if (dest == source) {
                    continue;
                }
                const StationView& dst = stations[dest];
                const int need = dst.target - dst.available;
                if (need <= 0) {
                    continue;
                }

                const double km = depotToSource
                                  + euclidean_km(src.xKm, src.yKm, dst.xKm, dst.yKm)
                                  + euclidean_km(dst.xKm, dst.yKm, caseView.depotXKm,
                                                 caseView.depotYKm);
                const double room =
                    truck.shiftMinutes - minutesUsed - km / caseView.speedKmh * 60.0;
                int count = std::min({surplus, need, truck.capacity});
                if (service > 0.0) {
                    count = std::min(count, static_cast<int>(std::floor(
                                                (room + kEps) / (2.0 * service))));
                }
                if (count > 0 && room >= -kEps && kmUsed + km <= truck.maxDistanceKm + kEps) {
                    const TripCandidate candidate{
                        km / static_cast<double>(count), source, dest, count, km};
                    if (!best || candidate.kmPerScooter < best->kmPerScooter) {
                        best = candidate;
                    }
                }
            }
        }

        // collection of discharged scooters as a separate trip
        int count = std::min(src.collectionRequired, truck.capacity);
        const double km = 2.0 * depotToSource;
        const double room = truck.shiftMinutes - minutesUsed - km / caseView.speedKmh * 60.0;
        if (service > 0.0) {
            count = std::min(count, static_cast<int>(std::floor((room + kEps) / (2.0 * service))));
        }
        if (count > 0 && room >= -kEps && kmUsed + km <= truck.maxDistanceKm + kEps) {
            const TripCandidate candidate{km / static_cast<double>(count), source, -1, count, km};
            if (!best || candidate.kmPerScooter < best->kmPerScooter) {
                best = candidate;
            }
        }
    }
    return best;
}

} // namespace

Solution InitialPlanner::build() const {
    std::vector<StationView> stations = caseView.stations;
    Solution solution;

    for (std::size_t truckIndex = 0; truckIndex < caseView.trucks.size(); ++truckIndex) {
        const TruckView& truck = caseView.trucks[truckIndex];
        Route route;
        route.truckIndex = static_cast<int>(truckIndex);

        double kmUsed = 0.0;
        double minutesUsed = 0.0;

        while (true) {
            const auto candidate = best_trip(caseView, stations, truck, kmUsed, minutesUsed);
            if (!candidate) {
                break;
            }

            const double service = caseView.serviceMinutesPerScooter;

            if (candidate->destIndex >= 0) {
                Stop pickupStop;
                pickupStop.isDepot = false;
                pickupStop.stationIndex = candidate->sourceIndex;
                pickupStop.pickup = candidate->count;
                route.stops.push_back(pickupStop);

                Stop dropStop;
                dropStop.isDepot = false;
                dropStop.stationIndex = candidate->destIndex;
                dropStop.drop = candidate->count;
                route.stops.push_back(dropStop);

                stations[candidate->sourceIndex].available -= candidate->count;
                stations[candidate->destIndex].available += candidate->count;
            } else {
                Stop collectStop;
                collectStop.isDepot = false;
                collectStop.stationIndex = candidate->sourceIndex;
                collectStop.collect = candidate->count;
                route.stops.push_back(collectStop);

                stations[candidate->sourceIndex].lowBattery -= candidate->count;
                stations[candidate->sourceIndex].collectionRequired -= candidate->count;
            }

            Stop depotStop;
            depotStop.isDepot = true;
            route.stops.push_back(depotStop);

            kmUsed += candidate->km;
            minutesUsed += candidate->km / caseView.speedKmh * 60.0
                           + 2.0 * static_cast<double>(candidate->count) * service;
        }

        if (!route.stops.empty()) {
            solution.routes.push_back(std::move(route));
        }
    }
    return solution;
}

} // namespace algo
