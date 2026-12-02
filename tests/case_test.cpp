#include "test_util.h"

#include "algo/evaluator.h"
#include "algo/initial_planner.h"
#include "app/solution_writer.h"

namespace {

void parser_reads_case() {
    const auto data = app::parse_case(tiny_case_json());
    check(data.has_value(), "tiny case parses", __FILE__, __LINE__);
    if (data) {
        check(data->stations.size() == 2, "two stations parsed", __FILE__, __LINE__);
        check(data->trucks.size() == 1, "one truck parsed", __FILE__, __LINE__);
        check(data->trucks[0].capacity == 10, "capacity parsed", __FILE__, __LINE__);
        check(data->weightUnmetTarget == 100.0, "weights parsed", __FILE__, __LINE__);
    }
}

void evaluator_scores_noop() {
    const auto data = app::parse_case(tiny_case_json());
    if (!data) {
        check(false, "tiny case parses", __FILE__, __LINE__);
        return;
    }

    // no actions: unmet 8 (station b only) plus 2 uncollected batteries on b
    const algo::CaseView view = make_case_view(*data);
    const algo::ReplayEvaluator evaluator(view);
    const algo::FitnessResult result = evaluator.evaluate(algo::Solution{});
    check_close(result.unmetTarget * 1.0, 8.0, 1e-9, "noop unmet is eight", __FILE__, __LINE__);
    check_close(result.uncollected * 1.0, 2.0, 1e-9, "noop uncollected is two", __FILE__, __LINE__);
    check_close(result.score, 900.0, 1e-9, "noop score is 900", __FILE__, __LINE__);
    check(result.penalties == 0.0, "noop has no penalties", __FILE__, __LINE__);
}

void planner_delivers_scooters() {
    const auto data = app::parse_case(tiny_case_json());
    if (!data) {
        check(false, "tiny case parses", __FILE__, __LINE__);
        return;
    }

    const algo::CaseView view = make_case_view(*data);
    const algo::Solution solution = algo::InitialPlanner(view).build();
    const algo::ReplayEvaluator evaluator(view);
    const algo::FitnessResult result = evaluator.evaluate(solution);
    check(result.unmetTarget == 0, "planner covers targets", __FILE__, __LINE__);
    check(result.uncollected == 0, "planner collects batteries", __FILE__, __LINE__);
    check(result.penalties == 0.0, "planner plan is feasible", __FILE__, __LINE__);
}

void writer_emits_valid_routes() {
    const auto data = app::parse_case(tiny_case_json());
    if (!data) {
        check(false, "tiny case parses", __FILE__, __LINE__);
        return;
    }

    const algo::CaseView view = make_case_view(*data);
    const algo::Solution solution = algo::InitialPlanner(view).build();
    const std::string json = app::solution_to_json(*data, solution);
    check(json.find("\"routes\"") != std::string::npos, "writer emits routes", __FILE__, __LINE__);
    check(json.find("\"truck_id\":\"v0\"") != std::string::npos, "writer emits truck id", __FILE__,
          __LINE__);
    check(json.find("\"station_id\":\"a\"") != std::string::npos, "writer emits station id",
          __FILE__, __LINE__);
}

} // namespace

bool run_case_tests() {
    parser_reads_case();
    evaluator_scores_noop();
    planner_delivers_scooters();
    writer_emits_valid_routes();
    return test_failures() == 0;
}
