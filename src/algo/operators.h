#pragma once

#include <cstddef>
#include <vector>

#include "algo/fitness.h"
#include "algo/solution.h"
#include "core/types.h"

namespace algo {

// tournament selection of a fixed size
class TournamentSelection final : public ISelection {
public:
    std::size_t tournamentSize = 3;

    const Solution& select(const std::vector<Solution>& population,
                           const std::vector<double>& fitnessScores,
                           core::Rng& rng) const override;
};

// simple crossover: each child route comes from one of the parents
class OnePointCrossover final : public ICrossover {
public:
    Solution crossover(const Solution& first, const Solution& second, core::Rng& rng) const override;
};

// basic heuristic-free mutations: swap, move, volume adjustment, corrective stop
class SimpleMutation final : public IMutation {
public:
    SimpleMutation(int stationCountRef, int maxCapacityRef) noexcept
        : stationCount(stationCountRef), maxCapacity(maxCapacityRef) {}

    void mutate(Solution& solution, core::Rng& rng) const override;

private:
    int stationCount;
    int maxCapacity;
};

} // namespace algo
