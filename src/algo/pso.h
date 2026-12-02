#pragma once

#include <chrono>
#include <cstdint>
#include <vector>

#include "algo/evolution.h"
#include "algo/fitness.h"
#include "algo/operators.h"
#include "algo/solution.h"
#include "core/types.h"

namespace algo {

constexpr int kPsoStagnationLimit = 50;

struct PsoParams {
    std::size_t particleCount = 30;
    std::size_t iterations = 300;
    double inertiaWeight = 0.6;
    double cognitiveWeight = 0.4;
    double socialWeight = 0.4;
    std::chrono::milliseconds timeLimit{30000};
    std::uint32_t seed = 42;
};

// discrete pso: a particle is a solution, velocity is a probabilistic pull towards the best ones
class ParticleSwarmOptimizer final : public IRouteOptimizer {
public:
    ParticleSwarmOptimizer(const IFitness& fitnessRef, const IMutation& mutationRef,
                           core::Rng& rngRef, PsoParams paramsRef) noexcept
        : fitness(fitnessRef), mutation(mutationRef), rng(rngRef), params(paramsRef) {}

    Solution optimize(const Solution& initialPlan) const override;

private:
    // particle step: inertia with mutation or a route copy from the personal or global best
    Solution move_particle(const Solution& particle, const Solution& personalBest,
                           const Solution& globalBest, core::Rng& rng) const;

    const IFitness& fitness;
    const IMutation& mutation;
    core::Rng& rng;
    PsoParams params;
};

} // namespace algo
