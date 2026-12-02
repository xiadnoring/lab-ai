#include "test_util.h"

#include <limits>
#include <string>

#include "algo/evaluator_v2.h"
#include "algo/initial_planner_v2.h"
#include "algo/road_router.h"
#include "algo/solution.h"
#include "algo/v2_context.h"
#include "app/case_io_v2.h"
#include "app/graph_builder.h"
#include "app/solution_writer_v2.h"

namespace {

// a tiny v2 case: three nodes on a line plus a slow direct shortcut
const std::string& tiny_v2_case_json() {
    static const std::string json = R"({
  "version": 2,
  "id": "tiny_v2",
  "difficulty": "easy",
  "period": "daytime",
  "day_type": "weekday",
  "deadline_minutes": 420,
  "distance_model": "weighted_graph",
  "nodes": [
    {"id": "n0", "x_km": 0.0, "y_km": 0.0},
    {"id": "n1", "x_km": 1.0, "y_km": 0.0},
    {"id": "n2", "x_km": 2.0, "y_km": 0.0}
  ],
  "edges": [
    {"id": "e01", "from": "n0", "to": "n1", "distance_km": 1.0,
     "travel_minutes": {"morning": 6.0, "daytime": 6.0, "evening": 6.0, "night": 6.0}},
    {"id": "e10", "from": "n1", "to": "n0", "distance_km": 1.0,
     "travel_minutes": {"morning": 6.0, "daytime": 6.0, "evening": 6.0, "night": 6.0}},
    {"id": "e12", "from": "n1", "to": "n2", "distance_km": 1.0,
     "travel_minutes": {"morning": 6.0, "daytime": 6.0, "evening": 6.0, "night": 6.0}},
    {"id": "e21", "from": "n2", "to": "n1", "distance_km": 1.0,
     "travel_minutes": {"morning": 6.0, "daytime": 6.0, "evening": 6.0, "night": 6.0}},
    {"id": "e02", "from": "n0", "to": "n2", "distance_km": 3.0,
     "travel_minutes": {"morning": 12.0, "daytime": 12.0, "evening": 12.0, "night": 12.0}},
    {"id": "e20", "from": "n2", "to": "n0", "distance_km": 3.0,
     "travel_minutes": {"morning": 12.0, "daytime": 12.0, "evening": 12.0, "night": 12.0}}
  ],
  "stations": [
    {"id": "s0", "node_id": "n0", "available": 10, "target": 4},
    {"id": "s1", "node_id": "n1", "available": 0, "target": 6},
    {"id": "s2", "node_id": "n2", "available": 2, "target": 2}
  ],
  "trucks": [
    {"id": "v0", "start_node_id": "n0", "capacity": 10, "initial_load": 0},
    {"id": "v1", "start_node_id": "n2", "capacity": 10, "initial_load": 0}
  ],
  "events": [],
  "seed": 42
})";
    return json;
}

algo::CaseView make_v2_view(const app::CaseDataV2& data) {
    algo::CaseView view;
    view.speedKmh = 1.0;
    view.weightUnmetTarget = 100.0;
    view.weightUncollected = 0.0;
    view.weightDistanceKm = 1.0;
    for (const app::V2StationData& station : data.stations) {
        const app::V2NodeData& node = data.nodes[data.nodeIndex.at(station.nodeId)];
        view.stations.push_back({node.xKm, node.yKm, station.available, 0, station.target, 0});
    }
    for (const app::V2TruckData& truck : data.trucks) {
        view.trucks.push_back({truck.capacity, 1e18, 1e18});
    }
    return view;
}

algo::V2Context make_v2_context(const app::CaseDataV2& data) {
    algo::V2Context context;
    context.graph = app::build_road_graph(data);
    for (const app::V2StationData& station : data.stations) {
        context.stationNodes.push_back(
            static_cast<core::NodeId>(data.nodeIndex.at(station.nodeId)));
    }
    for (const app::V2TruckData& truck : data.trucks) {
        context.truckStartNodes.push_back(
            static_cast<core::NodeId>(data.nodeIndex.at(truck.startNodeId)));
    }
    context.deadlineMinutes = data.deadlineMinutes;
    context.fill_leg_cache();
    return context;
}

void parser_reads_v2_case() {
    const auto data = app::parse_case_v2(tiny_v2_case_json());
    check(data.has_value(), "tiny v2 case parses", __FILE__, __LINE__);
    if (data) {
        check(data->nodes.size() == 3, "three nodes parsed", __FILE__, __LINE__);
        check(data->edges.size() == 6, "six edges parsed", __FILE__, __LINE__);
        check(data->stations.size() == 3, "three stations parsed", __FILE__, __LINE__);
        check(data->trucks.size() == 2, "two trucks parsed", __FILE__, __LINE__);
        check(data->deadlineMinutes == 420.0, "deadline parsed", __FILE__, __LINE__);
        check(app::period_index("daytime") == 1, "daytime index", __FILE__, __LINE__);
        check(app::sniff_case_version(tiny_v2_case_json()) == 2, "version sniffing",
              __FILE__, __LINE__);
        check(app::sniff_case_version(tiny_case_json()) == 1, "v1 stays v1",
              __FILE__, __LINE__);
    }
}

void router_prefers_fast_then_short() {
    const auto data = app::parse_case_v2(tiny_v2_case_json());
    if (!data) {
        check(false, "tiny v2 case parses", __FILE__, __LINE__);
        return;
    }
    const algo::V2Context context = make_v2_context(*data);
    const algo::RoadRouter router;
    const auto leg = router.find_path(context.graph, 0, 2);
    check(leg.has_value(), "n0 to n2 has a path", __FILE__, __LINE__);
    if (leg) {
        // both options take 12 minutes, the shorter km wins
        check_close(leg->minutes, 12.0, 1e-9, "n0 to n2 minutes", __FILE__, __LINE__);
        check_close(leg->km, 2.0, 1e-9, "n0 to n2 km", __FILE__, __LINE__);
        check(leg->edges.size() == 2, "n0 to n2 edge count", __FILE__, __LINE__);
    }
}

void closure_at_junction_preserves_remaining_stops() {
    algo::V2Context context;
    for (int i = 0; i < 5; ++i) {
        context.graph.add_node();
    }
    context.graph.add_edge(0, 1, 2.0, 1.0);
    context.graph.add_edge(1, 2, 1.0, 1.0);
    context.graph.add_edge(1, 3, 2.0, 2.0);
    context.graph.add_edge(3, 2, 2.0, 2.0);
    context.graph.add_edge(2, 4, 1.0, 1.0);
    const double never = std::numeric_limits<double>::infinity();
    context.closureMinutes = {never, 2.0, never, never, never};
    context.stationNodes = {0, 2, 4};
    context.truckStartNodes = {0};
    context.deadlineMinutes = 20.0;
    context.fill_leg_cache();

    algo::CaseView view;
    view.stations = {{0, 0, 6, 0, 0, 0}, {0, 0, 0, 0, 3, 0}, {0, 0, 0, 0, 3, 0}};
    view.trucks = {{10, 1e18, 1e18}};
    algo::Solution solution;
    algo::Route route;
    route.truckIndex = 0;
    for (int station = 0; station < 3; ++station) {
        algo::Stop stop;
        stop.isDepot = false;
        stop.stationIndex = station;
        stop.pickup = station == 0 ? 6 : 0;
        stop.drop = station == 0 ? 0 : 3;
        route.stops.push_back(stop);
    }
    solution.routes.push_back(route);
    const algo::V2ReplayEvaluator evaluator(context, view);
    const auto detour = evaluator.evaluate(solution);
    check(detour.unmetTarget == 0 && detour.penalties == 0.0,
          "both drops complete after the closure", __FILE__, __LINE__);
    check_close(detour.distanceKm, 6.0, 1e-9, "only legal detour edges are used",
                __FILE__, __LINE__);
    check_close(detour.makespanMinutes, 7.0, 1e-9, "reroute starts at junction",
                __FILE__, __LINE__);
    app::CaseDataV2 data;
    for (const auto* id : {"e01", "e12", "e13", "e32", "e24"}) {
        data.edges.emplace_back().id = id;
    }
    for (const auto* id : {"s0", "s1", "s2"}) {
        data.stations.emplace_back().id = id;
    }
    data.trucks.emplace_back().id = "v0";
    const auto paths = app::v2_solution_to_json(context, data, solution);
    check(paths && paths->find("\"edge_ids\":[\"e01\",\"e13\",\"e32\"]") != std::string::npos,
          "explicit export records the roads selected by the C++ detour", __FILE__, __LINE__);
    check(paths && paths->find("\"edge_ids\":[\"e24\"]") != std::string::npos,
          "explicit export includes the next delivery", __FILE__, __LINE__);
    const auto stops = app::v2_solution_to_json(context, data, solution, true);
    check(stops && stops->find("edge_ids") == std::string::npos,
          "stop-plan export delegates every leg to the reader", __FILE__, __LINE__);

    context.closureMinutes[1] = 2.5;
    const auto inFlight = evaluator.evaluate(solution);
    check(inFlight.unmetTarget == 0 && inFlight.penalties == 0.0,
          "van finishes an edge entered before closure", __FILE__, __LINE__);
    check_close(inFlight.makespanMinutes, 4.0, 1e-9, "in-flight timing",
                __FILE__, __LINE__);

    context.closureMinutes[1] = 2.0;
    context.closureMinutes[2] = 1.0;
    const auto stranded = evaluator.evaluate(solution);
    check(stranded.unmetTarget == 6 && stranded.penalties > 0.0,
          "disconnected stops stay unserved", __FILE__, __LINE__);
    check_close(stranded.distanceKm, 1.0, 1e-9, "no travel past disconnected junction",
                __FILE__, __LINE__);
    check(!app::v2_solution_to_json(context, data, solution),
          "an unreachable stop cannot produce an explicit leg", __FILE__, __LINE__);
}

void evaluator_replays_benchmark_semantics() {
    const auto data = app::parse_case_v2(tiny_v2_case_json());
    if (!data) {
        check(false, "tiny v2 case parses", __FILE__, __LINE__);
        return;
    }
    const algo::CaseView view = make_v2_view(*data);
    const algo::V2Context context = make_v2_context(*data);
    const algo::V2ReplayEvaluator evaluator(context, view);

    // no actions: only s1 misses six scooters
    const algo::FitnessResult noop = evaluator.evaluate(algo::Solution{});
    check(noop.unmetTarget == 6, "noop unmet is six", __FILE__, __LINE__);
    check_close(noop.score, 600.0, 1e-9, "noop score is 600", __FILE__, __LINE__);
    check(noop.penalties == 0.0, "noop has no penalties", __FILE__, __LINE__);

    // one van moves six scooters from s0 to s1
    algo::Solution solution;
    algo::Route route;
    route.truckIndex = 0;
    algo::Stop pickup;
    pickup.isDepot = false;
    pickup.stationIndex = 0;
    pickup.pickup = 6;
    route.stops.push_back(pickup);
    algo::Stop drop;
    drop.isDepot = false;
    drop.stationIndex = 1;
    drop.drop = 6;
    route.stops.push_back(drop);
    solution.routes.push_back(route);

    const algo::FitnessResult result = evaluator.evaluate(solution);
    check(result.unmetTarget == 0, "delivery covers targets", __FILE__, __LINE__);
    check(result.penalties == 0.0, "delivery is feasible", __FILE__, __LINE__);
    check_close(result.distanceKm, 1.0, 1e-9, "delivery km", __FILE__, __LINE__);
    check_close(result.makespanMinutes, 6.0, 1e-9, "delivery makespan", __FILE__, __LINE__);
}

void evaluator_penalises_capacity_and_deadline() {
    const auto data = app::parse_case_v2(tiny_v2_case_json());
    if (!data) {
        check(false, "tiny v2 case parses", __FILE__, __LINE__);
        return;
    }
    const algo::CaseView view = make_v2_view(*data);
    const algo::V2Context context = make_v2_context(*data);
    const algo::V2ReplayEvaluator evaluator(context, view);

    // ten scooters on board plus five more at one stop breaks the capacity
    algo::Solution solution;
    algo::Route route;
    route.truckIndex = 0;
    algo::Stop first;
    first.isDepot = false;
    first.stationIndex = 0;
    first.pickup = 10;
    route.stops.push_back(first);
    algo::Stop second;
    second.isDepot = false;
    second.stationIndex = 1;
    second.drop = 2;
    route.stops.push_back(second);
    algo::Stop third;
    third.isDepot = false;
    third.stationIndex = 1;
    third.pickup = 5;
    route.stops.push_back(third);
    solution.routes.push_back(route);
    check(evaluator.evaluate(solution).penalties > 0.0, "capacity excess is penalised",
          __FILE__, __LINE__);

    // a deadline of five minutes rejects the six minute leg
    algo::V2Context tightContext = make_v2_context(*data);
    tightContext.deadlineMinutes = 5.0;
    const algo::V2ReplayEvaluator tightEvaluator(tightContext, view);
    algo::Solution late;
    algo::Route lateRoute;
    lateRoute.truckIndex = 0;
    algo::Stop visit;
    visit.isDepot = false;
    visit.stationIndex = 1;
    lateRoute.stops.push_back(visit);
    late.routes.push_back(lateRoute);
    check(tightEvaluator.evaluate(late).penalties > 0.0, "deadline miss is penalised",
          __FILE__, __LINE__);
}

void evaluator_drops_before_pickup() {
    const auto data = app::parse_case_v2(tiny_v2_case_json());
    if (!data) {
        check(false, "tiny v2 case parses", __FILE__, __LINE__);
        return;
    }
    const algo::CaseView view = make_v2_view(*data);
    const algo::V2Context context = make_v2_context(*data);
    const algo::V2ReplayEvaluator evaluator(context, view);

    // s2 holds two scooters: drop three first, then pick four, drop makes it possible
    algo::Solution solution;
    algo::Route route;
    route.truckIndex = 0;
    algo::Stop pickupSource;
    pickupSource.isDepot = false;
    pickupSource.stationIndex = 0;
    pickupSource.pickup = 3;
    route.stops.push_back(pickupSource);
    algo::Stop combined;
    combined.isDepot = false;
    combined.stationIndex = 2;
    combined.drop = 3;
    combined.pickup = 4;
    route.stops.push_back(combined);
    // the leftover load returns to s0 so the van ends empty
    algo::Stop unload;
    unload.isDepot = false;
    unload.stationIndex = 0;
    unload.drop = 4;
    route.stops.push_back(unload);
    solution.routes.push_back(route);

    const algo::FitnessResult result = evaluator.evaluate(solution);
    check(result.penalties == 0.0, "drop before pickup is legal", __FILE__, __LINE__);
    // s1 misses six and s2 finishes with 2 + 3 - 4 = 1, one below the target of two
    check(result.unmetTarget == 7, "drop before pickup stock", __FILE__, __LINE__);
}

void planner_builds_complete_plan() {
    const auto data = app::parse_case_v2(tiny_v2_case_json());
    if (!data) {
        check(false, "tiny v2 case parses", __FILE__, __LINE__);
        return;
    }
    const algo::CaseView view = make_v2_view(*data);
    const algo::V2Context context = make_v2_context(*data);
    const algo::V2InitialPlanner planner(context, view);
    const algo::Solution solution = planner.build();
    const algo::V2ReplayEvaluator evaluator(context, view);
    const algo::FitnessResult result = evaluator.evaluate(solution);
    check(result.unmetTarget == 0, "planner covers v2 targets", __FILE__, __LINE__);
    check(result.penalties == 0.0, "planner v2 plan is feasible", __FILE__, __LINE__);
}

void writer_emits_edge_ids() {
    const auto data = app::parse_case_v2(tiny_v2_case_json());
    if (!data) {
        check(false, "tiny v2 case parses", __FILE__, __LINE__);
        return;
    }
    const algo::CaseView view = make_v2_view(*data);
    const algo::V2Context context = make_v2_context(*data);
    const algo::V2InitialPlanner planner(context, view);
    const algo::Solution solution = planner.build();
    const std::string json = app::v2_solution_to_json(context, *data, solution).value_or("");
    check(json.find("\"routes\"") != std::string::npos, "writer has routes", __FILE__, __LINE__);
    check(json.find("\"truck_id\":\"v0\"") != std::string::npos, "writer has truck id",
          __FILE__, __LINE__);
    check(json.find("\"edge_ids\":[\"e01\"]") != std::string::npos, "writer has explicit edge",
          __FILE__, __LINE__);
}

} // namespace

bool run_v2_tests() {
    parser_reads_v2_case();
    router_prefers_fast_then_short();
    closure_at_junction_preserves_remaining_stops();
    evaluator_replays_benchmark_semantics();
    evaluator_penalises_capacity_and_deadline();
    evaluator_drops_before_pickup();
    planner_builds_complete_plan();
    writer_emits_edge_ids();
    return test_failures() == 0;
}
