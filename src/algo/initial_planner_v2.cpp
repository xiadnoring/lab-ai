#include "algo/initial_planner_v2.h"

#include <algorithm>
#include <numeric>
#include <optional>

namespace algo {

namespace {

// one greedy candidate: a van carries count scooters from a source to a deficit
struct TripCandidate {
    double finish;
    double kmPerScooter;
    int vanIndex;
    std::size_t source;
    int count;
};

bool candidate_less(const TripCandidate& lhs, const TripCandidate& rhs) noexcept {
    if (lhs.finish != rhs.finish) {
        return lhs.finish < rhs.finish;
    }
    if (lhs.kmPerScooter != rhs.kmPerScooter) {
        return lhs.kmPerScooter < rhs.kmPerScooter;
    }
    if (lhs.vanIndex != rhs.vanIndex) {
        return lhs.vanIndex < rhs.vanIndex;
    }
    return lhs.source < rhs.source;
}

} // namespace

Solution V2InitialPlanner::build() const {
    const std::size_t stationCount = caseView.stations.size();
    const std::size_t vanCount = caseView.trucks.size();

    std::vector<int> balance(stationCount, 0);
    for (std::size_t i = 0; i < stationCount; ++i) {
        balance[i] = caseView.stations[i].available - caseView.stations[i].target;
    }

    // deficit stations go first, the order repeats the baseline greedy
    std::vector<std::size_t> order(stationCount);
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(),
                     [&balance](std::size_t lhs, std::size_t rhs) {
                         if (balance[lhs] != balance[rhs]) {
                             return balance[lhs] < balance[rhs];
                         }
                         return lhs < rhs;
                     });

    std::vector<double> finish(vanCount, 0.0);
    std::vector<core::NodeId> positions = context.truckStartNodes;
    std::vector<Route> routes(vanCount);
    for (std::size_t i = 0; i < vanCount; ++i) {
        routes[i].truckIndex = static_cast<int>(i);
    }

    for (std::size_t dest : order) {
        if (balance[dest] >= 0) {
            // sorted ascending, the rest are not deficits
            break;
        }
        const core::NodeId destNode = context.stationNodes[dest];
        while (balance[dest] < 0) {
            std::optional<TripCandidate> best;
            for (std::size_t source = 0; source < stationCount; ++source) {
                if (balance[source] <= 0) {
                    continue;
                }
                const core::NodeId sourceNode = context.stationNodes[source];
                for (std::size_t vanIndex = 0; vanIndex < vanCount; ++vanIndex) {
                    const auto approach =
                        context.travel(positions[vanIndex], sourceNode, finish[vanIndex]);
                    if (!approach.reached) {
                        continue;
                    }
                    const double pickupMinute = finish[vanIndex] + approach.minutes;
                    const auto out = context.travel(sourceNode, destNode, pickupMinute);
                    if (!out.reached || pickupMinute + out.minutes > context.deadlineMinutes + 1e-9) {
                        continue;
                    }
                    const int count = std::min({balance[source], -balance[dest],
                                                caseView.trucks[vanIndex].capacity});
                    if (count <= 0) {
                        continue;
                    }
                    const TripCandidate candidate{
                        pickupMinute + out.minutes,
                        (approach.km + out.km) / static_cast<double>(count),
                        static_cast<int>(vanIndex), source, count};
                    if (!best || candidate_less(candidate, *best)) {
                        best = candidate;
                    }
                }
            }
            if (!best) {
                break;
            }

            Stop pickupStop;
            pickupStop.isDepot = false;
            pickupStop.stationIndex = static_cast<int>(best->source);
            pickupStop.pickup = best->count;
            routes[best->vanIndex].stops.push_back(pickupStop);

            Stop dropStop;
            dropStop.isDepot = false;
            dropStop.stationIndex = static_cast<int>(dest);
            dropStop.drop = best->count;
            routes[best->vanIndex].stops.push_back(dropStop);

            balance[best->source] -= best->count;
            balance[dest] += best->count;
            finish[best->vanIndex] = best->finish;
            positions[best->vanIndex] = destNode;
        }
    }

    Solution solution;
    for (Route& route : routes) {
        if (!route.stops.empty()) {
            solution.routes.push_back(std::move(route));
        }
    }
    return solution;
}

} // namespace algo