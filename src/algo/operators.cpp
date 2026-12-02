#include "algo/operators.h"

#include <algorithm>

namespace algo {

namespace {

constexpr int kMutationKinds = 4;

bool has_stops(const Solution& solution) {
    for (const Route& route : solution.routes) {
        if (!route.stops.empty()) {
            return true;
        }
    }
    return false;
}

} // namespace

const Solution& TournamentSelection::select(const std::vector<Solution>& population,
                                            const std::vector<double>& fitnessScores,
                                            core::Rng& rng) const {
    std::size_t bestIndex = static_cast<std::size_t>(rng.next_int(
        0, static_cast<int>(population.size()) - 1));
    for (std::size_t i = 1; i < tournamentSize; ++i) {
        const std::size_t candidate = static_cast<std::size_t>(
            rng.next_int(0, static_cast<int>(population.size()) - 1));
        if (fitnessScores[candidate] < fitnessScores[bestIndex]) {
            bestIndex = candidate;
        }
    }
    return population[bestIndex];
}

Solution OnePointCrossover::crossover(const Solution& first, const Solution& second,
                                      core::Rng& rng) const {
    // each van route comes entirely from one of the parents
    const std::size_t routeCount = std::max(first.routes.size(), second.routes.size());
    Solution child;
    child.routes.reserve(routeCount);

    for (std::size_t i = 0; i < routeCount; ++i) {
        const bool takeFirst = rng.next_double() < 0.5;
        const Solution& parent = takeFirst ? first : second;
        if (i < parent.routes.size()) {
            child.routes.push_back(parent.routes[i]);
        }
    }
    return child;
}

void SimpleMutation::mutate(Solution& solution, core::Rng& rng) const {
    if (!has_stops(solution)) {
        return;
    }

    switch (rng.next_int(0, kMutationKinds - 1)) {
    case 0: {
        // swap of two stops inside a random route
        const int routeIndex = rng.next_int(0, static_cast<int>(solution.routes.size()) - 1);
        Route& route = solution.routes[routeIndex];
        if (route.stops.size() >= 2) {
            const int first = rng.next_int(0, static_cast<int>(route.stops.size()) - 1);
            const int second = rng.next_int(0, static_cast<int>(route.stops.size()) - 1);
            std::swap(route.stops[first], route.stops[second]);
        }
        break;
    }
    case 1: {
        // move of a stop to another place, possibly to another route
        const int fromIndex = rng.next_int(0, static_cast<int>(solution.routes.size()) - 1);
        const int toIndex = rng.next_int(0, static_cast<int>(solution.routes.size()) - 1);
        Route& from = solution.routes[fromIndex];
        Route& to = solution.routes[toIndex];
        if (from.stops.empty()) {
            break;
        }
        const int stopIndex = rng.next_int(0, static_cast<int>(from.stops.size()) - 1);
        const Stop moved = from.stops[stopIndex];
        from.stops.erase(from.stops.begin() + stopIndex);
        const int insertAt = to.stops.empty()
                                 ? 0
                                 : rng.next_int(0, static_cast<int>(to.stops.size()));
        to.stops.insert(to.stops.begin() + insertAt, moved);
        break;
    }
    case 2: {
        // adjustment of stop volumes within the capacity
        const int routeIndex = rng.next_int(0, static_cast<int>(solution.routes.size()) - 1);
        Route& route = solution.routes[routeIndex];
        if (route.stops.empty()) {
            break;
        }
        Stop& stop = route.stops[rng.next_int(0, static_cast<int>(route.stops.size()) - 1)];
        if (stop.isDepot) {
            break;
        }
        const int delta = rng.next_int(-3, 3);
        stop.pickup = std::max(0, stop.pickup + delta);
        stop.drop = std::max(0, stop.drop + delta);
        stop.collect = std::max(0, stop.collect + delta);
        break;
    }
    case 3: {
        // corrective stop at a random station
        const int routeIndex = rng.next_int(0, static_cast<int>(solution.routes.size()) - 1);
        Route& route = solution.routes[routeIndex];
        Stop stop;
        stop.isDepot = false;
        stop.stationIndex = rng.next_int(0, stationCount - 1);
        switch (rng.next_int(0, 2)) {
        case 0:
            stop.pickup = rng.next_int(0, maxCapacity);
            break;
        case 1:
            stop.drop = rng.next_int(0, maxCapacity);
            break;
        default:
            stop.collect = rng.next_int(0, maxCapacity);
            break;
        }
        const int insertAt = route.stops.empty()
                                 ? 0
                                 : rng.next_int(0, static_cast<int>(route.stops.size()));
        route.stops.insert(route.stops.begin() + insertAt, stop);
        break;
    }
    default:
        break;
    }
}

} // namespace algo
