#include "app/v2_runner.h"

#include <algorithm>
#include <chrono>
#include <limits>
#include <fstream>
#include <iostream>

#include "algo/evaluator_v2.h"
#include "algo/evolution.h"
#include "algo/initial_planner_v2.h"
#include "algo/operators.h"
#include "algo/pso.h"
#include "algo/solution.h"
#include "algo/v2_context.h"
#include "app/case_io.h"
#include "app/case_io_v2.h"
#include "app/graph_builder.h"
#include "app/solution_writer_v2.h"
#include "core/types.h"

namespace app {

namespace {

// the v2 pipeline needs only the shared fields, euclidean ones stay unused
algo::CaseView make_v2_case_view(const CaseDataV2& data) {
    algo::CaseView view;
    view.speedKmh = 1.0;
    view.serviceMinutesPerScooter = 0.0;
    view.weightUnmetTarget = 100.0;
    view.weightUncollected = 0.0;
    view.weightDistanceKm = 1.0;
    view.stations.reserve(data.stations.size());
    for (const V2StationData& station : data.stations) {
        algo::StationView stationView;
        const V2NodeData& node = data.nodes[data.nodeIndex.at(station.nodeId)];
        stationView.xKm = node.xKm;
        stationView.yKm = node.yKm;
        stationView.available = station.available;
        stationView.lowBattery = 0;
        stationView.target = station.target;
        stationView.collectionRequired = 0;
        view.stations.push_back(stationView);
    }
    view.trucks.reserve(data.trucks.size());
    for (const V2TruckData& truck : data.trucks) {
        algo::TruckView truckView;
        truckView.capacity = truck.capacity;
        truckView.maxDistanceKm = 1e18;
        truckView.shiftMinutes = 1e18;
        view.trucks.push_back(truckView);
    }
    return view;
}

} // namespace

int run_v2_case(const std::string& casePath, const V2RunOptions& options) {
    const auto content = read_file(casePath);
    if (!content) {
        std::cerr << "cannot read case file: " << casePath << "\n";
        return 1;
    }
    const auto data = parse_case_v2(*content);
    if (!data) {
        std::cerr << "invalid v2 case file: " << casePath << "\n";
        return 1;
    }

    algo::V2Context context;
    context.graph = build_road_graph(*data);
    if (!data->events.empty()) {
        context.closureMinutes.assign(data->edges.size(), std::numeric_limits<double>::infinity());
        for (const V2EventData& event : data->events) {
            for (const std::string& edgeId : event.edgeIds) {
                double& minute = context.closureMinutes[data->edgeIndex.at(edgeId)];
                minute = std::min(minute, event.atMinute);
            }
        }
    }
    context.stationNodes.reserve(data->stations.size());
    for (const V2StationData& station : data->stations) {
        context.stationNodes.push_back(
            static_cast<core::NodeId>(data->nodeIndex.at(station.nodeId)));
    }
    context.truckStartNodes.reserve(data->trucks.size());
    for (const V2TruckData& truck : data->trucks) {
        context.truckStartNodes.push_back(
            static_cast<core::NodeId>(data->nodeIndex.at(truck.startNodeId)));
    }
    context.deadlineMinutes = data->deadlineMinutes;
    context.fill_leg_cache();

    const algo::CaseView view = make_v2_case_view(*data);
    std::cout << "case " << data->id << " (v2): " << data->stations.size() << " stations, "
              << data->trucks.size() << " trucks, " << context.graph.node_count()
              << " nodes, " << context.graph.edge_count() << " directed edges ("
              << data->events.size() << " closures), deadline " << data->deadlineMinutes
              << " min\n";

    const algo::V2ReplayEvaluator evaluator(context, view);
    const algo::V2InitialPlanner planner(context, view);
    const algo::Solution initial = planner.build();
    const algo::FitnessResult initialResult = evaluator.evaluate(initial);
    std::cout << "initial: unmet " << initialResult.unmetTarget << ", km "
              << initialResult.distanceKm << ", makespan " << initialResult.makespanMinutes
              << ", penalties " << initialResult.penalties << "\n";

    core::Rng rng(data->seed == 0 ? 42u : data->seed);
    const algo::SimpleMutation mutation(static_cast<int>(view.stations.size()),
                                        view.trucks.empty() ? 0
                                                            : view.trucks.front().capacity);
    const algo::TournamentSelection selection;
    const algo::OnePointCrossover crossover;

    algo::EvolutionParams eaParams;
    eaParams.populationSize = 100;
    eaParams.generations = 300;
    eaParams.timeLimit = std::chrono::milliseconds(options.timeLimitMs);
    eaParams.seed = data->seed == 0 ? 42u : data->seed;

    algo::PsoParams psoParams;
    psoParams.timeLimit = std::chrono::milliseconds(options.timeLimitMs);
    psoParams.seed = data->seed == 0 ? 42u : data->seed;

    const algo::EvolutionOptimizer eaOptimizer(evaluator, crossover, mutation, selection, rng,
                                               eaParams);
    const algo::ParticleSwarmOptimizer psoOptimizer(evaluator, mutation, rng, psoParams);
    const algo::IRouteOptimizer& optimizer =
        options.optimizerName == "pso"
            ? static_cast<const algo::IRouteOptimizer&>(psoOptimizer)
            : static_cast<const algo::IRouteOptimizer&>(eaOptimizer);

    const algo::Solution evolved = optimizer.optimize(initial);
    const algo::FitnessResult evolvedResult = evaluator.evaluate(evolved);
    std::cout << "evolved: unmet " << evolvedResult.unmetTarget << ", km "
              << evolvedResult.distanceKm << ", makespan " << evolvedResult.makespanMinutes
              << ", penalties " << evolvedResult.penalties << "\n";

    const bool evolvedFeasible = evolvedResult.penalties == 0.0;
    const bool initialFeasible = initialResult.penalties == 0.0;
    const bool useEvolved = evolvedFeasible
                            && (!initialFeasible
                                || evolvedResult.score < initialResult.score);
    const algo::Solution& bestSolution = useEvolved ? evolved : initial;
    const algo::FitnessResult& bestResult = useEvolved ? evolvedResult : initialResult;
    std::cout << "best (" << (useEvolved ? "evolved" : "initial") << "): unmet "
              << bestResult.unmetTarget << ", km " << bestResult.distanceKm
              << ", makespan " << bestResult.makespanMinutes << ", vehicle minutes "
              << bestResult.vehicleMinutes << ", penalties " << bestResult.penalties << "\n";

    if (!options.outputPath.empty()) {
        const auto json = v2_solution_to_json(context, *data, bestSolution, options.stopPlan);
        if (!json) {
            std::cerr << "cannot export explicit paths: a stop cannot be reached before the deadline\n";
            return 1;
        }
        std::ofstream out(options.outputPath);
        out << *json << "\n";
        out.close();
        if (!out) {
            std::cerr << "cannot write solution to " << options.outputPath << "\n";
            return 1;
        }
        std::cout << "solution written to " << options.outputPath << "\n";
    }
    return 0;
}

} // namespace app
