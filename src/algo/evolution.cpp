#include "algo/evolution.h"

#include <algorithm>
#include <numeric>

namespace algo {

Solution EvolutionOptimizer::optimize(const Solution& initialPlan) const {
    const EvolutionParams& params = this->params;
    const auto startedAt = std::chrono::steady_clock::now();

    std::vector<Solution> population = seed_population(initialPlan, params);
    std::vector<double> scores = score_population(population);

    Solution best = initialPlan;
    double bestScore = fitness.evaluate(best).total;
    std::size_t stagnation = 0;

    for (std::size_t generation = 0; generation < params.generations; ++generation) {
        if (timed_out(startedAt, params.timeLimit)) {
            break;
        }

        std::vector<Solution> nextGeneration = elite_of(population, scores, params);

        while (nextGeneration.size() < params.populationSize) {
            const Solution& firstParent = selection.select(population, scores, rng);
            const Solution& secondParent = selection.select(population, scores, rng);

            Solution child = (rng.next_double() < params.crossoverRate)
                             ? crossover.crossover(firstParent, secondParent, rng)
                             : firstParent;

            if (rng.next_double() < params.mutationRate) {
                mutation.mutate(child, rng);
            }
            nextGeneration.push_back(std::move(child));
        }

        population = std::move(nextGeneration);
        scores = score_population(population);

        const std::size_t bestIndex = best_index_of(scores);
        if (scores[bestIndex] < bestScore) {
            // an improvement resets the stagnation counter
            bestScore = scores[bestIndex];
            best = population[bestIndex];
            stagnation = 0;
        } else if (++stagnation >= kStagnationGenerations) {
            break;
        }
    }

    return best;
}

std::vector<Solution> EvolutionOptimizer::seed_population(const Solution& initialPlan,
                                                      const EvolutionParams& params) const {
    std::vector<Solution> population;
    population.reserve(params.populationSize);
    population.push_back(initialPlan);
    while (population.size() < params.populationSize) {
        Solution candidate = initialPlan;
        mutation.mutate(candidate, rng);
        population.push_back(std::move(candidate));
    }
    return population;
}

std::vector<double> EvolutionOptimizer::score_population(const std::vector<Solution>& population) const {
    std::vector<double> scores;
    scores.reserve(population.size());
    for (const Solution& plan : population) {
        scores.push_back(fitness.evaluate(plan).total);
    }
    return scores;
}

std::vector<Solution> EvolutionOptimizer::elite_of(const std::vector<Solution>& population,
                                               const std::vector<double>& scores,
                                               const EvolutionParams& params) {
    std::vector<std::size_t> order(population.size());
    std::iota(order.begin(), order.end(), std::size_t{0});
    std::stable_sort(order.begin(), order.end(),
                     [&scores](std::size_t lhs, std::size_t rhs) { return scores[lhs] < scores[rhs]; });

    std::vector<Solution> elite;
    elite.reserve(params.elitismCount);
    for (std::size_t i = 0; i < params.elitismCount && i < order.size(); ++i) {
        elite.push_back(population[order[i]]);
    }
    return elite;
}

std::size_t EvolutionOptimizer::best_index_of(const std::vector<double>& scores) {
    return static_cast<std::size_t>(std::min_element(scores.begin(), scores.end()) - scores.begin());
}

bool EvolutionOptimizer::timed_out(std::chrono::steady_clock::time_point startedAt,
                                   std::chrono::milliseconds timeLimit) {
    return std::chrono::steady_clock::now() - startedAt > timeLimit;
}

} // namespace algo
