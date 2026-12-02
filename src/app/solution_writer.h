#pragma once

#include <string>

#include "algo/solution.h"
#include "app/case_io.h"

namespace app {

// a solution in station indices turns back into ids for benchmark.py
std::string solution_to_json(const CaseData& data, const algo::Solution& solution);

} // namespace app
