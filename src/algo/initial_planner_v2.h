#pragma once

#include "algo/solution.h"
#include "algo/v2_context.h"

namespace algo {

// greedy initial plan for v2: surplus to deficit pairs like the baseline greedy
class V2InitialPlanner {
public:
    V2InitialPlanner(const V2Context& contextRef, CaseView caseViewRef) noexcept
        : context(contextRef), caseView(std::move(caseViewRef)) {}

    Solution build() const;

private:
    const V2Context& context;
    CaseView caseView;
};

} // namespace algo