#include "sim/simulation.h"

#include <algorithm>
#include <iostream>
#include <optional>

namespace sim {

namespace {

// a stop station maps to node i+1 in the city graph, the depot is node 0
core::NodeId node_of_stop(const algo::Stop& stop) {
    return stop.isDepot ? core::NodeId{0} : static_cast<core::NodeId>(stop.stationIndex + 1);
}

std::vector<core::NodeId> path_between(const algo::IPathFinder& pathFinder,
                                       const core::Graph& graph, core::NodeId from,
                                       core::NodeId to) {
    const auto path = pathFinder.find_path(graph, from, to);
    return path ? path->nodes : std::vector<core::NodeId>{};
}

} // namespace

std::optional<core::EdgeId> SimulationLoop::blockage_maybe() {
    if (rng.next_double() >= config.blockProbabilityPerTick) {
        return std::nullopt;
    }
    if (graph.edge_count() == 0) {
        return std::nullopt;
    }
    const core::EdgeId victim =
        static_cast<core::EdgeId>(rng.next_int(0, static_cast<int>(graph.edge_count()) - 1));
    graph.block_edge(victim);
    return victim;
}

void SimulationLoop::advance_to_next_stop(VanState& van, std::size_t vanIndex,
                                          SimulationStats& stats) {
    // arrival handling: the stop counts as done, the cursor moves on
    if (!van.path.empty()) {
        return;
    }
    if (van.stopCursor < van.stops.size()
        && van.position == node_of_stop(van.stops[van.stopCursor])) {
        ++van.stopCursor;
    }
    if (van.stopCursor >= van.stops.size()) {
        van.done = true;
        return;
    }
    const core::NodeId target = node_of_stop(van.stops[van.stopCursor]);
    van.path = path_between(pathFinder, graph, van.position, target);
    if (van.path.empty()) {
        // the next stop is unreachable: replanning through the rerouter
        ++stats.unreachableEvents;
        handle_blockage_for(van, vanIndex, stats);
    }
}

void SimulationLoop::handle_blockage_for(VanState& van, std::size_t vanIndex,
                                         SimulationStats& stats) {
    ++stats.rerouteEvents;
    van.pathRemainder = 0.0;
    const std::vector<algo::Stop> remaining(van.stops.begin()
                                                + static_cast<long>(van.stopCursor),
                                            van.stops.end());
    const algo::Solution updated = rerouter.handle_blockage(
        plan, 0, static_cast<core::VanId>(vanIndex), remaining, van.position);

    // the rerouter returns a plan, the route of the needed van comes from it
    for (const algo::Route& route : updated.routes) {
        if (route.truckIndex != static_cast<int>(vanIndex)) {
            continue;
        }
        van.stops = route.stops;
        van.stopCursor = 0;
        break;
    }
    if (van.stopCursor >= van.stops.size()) {
        van.done = true;
        return;
    }
    const core::NodeId target = node_of_stop(van.stops[van.stopCursor]);
    van.path = path_between(pathFinder, graph, van.position, target);
    if (van.path.empty()) {
        // no roads at all: the van ends the shift with unfulfilled stops
        van.done = true;
    }
}

bool SimulationLoop::is_stop_node(const VanState& van, core::NodeId node) const {
    return van.stopCursor < van.stops.size() && node == node_of_stop(van.stops[van.stopCursor]);
}

std::size_t SimulationLoop::remaining_stops(const VanState& van) const {
    return van.stops.size() - std::min(van.stopCursor, van.stops.size());
}

void SimulationLoop::print_progress(double clockMinutes, const std::vector<VanState>& vans) const {
    for (std::size_t i = 0; i < vans.size(); ++i) {
        const VanState& van = vans[i];
        if (van.done) {
            continue;
        }
        std::cout << "t=" << clockMinutes << " van=" << i << " node=" << van.position
                  << " remainingStops=" << remaining_stops(van) << "\n";
    }
}


SimulationStats SimulationLoop::run() {
    SimulationStats stats;

    std::vector<VanState> vans;
    vans.reserve(config.vanCount);
    for (std::size_t i = 0; i < config.vanCount; ++i) {
        VanState state;
        state.position = 0;
        state.stopCursor = 0;
        state.pathRemainder = 0.0;
        state.done = true;
        const auto route = std::find_if(plan.routes.begin(), plan.routes.end(),
                                        [i](const algo::Route& candidate) {
                                            return candidate.truckIndex == static_cast<int>(i);
                                        });
        if (route != plan.routes.end() && !route->stops.empty()) {
            state.stops = route->stops;
            state.done = false;
            state.path = path_between(pathFinder, graph, 0, node_of_stop(state.stops.front()));
        }
        vans.push_back(state);
    }

    double clockMinutes = 0.0;
    std::size_t activeVans = vans.size();

    while (activeVans > 0) {
        const auto blockedEdge = blockage_maybe();
        if (blockedEdge) {
            ++stats.blockageEvents;
        }

        for (std::size_t i = 0; i < vans.size(); ++i) {
            VanState& van = vans[i];
            if (van.done) {
                continue;
            }

            double budget = kTickMinutes;
            while (budget > 0.0 && !van.done) {
                if (van.path.empty()) {
                    advance_to_next_stop(van, i, stats);
                    continue;
                }

                const core::NodeId nextNode = van.path.front();
                if (nextNode == van.position) {
                    // self-loop (depot -> depot or a repeated node): no edge exists, the node counts as passed at once
                    van.path.erase(van.path.begin());
                    if (is_stop_node(van, nextNode)) {
                        advance_to_next_stop(van, i, stats);
                    }
                    continue;
                }
                const core::Edge* edge = graph.find_edge(van.position, nextNode);
                const bool edgeBlocked =
                    edge == nullptr || (edge->isBlocked && van.pathRemainder == 0.0);
                if (edgeBlocked) {
                    handle_blockage_for(van, i, stats);
                    continue;
                }

                const double edgeTime = graph.edge_weight(edge->id);
                const double required = edgeTime - van.pathRemainder;
                if (required <= budget) {
                    budget -= required;
                    stats.totalTravelMinutes += required;
                    van.position = nextNode;
                    van.path.erase(van.path.begin());
                    van.pathRemainder = 0.0;
                    if (is_stop_node(van, nextNode)) {
                        advance_to_next_stop(van, i, stats);
                    }
                } else {
                    stats.totalTravelMinutes += budget;
                    van.pathRemainder += budget;
                    budget = 0.0;
                }
            }
        }

        clockMinutes += kTickMinutes;
        if (config.verbose) {
            print_progress(clockMinutes, vans);
        }
        activeVans = static_cast<std::size_t>(std::count_if(
            vans.begin(), vans.end(), [](const VanState& van) { return !van.done; }));
    }

    stats.makespanMinutes = clockMinutes;
    return stats;
}

} // namespace sim
