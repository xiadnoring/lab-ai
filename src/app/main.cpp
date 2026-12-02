#include <algorithm>
#include <chrono>
#include <fstream>
#include <iostream>
#include <string>

#include "algo/evaluator.h"
#include "algo/evolution.h"
#include "algo/fitness.h"
#include "algo/initial_planner.h"
#include "algo/operators.h"
#include "algo/pso.h"
#include "algo/solution.h"
#include "app/case_io.h"
#include "app/case_io_v2.h"
#include "app/graph_builder.h"
#include "app/solution_writer.h"
#include "app/v2_runner.h"
#include "core/types.h"
#include "sim/rerouter.h"
#include "sim/simulation.h"

#include "algo/astar.h"

namespace {

algo::CaseView make_case_view(const app::CaseData& data) {
    algo::CaseView view;
    view.depotXKm = data.depotXKm;
    view.depotYKm = data.depotYKm;
    view.speedKmh = data.speedKmh;
    view.serviceMinutesPerScooter = data.serviceMinutesPerScooter;
    view.weightUnmetTarget = data.weightUnmetTarget;
    view.weightUncollected = data.weightUncollected;
    view.weightDistanceKm = data.weightDistanceKm;
    view.stations.reserve(data.stations.size());
    for (const app::StationData& station : data.stations) {
        view.stations.push_back(algo::StationView{station.xKm, station.yKm, station.available,
                                                  station.lowBattery, station.target,
                                                  station.collectionRequired});
    }
    view.trucks.reserve(data.trucks.size());
    for (const app::TruckData& truck : data.trucks) {
        view.trucks.push_back(
            algo::TruckView{truck.capacity, truck.maxDistanceKm, truck.shiftMinutes});
    }
    return view;
}

} // namespace

int main(int argc, char* argv[]) {
    if (argc < 2) {
        std::cout << "usage: rebalancer --case <path.json> [--time-limit-ms <ms>] "
                     "[--optimizer <ea|pso>] | --help\n";
        return 1;
    }

    const std::string flag = argv[1];
    if (flag == "--help" || flag == "-h") {
        std::cout << "smart scooter rebalancing prototype\n";
        std::cout << "  --case <path.json>              solve a single benchmark case\n";
        std::cout << "  --time-limit-ms <ms>            optimizer time budget, default 5000\n";
        std::cout << "  --optimizer <ea|pso>            optimizer choice, default ea\n";
        std::cout << "  --stop-plan                    v2 export without fixed road paths\n";
        return 0;
    }

    if (flag == "--case" && argc >= 3) {
        long long timeLimitMs = 5000;
        std::string optimizerName = "ea";
        bool simulate = false;
        bool stopPlan = false;
        double blockProb = 0.01;
        std::string outPath;
        for (int i = 3; i < argc;) {
            const std::string key = argv[i];
            if (key == "--simulate") {
                simulate = true;
                ++i;
            } else if (key == "--stop-plan") {
                stopPlan = true;
                ++i;
            } else if (key == "--time-limit-ms" && i + 1 < argc) {
                timeLimitMs = std::stoll(argv[i + 1]);
                i += 2;
            } else if (key == "--optimizer" && i + 1 < argc) {
                optimizerName = argv[i + 1];
                i += 2;
            } else if (key == "--block-prob" && i + 1 < argc) {
                blockProb = std::stod(argv[i + 1]);
                i += 2;
            } else if (key == "--out" && i + 1 < argc) {
                outPath = argv[i + 1];
                i += 2;
            } else {
                ++i;
            }
        }

        const auto content = app::read_file(argv[2]);
        if (!content) {
            std::cerr << "cannot read case file: " << argv[2] << "\n";
            return 1;
        }

        // a version 2 case runs through the road graph pipeline
        if (app::sniff_case_version(*content) == 2) {
            app::V2RunOptions v2Options;
            v2Options.timeLimitMs = timeLimitMs;
            v2Options.optimizerName = optimizerName;
            v2Options.outputPath = outPath;
            v2Options.stopPlan = stopPlan;
            return app::run_v2_case(argv[2], v2Options);
        }

        const auto data = app::parse_case(*content);
        if (!data) {
            std::cerr << "invalid case file: " << argv[2] << "\n";
            return 1;
        }

        const algo::CaseView view = make_case_view(*data);
        app::CityGraph city = app::build_city_graph(view);
        std::cout << "case " << data->id << ": " << data->stations.size() << " stations, "
                  << data->trucks.size() << " trucks, " << city.graph.edge_count()
                  << " directed edges\n";

        const algo::ReplayEvaluator evaluator(view);
        const algo::InitialPlanner planner(view);
        const algo::Solution initial = planner.build();
        const algo::FitnessResult initialResult = evaluator.evaluate(initial);
        std::cout << "initial: score " << initialResult.score << ", unmet "
                  << initialResult.unmetTarget << ", uncollected " << initialResult.uncollected
                  << ", km " << initialResult.distanceKm << ", penalties "
                  << initialResult.penalties << "\n";

        core::Rng rng(data->seed == 0 ? 42u : data->seed);
        const algo::SimpleMutation mutation(static_cast<int>(view.stations.size()),
                                            view.trucks.empty() ? 0
                                                                : view.trucks.front().capacity);
        const algo::TournamentSelection selection;
        const algo::OnePointCrossover crossover;

        algo::EvolutionParams eaParams;
        eaParams.populationSize = 100;
        eaParams.generations = 300;
        eaParams.timeLimit = std::chrono::milliseconds(timeLimitMs);
        eaParams.seed = data->seed == 0 ? 42u : data->seed;

        algo::PsoParams psoParams;
        psoParams.timeLimit = std::chrono::milliseconds(timeLimitMs);
        psoParams.seed = data->seed == 0 ? 42u : data->seed;

        const algo::EvolutionOptimizer eaOptimizer(evaluator, crossover, mutation, selection, rng,
                                                   eaParams);
        const algo::ParticleSwarmOptimizer psoOptimizer(evaluator, mutation, rng, psoParams);

        const algo::IRouteOptimizer& optimizer =
            optimizerName == "pso"
                ? static_cast<const algo::IRouteOptimizer&>(psoOptimizer)
                : static_cast<const algo::IRouteOptimizer&>(eaOptimizer);
        const algo::Solution evolved = optimizer.optimize(initial);
        const algo::FitnessResult evolvedResult = evaluator.evaluate(evolved);
        std::cout << "evolved: score " << evolvedResult.score << ", unmet "
                  << evolvedResult.unmetTarget << ", uncollected " << evolvedResult.uncollected
                  << ", km " << evolvedResult.distanceKm << ", penalties "
                  << evolvedResult.penalties << "\n";

        const bool evolvedFeasible = evolvedResult.penalties == 0.0;
        const bool initialFeasible = initialResult.penalties == 0.0;
        const bool useEvolved = evolvedFeasible
                                && (!initialFeasible
                                    || evolvedResult.score < initialResult.score);
        const algo::Solution& bestSolution = useEvolved ? evolved : initial;
        const algo::FitnessResult& bestResult = useEvolved ? evolvedResult : initialResult;
        std::cout << "best score: " << bestResult.score << " ("
                  << (useEvolved ? "evolved" : "initial") << ")\n";

        if (!outPath.empty()) {
            std::ofstream out(outPath);
            out << app::solution_to_json(*data, bestSolution) << "\n";
            std::cout << "solution written to " << outPath << "\n";
        }

        if (simulate) {
            // tick simulation of the best plan: road blockages + recompute via A*
            const algo::ZeroHeuristic heuristic;
            const algo::AStar astar(heuristic);
            const sim::Rerouter rerouter(astar, nullptr);
            sim::SimulationConfig simConfig;
            simConfig.vanCount = view.trucks.size();
            simConfig.blockProbabilityPerTick = blockProb;
            core::Rng simRng(data->seed == 0 ? 42u : data->seed);
            sim::SimulationLoop simLoop(view, city.graph, astar, bestSolution, rerouter, simRng,
                                        simConfig);
            const sim::SimulationStats simStats = simLoop.run();
            std::cout << "simulation: makespan " << simStats.makespanMinutes
                      << " min, travel " << simStats.totalTravelMinutes
                      << " min, blockages " << simStats.blockageEvents << ", reroutes "
                      << simStats.rerouteEvents << ", unreachable " << simStats.unreachableEvents
                      << "\n";
        }
        return 0;
    }

    std::cerr << "unknown flag: " << flag << "\n";
    return 1;
}
