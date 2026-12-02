#pragma once

#include <string>

#include "algo/solution.h"
#include "algo/v2_context.h"
#include "app/case_io_v2.h"

namespace app {

// a v2 solution with explicit edge_ids for the official evaluator
std::string v2_solution_to_json(const algo::V2Context& context, const CaseDataV2& data,
                                const algo::Solution& solution);

} // namespace app