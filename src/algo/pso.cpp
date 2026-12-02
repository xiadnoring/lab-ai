#include "algo/pso.h"

#include <algorithm>
#include <optional>

namespace algo {

namespace {

std::optional<Route> route_of(const Solution& solution, std::size_t index) {
    if (index >= solution.routes.size()) {
        return std::nullopt;
    }
    return solution.routes[index];
}

} // namespace

Solution ParticleSwarmOptimizer::optimize(const Solution& initialPlan) const {
    const PsoParams& params = this->params;
    const auto startedAt = std::chrono::steady_clock::now();

    std::vector<Solution> particles;
    std::vector<Solution> personalBest;
    std::vector<double> personalScore;
    particles.reserve(params.particleCount);
    personalBest.reserve(params.particleCount);
    personalScore.reserve(params.particleCount);

    for (std::size_t i = 0; i < params.particleCount; ++i) {
        particles.push_back(initialPlan);
        personalBest.push_back(initialPlan);
        personalScore.push_back(fitness.evaluate(initialPlan).total);
    }

    std::size_t globalIndex = 0;
    for (std::size_t i = 1; i < personalScore.size(); ++i) {
        if (personalScore[i] < personalScore[globalIndex]) {
            globalIndex = i;
        }
    }
    const Solution globalBestCopy = personalBest[globalIndex];
    Solution globalBest = globalBestCopy;
    double globalScore = personalScore[globalIndex];

    int stagnation = 0;
    for (std::size_t iteration = 0; iteration < params.iterations; ++iteration) {
        if (std::chrono::steady_clock::now() - startedAt > params.timeLimit) {
            break;
        }

        for (std::size_t i = 0; i < particles.size(); ++i) {
            particles[i] = move_particle(particles[i], personalBest[i], globalBest, rng);
            const double score = fitness.evaluate(particles[i]).total;

            if (score < personalScore[i]) {
                // the personal best of a particle updates only on improvement
                personalScore[i] = score;
                personalBest[i] = particles[i];
            }
            if (score < globalScore) {
                globalScore = score;
                globalBest = particles[i];
                stagnation = 0;
            }
        }

        if (++stagnation >= kPsoStagnationLimit) {
            break;
        }
    }

    return globalBest;
}

Solution ParticleSwarmOptimizer::move_particle(const Solution& particle,
                                               const Solution& personalBest,
                                               const Solution& globalBest,
                                               core::Rng& rng) const {
    Solution moved = particle;
    const std::size_t routeCount = std::max({particle.routes.size(), personalBest.routes.size(),
                                             globalBest.routes.size()});

    for (std::size_t i = 0; i < routeCount; ++i) {
        const double roll = rng.next_double();
        if (roll < params.cognitiveWeight) {
            const auto bestRoute = route_of(personalBest, i);
            if (bestRoute && !bestRoute->stops.empty()) {
                if (i < moved.routes.size()) {
                    moved.routes[i] = *bestRoute;
                } else {
                    moved.routes.push_back(*bestRoute);
                }
            }
        } else if (roll < params.cognitiveWeight + params.socialWeight) {
            const auto bestRoute = route_of(globalBest, i);
            if (bestRoute && !bestRoute->stops.empty()) {
                if (i < moved.routes.size()) {
                    moved.routes[i] = *bestRoute;
                } else {
                    moved.routes.push_back(*bestRoute);
                }
            }
        } else {
            // inertia: the particle drifts through a random mutation for diversity
            mutation.mutate(moved, rng);
        }
    }
    return moved;
}

} // namespace algo
