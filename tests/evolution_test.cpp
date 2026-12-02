#include "test_util.h"

#include "algo/evolution.h"
#include "algo/fitness.h"
#include "algo/operators.h"
#include "algo/solution.h"
#include "core/types.h"

namespace {

void solution_structures_hold_stops() {
    algo::Solution solution;
    algo::Route route;
    route.truckIndex = 0;
    route.stops.push_back(algo::Stop{false, 0, 2, 0, 0});
    solution.routes.push_back(route);

    check(solution.routes.size() == 1, "solution holds one route", __FILE__, __LINE__);
    check(solution.routes.front().stops.size() == 1, "route holds one stop", __FILE__, __LINE__);
}

void params_have_sane_defaults() {
    const algo::EvolutionParams params;
    check(params.populationSize == 200, "population default", __FILE__, __LINE__);
    check(params.generations == 500, "generations default", __FILE__, __LINE__);
    check(params.seed == 42, "seed default", __FILE__, __LINE__);
}

void rng_is_deterministic_by_seed() {
    core::Rng first(42);
    core::Rng second(42);
    bool identical = true;
    for (int i = 0; i < 100; ++i) {
        identical = identical && first.next_int(0, 1000) == second.next_int(0, 1000);
    }
    check(identical, "same seed gives same sequence", __FILE__, __LINE__);
}

} // namespace

bool run_evolution_tests() {
    solution_structures_hold_stops();
    params_have_sane_defaults();
    rng_is_deterministic_by_seed();
    return test_failures() == 0;
}
