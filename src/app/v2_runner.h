#pragma once

#include <string>

namespace app {

struct V2RunOptions {
    long long timeLimitMs = 5000;
    std::string optimizerName = "ea";
    std::string outputPath;
    bool stopPlan = false;
};

// solves a version 2 case, prints metrics and writes the solution when asked
int run_v2_case(const std::string& casePath, const V2RunOptions& options);

} // namespace app
