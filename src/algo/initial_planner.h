#pragma once

#include "algo/solution.h"

namespace algo {

// greedy initial plan: surplus -> deficit trips plus battery collection
class InitialPlanner {
public:
    explicit InitialPlanner(CaseView caseViewRef) noexcept : caseView(caseViewRef) {}

    Solution build() const;

private:
    CaseView caseView;
};

} // namespace algo
