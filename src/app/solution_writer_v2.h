#pragma once

#include <optional>
#include <string>

#include "algo/solution.h"
#include "algo/v2_context.h"
#include "app/case_io_v2.h"

namespace app {

// Explicit paths replay the team's routing. A stop plan delegates paths to the reader.
std::optional<std::string> v2_solution_to_json(const algo::V2Context& context,
                                                const CaseDataV2& data,
                                                const algo::Solution& solution,
                                                bool stopPlan = false);

} // namespace app
