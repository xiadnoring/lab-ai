#pragma once

#include <cstdint>
#include <vector>

#include "algo/solution.h"
#include "core/types.h"

namespace algo {

struct FitnessResult {
    int unmetTarget = 0;
    int uncollected = 0;
    double distanceKm = 0.0;
    double vehicleMinutes = 0.0;
    // the moment the last van finishes, only the v2 evaluator fills it
    double makespanMinutes = 0.0;
    double score = 0.0;
    double penalties = 0.0;
    double total = 0.0;
};

// operator interfaces follow the isolated interface principle
class IFitness {
public:
    virtual ~IFitness() = default;

    virtual FitnessResult evaluate(const Solution& solution) const = 0;
};

class ICrossover {
public:
    virtual ~ICrossover() = default;

    virtual Solution crossover(const Solution& first, const Solution& second,
                               core::Rng& rng) const = 0;
};

class IMutation {
public:
    virtual ~IMutation() = default;

    virtual void mutate(Solution& solution, core::Rng& rng) const = 0;
};

class ISelection {
public:
    virtual ~ISelection() = default;

    virtual const Solution& select(const std::vector<Solution>& population,
                                   const std::vector<double>& fitnessScores,
                                   core::Rng& rng) const = 0;
};

} // namespace algo
