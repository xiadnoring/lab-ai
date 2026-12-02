#pragma once

#include <cstdint>
#include <random>

namespace core {

using NodeId = std::uint32_t;
using EdgeId = std::uint32_t;
using ZoneId = std::uint32_t;
using VanId = std::uint32_t;
using Seconds = double;
using Scooters = int;

// a single wrapper over mt19937: determinism is guaranteed by the seed
class Rng {
public:
    explicit Rng(std::uint32_t seed) noexcept : generator(seed) {}

    std::mt19937& engine() noexcept { return generator; }

    int next_int(int lowInclusive, int highInclusive) {
        std::uniform_int_distribution<int> distribution(lowInclusive, highInclusive);
        return distribution(generator);
    }

    double next_double() {
        std::uniform_real_distribution<double> distribution(0.0, 1.0);
        return distribution(generator);
    }

private:
    std::mt19937 generator;
};

} // namespace core
