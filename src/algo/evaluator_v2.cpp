#include "algo/evaluator_v2.h"

#include <algorithm>
#include <cmath>
#include <queue>
#include <vector>

namespace algo {

namespace {

constexpr double kTimeToleranceMinutes = 1e-9;
constexpr double kViolationWeight = 1000.0;

double quadratic_penalty(double excess) {
    return excess > 0.0 ? excess * excess : 0.0;
}

// per van replay state, mirrors the state dict of benchmark.py
struct VanState {
    bool present = false;
    std::size_t stopIndex = 0;
    core::NodeId node = 0;
    int load = 0;
    double minute = 0.0;
    double km = 0.0;
    bool unserved = false;
    std::vector<core::EdgeId> edges;
};

struct HeapEntry {
    double minute;
    int vanIndex;
};

struct GreaterByTime {
    bool operator()(const HeapEntry& lhs, const HeapEntry& rhs) const noexcept {
        // the van index tie-break keeps the same minute order deterministic
        if (lhs.minute != rhs.minute) {
            return lhs.minute > rhs.minute;
        }
        return lhs.vanIndex > rhs.vanIndex;
    }
};

} // namespace

FitnessResult V2ReplayEvaluator::evaluate(const Solution& solution) const {
    const std::size_t stationCount = caseView.stations.size();
    const std::size_t vanCount = caseView.trucks.size();

    std::vector<int> stock(stationCount, 0);
    for (std::size_t i = 0; i < stationCount; ++i) {
        stock[i] = caseView.stations[i].available;
    }

    double penalties = 0.0;

    // the pre pass validates routes and binds them to vans
    std::vector<VanState> vans(vanCount);
    std::vector<const Route*> routeByVan(vanCount, nullptr);
    std::priority_queue<HeapEntry, std::vector<HeapEntry>, GreaterByTime> queue;
    for (const Route& route : solution.routes) {
        if (route.truckIndex < 0 || route.truckIndex >= static_cast<int>(vanCount)) {
            penalties += kViolationWeight;
            continue;
        }
        if (vans[route.truckIndex].present) {
            penalties += kViolationWeight;
            continue;
        }
        vans[route.truckIndex].present = true;
        vans[route.truckIndex].node = context.truckStartNodes[route.truckIndex];
        routeByVan[route.truckIndex] = &route;
        queue.push(HeapEntry{0.0, route.truckIndex});
    }

    // the event driven replay processes vans in time order like benchmark.py
    while (!queue.empty()) {
        const HeapEntry entry = queue.top();
        queue.pop();
        VanState& van = vans[entry.vanIndex];
        van.minute = entry.minute;
        const Route* route = routeByVan[entry.vanIndex];
        const int capacity = caseView.trucks[entry.vanIndex].capacity;

        while (route != nullptr && van.stopIndex < route->stops.size()) {
            const Stop& stop = route->stops[van.stopIndex];
            if (stop.isDepot || stop.stationIndex < 0
                || stop.stationIndex >= static_cast<int>(stationCount)) {
                // v2 has no depot stops, an invalid stop is a plain violation
                penalties += kViolationWeight;
                ++van.stopIndex;
                continue;
            }
            const core::NodeId target = context.stationNodes[stop.stationIndex];
            const std::optional<LegPath>& legPath = context.leg(van.node, target);
            if (!legPath.has_value()) {
                // no available path: the rest of the route stays unserved
                penalties += kViolationWeight
                             * static_cast<double>(route->stops.size() - van.stopIndex);
                van.unserved = true;
                break;
            }
            if (!legPath->edges.empty()) {
                const double arrival = van.minute + legPath->minutes;
                if (arrival > context.deadlineMinutes + kTimeToleranceMinutes) {
                    penalties += kViolationWeight * (arrival - context.deadlineMinutes);
                }
                van.km += legPath->km;
                van.edges.insert(van.edges.end(), legPath->edges.begin(), legPath->edges.end());
                van.node = target;
                van.minute = arrival;
                queue.push(HeapEntry{arrival, entry.vanIndex});
                // the next stop waits for the arrival event
                break;
            }
            // the van is already at the station: drop first, then pickup
            int drop = stop.drop;
            if (drop > van.load) {
                penalties += kViolationWeight
                             * quadratic_penalty(static_cast<double>(drop - van.load));
                drop = van.load;
            }
            van.load -= drop;
            stock[stop.stationIndex] += drop;

            int pickup = stop.pickup;
            const int availableNow = stock[stop.stationIndex];
            if (pickup > availableNow) {
                penalties += kViolationWeight
                             * quadratic_penalty(static_cast<double>(pickup - availableNow));
                pickup = availableNow;
            }
            stock[stop.stationIndex] -= pickup;
            van.load += pickup;
            if (van.load > capacity) {
                penalties += kViolationWeight
                             * quadratic_penalty(static_cast<double>(van.load - capacity));
            }
            // the collect field belongs to v1 and stays ignored in v2
            ++van.stopIndex;
        }
    }

    double makespan = 0.0;
    double vehicleMinutes = 0.0;
    double totalDistanceKm = 0.0;
    int strandedLoad = 0;
    for (const VanState& van : vans) {
        if (!van.present) {
            continue;
        }
        makespan = std::max(makespan, van.minute);
        vehicleMinutes += van.minute;
        totalDistanceKm += van.km;
        strandedLoad += van.load;
    }
    // scooters still on a van mean an incomplete plan
    penalties += kViolationWeight * static_cast<double>(strandedLoad);

    int unmet = 0;
    for (std::size_t i = 0; i < stationCount; ++i) {
        unmet += std::max(0, caseView.stations[i].target - stock[i]);
    }

    FitnessResult result;
    result.unmetTarget = unmet;
    result.uncollected = 0;
    result.distanceKm = totalDistanceKm;
    result.vehicleMinutes = vehicleMinutes;
    result.makespanMinutes = makespan;
    result.score = static_cast<double>(unmet) * caseView.weightUnmetTarget
                   + totalDistanceKm * caseView.weightDistanceKm
                   + makespan * context.makespanWeight;
    result.penalties = penalties;
    result.total = result.score + penalties;
    return result;
}

} // namespace algo