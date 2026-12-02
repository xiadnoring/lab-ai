#pragma once

#include <chrono>
#include <cstdint>
#include <vector>

#include "algo/fitness.h"

namespace algo {

constexpr std::size_t kStagnationGenerations = 50;

struct EvolutionParams {
    std::size_t populationSize = 200;
    std::size_t generations = 500;
    double crossoverRate = 0.85;
    double mutationRate = 0.15;
    std::size_t tournamentSize = 3;
    std::size_t elitismCount = 5;
    std::chrono::milliseconds timeLimit{30000};
    std::uint32_t seed = 42;
};

class IRouteOptimizer {
public:
    virtual ~IRouteOptimizer() = default;

    // optimizer parameters are fixed in the constructor, the interface works with the plan only
    virtual Solution optimize(const Solution& initialPlan) const = 0;
};

// evolutionary optimizer: selection, crossover, mutation, elitism
class EvolutionOptimizer final : public IRouteOptimizer {
public:
    EvolutionOptimizer(const IFitness& fitnessRef, const ICrossover& crossoverRef,
                       const IMutation& mutationRef, const ISelection& selectionRef,
                       core::Rng& rngRef, EvolutionParams paramsRef) noexcept
        : fitness(fitnessRef), crossover(crossoverRef), mutation(mutationRef),
          selection(selectionRef), rng(rngRef), params(paramsRef) {}

    Solution optimize(const Solution& initialPlan) const override;

private:
    // starting population: the initial plan plus its mutated variants
    std::vector<Solution> seed_population(const Solution& initialPlan, const EvolutionParams& params) const;

    std::vector<double> score_population(const std::vector<Solution>& population) const;

    static std::vector<Solution> elite_of(const std::vector<Solution>& population,
                                      const std::vector<double>& scores,
                                      const EvolutionParams& params);

    static std::size_t best_index_of(const std::vector<double>& scores);

    static bool timed_out(std::chrono::steady_clock::time_point startedAt,
                          std::chrono::milliseconds timeLimit);

    const IFitness& fitness;
    const ICrossover& crossover;
    const IMutation& mutation;
    const ISelection& selection;
    core::Rng& rng;
    EvolutionParams params;
};

} // namespace algo
